import unittest
import pilot_candidates as candidates


class CandidateProposalTests(unittest.TestCase):
    def row(self,uid,rep=9000,**kwargs):return dict(TeamUID=str(uid),ReputationRaw=str(rep),IdentityStatus='TEAM_FAMILY_UID_MATCH_CANDIDATE',ReputationStatus='IN_NATIVE_SCALE',NameEN='Club '+str(uid),CountryEN='Country',DivisionUID='32',DivisionNameEN='League',ReserveHeuristicOnly='False',**kwargs)

    def test_reputation_uid_order_ties_and_reserve_hint_not_exclusion(self):
        rows=[self.row(3),self.row(1),self.row(2)];rows[1]['ReserveHeuristicOnly']='True'
        p=candidates.propose(rows,2);self.assertEqual([r['uid'] for r in p['proposed']],[1,2]);self.assertTrue(p['proposed'][0]['unreliable_reserve_hint'])
        self.assertEqual([r['uid'] for r in p['ties_at_cutoff_not_proposed']],[3])

    def test_unresolved_high_reputation_is_reported_not_silently_lost(self):
        rows=[self.row(1,9000),self.row(2,8000),self.row(3,9900)];rows[-1]['IdentityStatus']='UNRESOLVED_FAMILY_REFERENCE'
        p=candidates.propose(rows,2);self.assertEqual(p['excluded_could_affect_cutoff'][0]['uid'],3)

    def test_duplicate_or_insufficient_input_refused(self):
        with self.assertRaises(ValueError):candidates.propose([self.row(1),self.row(1)],2)
        with self.assertRaises(ValueError):candidates.propose([self.row(1)],2)

    def test_frozen_approval_never_reranks_and_requires_exact_identity(self):
        rows=[dict(self.row(2),FamilyUID='2'),dict(self.row(1),FamilyUID='1')]
        selected=dict(status='USER_APPROVED_EXPLICIT_FROZEN_UID_LIST',team_uids=[1,2],clubs=[dict(uid=1,club='Club 1'),dict(uid=2,club='Club 2')])
        self.assertEqual([r['TeamUID'] for r in candidates.approved_rows(rows,selected,2)],['1','2'])
        rows[0]['NameEN']='Different club'
        with self.assertRaises(ValueError):candidates.approved_rows(rows,selected,2)
        with self.assertRaises(ValueError):candidates.approved_rows(rows,dict(selected,team_uids=[1,1]),2)


if __name__=='__main__':unittest.main()
