import csv
import json
from pathlib import Path
import time
import tkinter as tk
import unittest
from unittest.mock import patch
import uuid
import batch_plan as bp
import duplicate_decisions as dd
import identity_registry as ir
import player_index as pi
import queue_view as qv
import uid_queue as uq
import workbench as wb


class DuplicateTests(unittest.TestCase):
    def fixture(self):
        folder=wb.HERE/'runs'/('duplicate-test-'+uuid.uuid4().hex);folder.mkdir()
        indexes={};sources=[]
        for variant in ('CLASSIC','EXT'):
            source=folder/variant;source.mkdir();(source/'people_db.dat').write_bytes(variant.encode())
            export=folder/(variant+'-export');export.mkdir()
            with (export/'players.csv').open('x',encoding='utf-8',newline='') as stream:
                writer=csv.writer(stream);writer.writerow(pi.FIELDS)
                for uid,name in ((123,'Rejected'),(124,'Retained')):
                    writer.writerow([uid,uid,uid,name,'Player','','1984-01-04',100,120,-1,'NATIVE_FIRST_LAST_REFS','CANDIDATE'])
            wb.dump_new(export/'provenance.json',dict(source=str(source),files=wb.inventory(source),csv_sha256=wb.digest(export/'players.csv')))
            index=folder/(variant+'.sqlite');pi.build(export,index);indexes[variant]=index
            sources.append(dict(variant=variant,lineage='duplicate-fixture',path=str(source),files=wb.inventory(source)))
        approval=folder/'approved.json'
        wb.dump_new(approval,dict(status='ALL_FOUR_EXPLICITLY_APPROVED',decisions=[dict(player='Fixture',keep=124,retire=123)]))
        policy=folder/'registry.json';dd.prepare(approval,indexes,'duplicate-fixture',policy)
        wb.dump_new(folder/'sources.json',dict(schema=1,sources=sources))
        event=dict(player_tm_id='FIXTURE_NOT_REAL_TM_ID',event_id='E1',date='2026-01-01',transfer_type='transfer')
        delta=folder/'delta.json'
        wb.dump_new(delta,dict(schema=1,status='OFFLINE_SOURCE_DIFF_NOT_FM_IMPORT',candidate_events=[event],pending_events=[],review=[]))
        return folder,indexes,policy,delta

    def queue(self,folder,index,delta):
        path=folder/'queue.json';uq.prepare(delta,index,'duplicate-fixture',path);return path

    def assignments(self,folder,queue,uid):
        action=json.loads(queue.read_text(encoding='utf-8'))['actions'][0]['action_id']
        path=folder/(str(uid)+'.csv')
        with path.open('x',encoding='utf-8',newline='') as f:
            writer=csv.writer(f,delimiter=';');writer.writerow(['action_id','UID']);writer.writerow([action,uid])
        return path

    def test_import_and_source_scope(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy):
            a=dd.bind('duplicate-fixture',uq.index_metadata(indexes['CLASSIC'])['source_files'])
            b=dd.bind('duplicate-fixture',uq.index_metadata(indexes['EXT'])['source_files'])
            self.assertEqual(a,b);self.assertEqual(a['records']['123']['status'],'REJECTED_DUPLICATE')
            dd.require_selectable(a,124)
            with self.assertRaisesRegex(ValueError,'retained UID 124'):dd.require_selectable(a,123)
            self.assertIsNone(dd.bind('unrelated-database',uq.index_metadata(indexes['CLASSIC'])['source_files']))
            with self.assertRaisesRegex(ValueError,'rebinding'):dd.bind('duplicate-fixture',{'foreign':{}})

    def test_approval_and_identity_changes_refuse(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy):
            binding=dd.bind('duplicate-fixture',uq.index_metadata(indexes['CLASSIC'])['source_files'])
            profile=pi.find(indexes['CLASSIC'],'123')[0]
            self.assertEqual(dd.classify(binding,profile)['retained_uid'],124)
            with self.assertRaisesRegex(ValueError,'identity changed'):dd.classify(binding,dict(profile,last_name='Different person'))
            (folder/'approved.json').write_text('{}',encoding='utf-8')
            with self.assertRaisesRegex(ValueError,'approval changed'):dd.bind('duplicate-fixture',uq.index_metadata(indexes['CLASSIC'])['source_files'])

    def test_rejected_selection_refuses_before_output_retained_still_explicit(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy):
            queue=self.queue(folder,indexes['CLASSIC'],delta)
            self.assertIsNone(json.loads(queue.read_text())['actions'][0]['fm_uid'])
            output=folder/'rejected.json'
            with self.assertRaisesRegex(ValueError,'user-rejected duplicate'):
                uq.resolve(queue,self.assignments(folder,queue,123),output,'FIXTURE')
            self.assertFalse(output.exists())
            result=uq.resolve(queue,self.assignments(folder,queue,124),folder/'retained.json','FIXTURE')
            self.assertEqual(result['actions'][0]['fm_uid'],124)
            self.assertEqual(result['actions'][0]['operation_status'],'NOT_APPROVED')

    def test_old_or_removed_policy_and_forged_stored_selection_refuse(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy):
            queue=self.queue(folder,indexes['CLASSIC'],delta);data=json.loads(queue.read_text())
            old=dict(data);old.pop('duplicate_policy')
            with self.assertRaisesRegex(ValueError,'policy changed or is missing'):uq.validate_queue(old)
            data['actions'][0].update(fm_uid=123,selected_profile=pi.find(indexes['CLASSIC'],'123')[0])
            with self.assertRaisesRegex(ValueError,'user-rejected duplicate'):uq.validate_queue(data)

    def test_registry_reuse_cannot_reselect_rejected_profile(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy):
            queue=self.queue(folder,indexes['CLASSIC'],delta)
            row=pi.find(indexes['CLASSIC'],'123')[0]
            registry=folder/'tm-registry.json'
            wb.dump_new(registry,dict(schema=1,lineage='duplicate-fixture',entries={'FIXTURE_NOT_REAL_TM_ID':dict(uid=123,identity={k:row[k] for k in ir.IDENTITY_FIELDS})}))
            output=folder/'reused.json'
            with self.assertRaisesRegex(ValueError,'user-rejected duplicate'):ir.reuse(registry,queue,output)
            self.assertFalse(output.exists())

    def test_canonical_batch_refuses_before_relation_previews(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy),patch.object(bp,'branch',side_effect=AssertionError('Must refuse before source previews or output')):
            action=dict(action_id='reactivate',uid=123,operation='release',depends_on=[])
            output=folder/'batch.json'
            with self.assertRaisesRegex(ValueError,'user-rejected duplicate'):
                bp.prepare(folder/'sources.json',indexes,'duplicate-fixture','FIXTURE',[action],output)
            self.assertFalse(output.exists())

    def test_entity_namespace_and_retirement_scope(self):
        binding=dict(records={'123':dict(status='REJECTED_DUPLICATE',retained_uid=124)})
        for operation in bp.OPERATIONS:
            action=dict(operation=operation,uid=123)
            if operation in ('retirement','club-name','manager'):dd.check_actions(binding,[action])
            else:
                with self.assertRaises(ValueError):dd.check_actions(binding,[action])

    def test_registry_output_cannot_change_source(self):
        folder,indexes,policy,delta=self.fixture()
        output=folder/'CLASSIC/forbidden.json'
        with self.assertRaisesRegex(ValueError,'outside protected sources'):
            dd.prepare(folder/'approved.json',indexes,'duplicate-fixture',output)
        self.assertFalse(output.exists())

    def test_historical_dates_and_approved_names_cannot_cross_identities(self):
        folder,indexes,policy,delta=self.fixture()
        approval=folder/'approved.json';receipt=json.loads(approval.read_text())
        receipt['decisions'][0]['expected_birth_dates_fm']={'123':'1970-01-01'}
        approval.write_text(json.dumps(receipt),encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'birth date differs'):
            dd.prepare(approval,indexes,'duplicate-fixture',folder/'wrong-date.json')
        self.assertFalse((folder/'wrong-date.json').exists())
        receipt['decisions'][0].pop('expected_birth_dates_fm')
        receipt['decisions'][0]['expected_retained_names']={'first_name':'Another person'}
        approval.write_text(json.dumps(receipt),encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'retained PLAYER names differ'):
            dd.prepare(approval,indexes,'duplicate-fixture',folder/'wrong-name.json')
        self.assertFalse((folder/'wrong-name.json').exists())

    def test_unconfirmed_names_hold_both_endpoints_without_admitting_identity(self):
        folder,indexes,policy,delta=self.fixture()
        # A current source export can truthfully carry missing NAME references.
        # Keep that diagnostic;do not invent names or silently admit either UID.
        for variant in ('CLASSIC','EXT'):
            export=folder/(variant+'-export');csvpath=export/'players.csv'
            with csvpath.open(encoding='utf-8',newline='') as stream:rows=list(csv.DictReader(stream))
            rows[0]['FirstName']='';rows[0]['NameStatus']='REVIEW_MISSING_NAME_REFS'
            with csvpath.open('w',encoding='utf-8',newline='') as stream:
                writer=csv.DictWriter(stream,fieldnames=pi.FIELDS);writer.writeheader();writer.writerows(rows)
            proof=json.loads((export/'provenance.json').read_text());proof['csv_sha256']=wb.digest(csvpath)
            (export/'provenance.json').write_text(json.dumps(proof),encoding='utf-8')
            indexes[variant]=folder/(variant+'-review.sqlite');pi.build(export,indexes[variant])
        held=folder/'held-registry.json';entry=dd.prepare(folder/'approved.json',indexes,'duplicate-fixture',held)
        self.assertEqual(len(entry['identity_review_pairs']),1)
        with patch.object(dd,'REGISTRY',held):
            binding=dd.bind('duplicate-fixture',uq.index_metadata(indexes['CLASSIC'])['source_files'])
            for uid in (123,124):
                self.assertEqual(binding['records'][str(uid)]['status'],'HISTORICAL_IDENTITY_REVIEW')
                for operation in ('transfer','ability','retirement'):
                    with self.assertRaisesRegex(ValueError,'requiring native name-reference review'):
                        dd.check_actions(binding,[dict(operation=operation,uid=uid)])
            queue=self.queue(folder,indexes['CLASSIC'],delta)
            output=folder/'held-keep.json'
            with self.assertRaisesRegex(ValueError,'requiring native name-reference review'):
                uq.resolve(queue,self.assignments(folder,queue,124),output,'FIXTURE')
            self.assertFalse(output.exists())

    def test_gui_shows_decision_and_rejects_assignment(self):
        folder,indexes,policy,delta=self.fixture()
        with patch.object(dd,'REGISTRY',policy),patch.object(qv.messagebox,'showerror') as error:
            queue=self.queue(folder,indexes['CLASSIC'],delta)
            root=tk.Tk();root.withdraw();view=qv.QueueView(root,queue,decision_actor='FIXTURE')
            try:
                def finish():
                    end=time.monotonic()+10
                    while view.job is not None and time.monotonic()<end:root.update();time.sleep(.01)
                    self.assertIsNone(view.job)
                view.query.set('123');view.search();finish()
                self.assertIn('124',view.players.item('123')['values'][-1])
                view.actions.selection_set(view.actions.get_children()[0]);view.uid.set('123');view.assign();finish()
                error.assert_called_once();self.assertEqual(view.path,queue)
                self.assertIsNone(view.queue['actions'][0]['fm_uid'])
            finally:view.close()


if __name__=='__main__':unittest.main()
