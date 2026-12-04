import json
import unittest
import identity_registry as ir
import uid_queue as uq
import test_uid_queue as fixtures
import workbench as wb


class RegistryTests(unittest.TestCase):
    def test_reuse_and_foreign_lineage(self):
        helper=fixtures.QueueTests();source,q,folder=helper.fixture()
        action=json.loads(q.read_text(encoding='utf-8'))['actions'][0]['action_id']
        assigned=folder/'assigned.json'
        uq.resolve(q,helper.assignments(folder,[(action,123)]),assigned,'TEST_FIXTURE_NOT_USER_APPROVAL')
        registry=folder/'registry.json';ir.collect(assigned,registry)
        result=ir.reuse(registry,q,folder/'reused.json')
        self.assertEqual(result['actions'][0]['fm_uid'],123)
        self.assertEqual(result['actions'][0]['operation_status'],'NOT_APPROVED')
        old=json.loads(registry.read_text(encoding='utf-8'));old['lineage']='foreign-db'
        foreign=folder/'foreign.json';wb.dump_new(foreign,old)
        with self.assertRaises(ValueError):ir.reuse(foreign,q,folder/'must-not-exist.json')

    def test_changed_identity_refused(self):
        helper=fixtures.QueueTests();source,q,folder=helper.fixture()
        action=json.loads(q.read_text(encoding='utf-8'))['actions'][0]['action_id']
        assigned=folder/'assigned.json';uq.resolve(q,helper.assignments(folder,[(action,123)]),assigned,'test')
        registry=folder/'registry.json';r=ir.collect(assigned,registry)
        r['entries']['TM123']['identity']['birth_date_fm']='1970-01-01'
        wrong=folder/'wrong.json';wb.dump_new(wrong,r)
        with self.assertRaises(ValueError):ir.reuse(wrong,q,folder/'must-not-exist.json')


if __name__=='__main__':unittest.main()
