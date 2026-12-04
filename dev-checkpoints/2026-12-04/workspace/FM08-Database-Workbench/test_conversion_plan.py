import copy
import json
import unittest
from pathlib import Path
import conversion_plan as plan


class CollisionPlanTests(unittest.TestCase):
    def setUp(self):
        root=Path(__file__).resolve().parent/'runs'
        self.source=json.loads((root/'converter-typed-classic-20261130-b.json').read_text(encoding='utf-8'))
        self.reference=json.loads((root/'converter-typed-ext-20261130-b.json').read_text(encoding='utf-8'))
        self.profile=json.loads((root/'EXT_TARGET_TRANSFERGUARD_X54_V1_20261130-c.json').read_text(encoding='utf-8'))

    def result(self):return plan.compare(self.source,self.reference,self.profile)

    def test_known_pair_has_explicit_additions_not_admission(self):
        result=self.result();self.assertEqual(result['blocking_collisions'],0);self.assertFalse(result['conversion_ready'])
        self.assertEqual(sum(r['action']=='ADD_RESERVED_PROJECT_COMP' for r in result['requirements']),1)
        self.assertEqual(sum(r['action']=='ADD_RESERVED_PRESENTATION_UID' for r in result['requirements']),14)
        self.assertTrue(any('C04' in gate for gate in result['required_next_gates']))
        self.assertFalse(result['foreign_era_policy']['automatic_current_uefa_cohort_import'])
        self.assertIn('NOT_A_FOREIGN_DEFAULT',result['foreign_initial_inputs'])

    def test_occupied_conference_never_overwritten(self):
        row=next(r for r in self.source['competitions'] if r['uid']==99000001)
        row.update(present=True,names=['Other cup'],native_record_sha256='0'*64)
        self.assertTrue(any(r['action']=='BLOCK_OCCUPIED_PROJECT_COMP_UID' for r in self.result()['requirements']))

    def test_existing_exact_ext_is_reused_not_duplicated(self):
        self.source=copy.deepcopy(self.reference)
        result=self.result();self.assertEqual(result['blocking_collisions'],0)
        self.assertFalse(any(r['action'].startswith('ADD_') for r in result['requirements']))

    def test_occupied_label_and_different_team_need_decisions(self):
        self.source['stage_label_actions'][0]['action']='BLOCK_OCCUPIED_UID_DIFFERENT_LABEL'
        self.source['required_teams'][0]['english_names']=['Unrelated club']
        actions={r['action'] for r in self.result()['requirements']}
        self.assertIn('BLOCK_OCCUPIED_PRESENTATION_UID',actions);self.assertIn('BLOCK_MISSING_OR_DIFFERENT_TEAM_IDENTITY',actions)

    def test_missing_foundation_and_incomplete_reference_refused(self):
        next(r for r in self.source['competitions'] if r['uid']==1301394)['present']=False
        self.assertTrue(any(r['action']=='BLOCK_MISSING_NATIVE_COMP_FOUNDATION' for r in self.result()['requirements']))
        self.reference['stage_label_actions'][0]['action']='ADD_MISSING_TYPED_UID'
        with self.assertRaises(ValueError):self.result()


if __name__=='__main__':unittest.main()
