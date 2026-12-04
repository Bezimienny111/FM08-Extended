import copy
import unittest
from unittest.mock import patch
import source_team_gate as gate
import pilot_candidates as candidates
import test_team_identity as fixtures
import team_identity as ti


class SourceTeamGateTests(unittest.TestCase):
    def fixture(self):
        rows,clubs=fixtures.TeamIdentityTests().source_fixture()
        return {r['TeamUid']:r for r in ti.attach_source_structure(rows,clubs)}

    def test_exact_source_first_and_nonfirst_with_no_runtime_promotion(self):
        teams=self.fixture();result=gate.assess(teams,[200,100,999])
        self.assertEqual([r['TeamUid']for r in result['rows']],[200,100,999])
        self.assertEqual([r['Status']for r in result['rows']],['SOURCE_FIRST_TEAM_TYPE_ZERO_CANDIDATE','REJECT_SOURCE_NON_FIRST_TEAM','REVIEW_SOURCE_TEAM_OR_STRUCTURE_MISSING'])
        self.assertFalse(result['runtime_admitted']);self.assertEqual(result['parent_substitutions'],0)
        self.assertTrue(all(r['RuntimeEligibilityApproved']is False for r in result['rows']))
        self.assertIsNone(teams[200]['UefaSeniorFirstEligible'])

    def test_nonzero_unknown_and_duplicate_do_not_pass(self):
        teams=self.fixture();teams[200]['SourceStructure']['SerializedNativeTypeSigned']=-1
        self.assertEqual(gate.assess(teams,[200])['rows'][0]['Status'],'REJECT_SOURCE_NONZERO_TYPE')
        teams[200]['SourceStructure']['RuntimeObserved']=True
        with self.assertRaises(ValueError):gate.assess(teams,[200])
        for uids in ([],[200,200],[True],[0]):
            with self.assertRaises(ValueError):gate.assess({},uids)
        with self.assertRaises(ValueError):gate.restore(None,{},[200])

    def test_approved_identity_uses_actual_club_relation_not_equal_uid(self):
        teams=self.fixture()
        row=dict(TeamUID='200',FamilyUID='90',NameEN='Exact Club',IdentityStatus='TEAM_FAMILY_UID_DIFFER_CANDIDATE')
        selection=dict(status='USER_APPROVED_EXPLICIT_FROZEN_UID_LIST',team_uids=[200],clubs=[dict(uid=200,club='Exact Club')])
        self.assertEqual(candidates.approved_rows([row],selection,1,teams),[row])
        with self.assertRaises(ValueError):candidates.approved_rows([row],selection,1)
        changed=copy.deepcopy(teams);changed[200]['SourceStructure']['Relationship']='NON_FIRST_TEAM'
        with self.assertRaises(ValueError):candidates.approved_rows([row],selection,1,changed)
        with self.assertRaises(ValueError):candidates.approved_rows([dict(row,FamilyUID='200')],selection,1,teams)

    def test_restored_binding_must_match_rebuilt_gate(self):
        binding=dict(model='owned-model',model_sha256='a',status='current')
        with patch.object(gate,'checked',return_value=(dict(binding,status='changed'),{})):
            with self.assertRaises(ValueError):gate.restore(binding,{},[200])


if __name__=='__main__':unittest.main()
