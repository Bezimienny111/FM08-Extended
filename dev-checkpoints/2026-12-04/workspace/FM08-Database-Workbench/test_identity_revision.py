import csv
import json
import unittest
from unittest.mock import patch
import identity_registry as ir
import player_index as pi
import uid_queue as uq
import workbench as wb
import test_player_index as fixtures
import test_duplicate_decisions as duplicate_fixtures
import duplicate_decisions as dd


class RevisionTests(unittest.TestCase):
    def fixture(self):
        source,export,index=fixtures.IndexTests().fixture()
        with (export/'players.csv').open('a',encoding='utf-8',newline='') as stream:
            writer=csv.writer(stream)
            for uid in (124,125):writer.writerow([uid,uid,uid,'Fixture'+str(uid),'Player','','1984-01-04',100,120,-1,'NATIVE_FIRST_LAST_REFS','CANDIDATE'])
        proof=json.loads((export/'provenance.json').read_text());proof['csv_sha256']=wb.digest(export/'players.csv')
        (export/'provenance.json').write_text(json.dumps(proof),encoding='utf-8');pi.build(export,index)
        folder=index.parent
        events=[dict(player_tm_id=tm,event_id=event,date='2026-01-01',transfer_type='transfer') for tm,event in (('FIXTURE_TM','E1'),('FIXTURE_TM','E2'),('OTHER','E3'))]
        delta=folder/'delta.json';wb.dump_new(delta,dict(schema=1,status='OFFLINE_SOURCE_DIFF_NOT_FM_IMPORT',candidate_events=events,pending_events=[],review=[]))
        queue=folder/'queue.json';q=uq.prepare(delta,index,'isolated-revision-fixture',queue)
        def assigned(uid,name):
            csvpath=folder/(name+'.csv')
            with csvpath.open('x',encoding='utf-8',newline='') as stream:
                writer=csv.writer(stream,delimiter=';');writer.writerow(['action_id','UID'])
                writer.writerows((a['action_id'],uid if a['player_tm_id']=='FIXTURE_TM' else 125) for a in q['actions'])
            output=folder/(name+'.json');uq.resolve(queue,csvpath,output,'TECHNICAL_FIXTURE_NOT_USER_APPROVAL');return output
        oldqueue=assigned(123,'old');newqueue=assigned(124,'new');registry=folder/'old-registry.json';ir.collect(oldqueue,registry)
        evidence=folder/'decision.txt';evidence.write_text('Technical identity correction fixture,no real player assignment.',encoding='utf-8')
        return folder,source,queue,registry,newqueue,evidence

    def revise(self,fixture,**changes):
        folder,source,queue,registry,newqueue,evidence=fixture
        args=dict(registry_path=registry,queue_path=newqueue,tm='FIXTURE_TM',expected_uid=123,new_uid=124,
                  output=folder/'revised.json',actor='TECHNICAL_FIXTURE_NOT_USER_APPROVAL',reason='Explicit correction fixture',evidence=evidence)
        args.update(changes);return ir.revise(**args)

    def test_revision_preserves_history_and_reuses_all_matching_actions(self):
        fixture=self.fixture();folder,source,queue,registry,newqueue,evidence=fixture
        before=json.loads(registry.read_text());hashes={p:wb.digest(p) for p in (registry,newqueue,evidence)}
        revised=self.revise(fixture)
        self.assertEqual(revised['entries']['FIXTURE_TM']['uid'],124)
        self.assertEqual(revised['entries']['OTHER'],before['entries']['OTHER'])
        self.assertEqual(revised['revisions'][0]['old_entry'],before['entries']['FIXTURE_TM'])
        self.assertEqual(revised['revisions'][0]['new_entry'],revised['entries']['FIXTURE_TM'])
        self.assertEqual(revised['parent_sha256'],hashes[registry])
        result=ir.reuse(folder/'revised.json',queue,folder/'reused.json')
        self.assertEqual([a['fm_uid'] for a in result['actions']],[124,124,125])
        self.assertTrue(all(a['operation_status']=='NOT_APPROVED' for a in result['actions']))
        continued=ir.collect(newqueue,folder/'collected.json',folder/'revised.json')
        self.assertEqual(continued['revisions'],revised['revisions'])
        for p,h in hashes.items():self.assertEqual(wb.digest(p),h)

    def test_old_uid_mismatch_conflict_and_noop_refuse(self):
        fixture=self.fixture();folder=fixture[0]
        for changes in (dict(expected_uid=999),dict(new_uid=125),dict(new_uid=123),dict(tm='ABSENT')):
            with self.assertRaises(ValueError):self.revise(fixture,**changes)
            self.assertFalse((folder/'revised.json').exists())

    def test_reason_actor_and_fresh_selection_required(self):
        fixture=self.fixture();folder=fixture[0]
        for changes in (dict(reason=' '),dict(actor=''),dict(queue_path=fixture[2])):
            with self.assertRaises(ValueError):self.revise(fixture,**changes)
        q=json.loads(fixture[4].read_text())
        for d in q['decisions']:d['actor']='REUSED_EXPLICIT_REGISTRY:fixture'
        replay=folder/'replayed-queue.json';wb.dump_new(replay,q)
        with self.assertRaisesRegex(ValueError,'fresh explicit UID assignment'):self.revise(fixture,queue_path=replay)
        self.assertFalse((folder/'revised.json').exists())

    def test_changed_previous_identity_and_entity_namespace_refuse(self):
        fixture=self.fixture();folder=fixture[0];registry=json.loads(fixture[3].read_text())
        registry['entries']['FIXTURE_TM']['identity']['birth_date_fm']='1970-01-01'
        changed=folder/'changed-registry.json';wb.dump_new(changed,registry)
        with self.assertRaisesRegex(ValueError,'Previous mapped native identity changed'):self.revise(fixture,registry_path=changed)
        registry['entity']='CLUB';wrong=folder/'club-registry.json';wb.dump_new(wrong,registry)
        with self.assertRaisesRegex(ValueError,'unsupported PLAYER'):self.revise(fixture,registry_path=wrong)
        self.assertFalse((folder/'revised.json').exists())

    def test_reverse_collision_in_loaded_registry_refuses(self):
        fixture=self.fixture();folder=fixture[0];data=json.loads(fixture[3].read_text())
        data['entries']['OTHER']=data['entries']['FIXTURE_TM']
        path=folder/'collision.json';wb.dump_new(path,data)
        with self.assertRaisesRegex(ValueError,'conflicting external identities'):ir.load_registry(path,'isolated-revision-fixture')

    def test_all_queue_and_registry_outputs_stay_outside_source(self):
        fixture=self.fixture();folder,source,queue,registry,newqueue,evidence=fixture
        before=wb.inventory(source);output=source/'forbidden.json'
        q=json.loads(queue.read_text())
        calls=(lambda:uq.prepare(folder/'delta.json',q['index']['path'],q['lineage'],output),
               lambda:uq.resolve(queue,folder/'new.csv',output,'FIXTURE'),lambda:uq.export_csv(queue,source/'forbidden.csv'),
               lambda:ir.collect(newqueue,output),lambda:ir.reuse(registry,queue,output),lambda:self.revise(fixture,output=output))
        for call in calls:
            with self.assertRaisesRegex(ValueError,'outside protected native source'):call()
            self.assertEqual(wb.inventory(source),before)
        with self.assertRaises(FileExistsError):self.revise(fixture,output=registry)
        self.assertEqual(wb.inventory(source),before)

    def test_forged_missing_decision_and_review_profile_refuse(self):
        fixture=self.fixture();folder=fixture[0];q=json.loads(fixture[4].read_text())
        q['decisions']=[]
        with self.assertRaisesRegex(ValueError,'explicit decision receipt'):uq.validate_queue(q)
        q=json.loads(fixture[4].read_text())
        for d in q['decisions']:d['event_sha256']='forged'
        with self.assertRaisesRegex(ValueError,'explicit decision receipt'):uq.validate_queue(q)

    def test_revision_cannot_bypass_historical_duplicate_guard(self):
        helper=duplicate_fixtures.DuplicateTests();folder,indexes,policy,delta=helper.fixture()
        with patch.object(dd,'REGISTRY',policy):
            queue=helper.queue(folder,indexes['CLASSIC'],delta);q=json.loads(queue.read_text())
            action=q['actions'][0];action.update(fm_uid=123,selected_profile=pi.find(indexes['CLASSIC'],'123')[0])
            q['decisions']=[dict(action_id=action['action_id'],uid=123,event_sha256=action['event_sha256'],actor='FIXTURE',evidence='EXPLICIT_UID_ASSIGNMENT')]
            forged=folder/'forged.json';wb.dump_new(forged,q)
            registry=folder/'tm-registry.json';wb.dump_new(registry,dict(schema=1,lineage='duplicate-fixture',entries={}))
            evidence=folder/'reason.txt';evidence.write_text('fixture',encoding='utf-8')
            output=folder/'forbidden-revision.json'
            with self.assertRaisesRegex(ValueError,'user-rejected duplicate'):
                ir.revise(registry,forged,'FIXTURE_NOT_REAL_TM_ID',124,123,output,'FIXTURE','Fixture reason',evidence)
            self.assertFalse(output.exists())


if __name__=='__main__':unittest.main()
