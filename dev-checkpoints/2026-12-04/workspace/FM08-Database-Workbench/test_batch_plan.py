import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import batch_plan as bp
import batch_execute as be
import transfer_fixture as tf
import workbench as wb


class MixedPlanTests(unittest.TestCase):
    def action(self,key,uid,parents=None):return dict(action_id=key,uid=uid,operation='release',depends_on=parents or [],expected_owner_uid=654,effective_date_fm='2007-07-01')
    def test_player_only_index_refuses_with_relation_index_instruction(self):
        with patch.object(bp.wb,'digest',return_value='a'*64),patch.object(bp.sqlite3,'connect')as connect:
            connect.return_value.execute.return_value=[('schema','1'),('kind','players')]
            with self.assertRaisesRegex(ValueError,'relation index'):
                bp.branch(wb.HERE/'runs/not-created-player-index.sqlite',{},[])

    def test_dependency_order_and_conflicts(self):
        a,b=self.action('a',1),self.action('b',2,['a'])
        self.assertEqual([r['action_id'] for r in bp.ordered_actions([b,a])],['a','b'])
        with self.assertRaises(ValueError):bp.ordered_actions([a,self.action('c',1)])
        with self.assertRaises(ValueError):bp.ordered_actions([self.action('a',1,['missing'])])
        with self.assertRaises(ValueError):bp.ordered_actions([self.action('a',1,['b']),self.action('b',2,['a'])])
        with self.assertRaises(ValueError):bp.ordered_actions([dict(a,operation='CREATE_PERSON')])
    def test_manager_displaced_person_conflicts_with_player_action(self):
        manager=dict(action_id='m',operation='manager',depends_on=[],uid=1000,expected_owner_uid=602,target_uid=654,
                     expected_target_manager_uid=2000,expected_weekly_wage_raw=0,expected_joined_date_fm='2006-01-01',expected_end_date_fm='2010-06-30',
                     weekly_wage_raw=750,joined_date_fm='2007-07-01',end_date_fm='2011-06-30',displaced_action='RELEASE_CONTRACT')
        self.assertEqual(len(bp.ordered_actions([manager,self.action('p',3)])),2)
        for uid in (1000,2000):
            with self.assertRaises(ValueError):bp.ordered_actions([manager,self.action('p',uid)])
        with self.assertRaises(ValueError):bp.ordered_actions([dict(manager,displaced_action='AUTO')])

    def test_duplicate_new_loan_uid(self):
        a=dict(self.action('a',1),operation='loan',loan_record_uid=1860010501)
        b=dict(self.action('b',2),operation='loan',loan_record_uid=1860010501)
        with self.assertRaises(ValueError):bp.ordered_actions([a,b])
    def test_technical_writer_cannot_publish_under_game_database_directory(self):
        forbidden=wb.ROOT/'Dane/db'/('FORBIDDEN_WORKBENCH_TEST_'+uuid.uuid4().hex)
        with patch.object(tf.wb,'inventory',side_effect=AssertionError('Must refuse before reading/writing sources')):
            with self.assertRaisesRegex(ValueError,'Workbench/runs'):tf.run_preflighted(wb.ROOT/'Dane/db/TEST_X54',{},[],forbidden,'mixed')
        self.assertFalse(forbidden.exists())
    def test_plan_rebuilt_prestate_must_match(self):
        folder=Path(__file__).resolve().parent/'runs'/('mixed-plan-test-'+uuid.uuid4().hex);folder.mkdir()
        plan=dict(schema=1,purpose=bp.PURPOSE,registry='fixture-only',branches={'CLASSIC':{'index':'c'},'EXT':{'index':'e'}},lineage='fixture',batch_id='test',actions=[self.action('a',1)])
        path=folder/'plan.json';path.write_text(json.dumps(plan),encoding='utf-8')
        with patch.object(bp,'prepare',return_value=plan):self.assertEqual(bp.check(path),plan)
        with patch.object(bp,'prepare',return_value=dict(plan,batch_id='changed')):
            with self.assertRaises(ValueError):bp.check(path)
    def test_old_destination_plan_refuses_before_rebuilding_or_writing(self):
        folder=wb.HERE/'runs'/('mixed-old-target-test-'+uuid.uuid4().hex);folder.mkdir()
        plan=dict(schema=1,purpose=bp.PURPOSE,actions=[dict(action_id='a',uid=1,operation='transfer',target_uid=200)],
            branches={'CLASSIC':dict(index='old'),'EXT':dict(index='old')})
        path=folder/'plan.json';wb.dump_new(path,plan)
        with patch.object(bp,'prepare',side_effect=AssertionError('Must refuse missing destination evidence')):
            with self.assertRaisesRegex(ValueError,'regenerate old mixed plan'):bp.check(path)
    def test_second_variant_failure_never_admits_pair(self):
        folder=Path(__file__).resolve().parent/'runs'/('mixed-failure-test-'+uuid.uuid4().hex);folder.mkdir()
        path=folder/'plan.json';path.write_text('test fixture',encoding='utf-8')
        plan=dict(batch_id='test-only',actions=[],branches={k:dict(source=str(folder/k),source_pins={},export='test') for k in ('CLASSIC','EXT')})
        with patch.object(bp,'check',return_value=plan),patch.object(be.tf,'run_preflighted',side_effect=[{},ValueError('simulated EXT failure')]),patch.object(be.vm,'verify',return_value={'status':'TEST_NATIVE_PASS'}):
            with self.assertRaisesRegex(ValueError,'EXT failure'):be.execute(path,folder/'output')
        self.assertFalse((folder/'output/RESULT.json').exists())
        failed=json.loads((folder/'output/FAILED.json').read_text(encoding='utf-8'))
        self.assertEqual(failed['status'],'FAILED_PAIR_NOT_ADMITTED');self.assertEqual(list(failed['completed_variants']),['CLASSIC'])
        self.assertFalse(failed['production_approved'])


if __name__=='__main__':unittest.main()
