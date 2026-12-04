import csv
import json
import unittest
import test_player_index as index_fixtures
import player_index as pi
import uid_queue as uq
import workbench as wb


class QueueTests(unittest.TestCase):
    def fixture(self,two=False):
        source,export,index=index_fixtures.IndexTests().fixture()
        pi.build(export,index)
        event=dict(player_tm_id='TM123',event_id='E1',date='2026-01-01',transfer_type='transfer')
        delta=dict(schema=1,status='OFFLINE_SOURCE_DIFF_NOT_FM_IMPORT',candidate_events=[event],pending_events=[],review=[])
        if two:delta['candidate_events'].append(dict(event,player_tm_id='OTHER',event_id='E2'))
        folder=index.parent
        path=folder/'delta.json';wb.dump_new(path,delta)
        queue=folder/'queue.json';uq.prepare(path,index,'isolated-test',queue)
        return source,queue,folder

    def assignments(self,folder,rows):
        path=folder/'uids.csv'
        with path.open('x',encoding='utf-8',newline='') as f:
            w=csv.writer(f,delimiter=';');w.writerow(['action_id','UID']);w.writerows(rows)
        return path

    def test_roundtrip_and_no_operation_approval(self):
        source,queue,folder=self.fixture()
        action=json.loads(queue.read_text(encoding='utf-8'))['actions'][0]['action_id']
        csvpath=self.assignments(folder,[(action,123)])
        first=folder/'resolved.json';second=folder/'resolved-again.json'
        q=uq.resolve(queue,csvpath,first,'TEST_FIXTURE_NOT_USER_APPROVAL')
        self.assertEqual(q['actions'][0]['fm_uid'],123)
        self.assertEqual(q['actions'][0]['operation_status'],'NOT_APPROVED')
        q2=uq.resolve(first,csvpath,second,'TEST_FIXTURE_NOT_USER_APPROVAL')
        self.assertEqual(len(q2['decisions']),1)
        q2['actions'][0]['selected_profile']['last_name']='Modified outside index'
        with self.assertRaises(ValueError):uq.validate_queue(q2)
        with self.assertRaises(FileExistsError):uq.resolve(first,csvpath,second,'test')

    def test_bad_uid_rejects_whole_result(self):
        source,queue,folder=self.fixture()
        action=json.loads(queue.read_text(encoding='utf-8'))['actions'][0]['action_id']
        output=folder/'must-not-exist.json'
        with self.assertRaises(ValueError):uq.resolve(queue,self.assignments(folder,[(action,999)]),output,'test')
        self.assertFalse(output.exists())

    def test_identity_collision(self):
        source,queue,folder=self.fixture(True)
        actions=json.loads(queue.read_text(encoding='utf-8'))['actions']
        with self.assertRaises(ValueError):uq.resolve(queue,self.assignments(folder,[(x['action_id'],123) for x in actions]),folder/'bad.json','test')

    def test_stale_source_and_event_tamper(self):
        source,queue,folder=self.fixture()
        q=json.loads(queue.read_text(encoding='utf-8'));q['actions'][0]['source_event']['date']='2026-02-01'
        with self.assertRaises(ValueError):uq.validate_queue(q)
        q=json.loads(queue.read_text(encoding='utf-8'));(source/'people_db.dat').write_bytes(b'changed')
        with self.assertRaises(ValueError):uq.validate_queue(q)


if __name__=='__main__':unittest.main()
