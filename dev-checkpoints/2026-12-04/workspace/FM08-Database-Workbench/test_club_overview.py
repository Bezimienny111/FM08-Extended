import unittest
import club_overview


class ClubOverviewTests(unittest.TestCase):
    def row(self,uid=555):return dict(TeamUID=uid,TeamIndex=10,FamilyIndexCandidate=0,ReputationRaw=9500,CurrentDivisionIndex=0,ReserveHeuristicOnly=True)
    def join(self,rows):return club_overview.join(rows,[dict(index=0,uid=555,country_index=150)],{555:dict(names=['Club name'])},{150:dict(Uid=776,EnglishNames=['Italy'])},{0:dict(uid=32)},{32:dict(names=['Serie A'])})

    def test_country_and_division_resolve_by_local_indices_no_reserve_guess_filter(self):
        r=self.join([self.row()])[0]
        self.assertEqual(r['NationUID'],776);self.assertEqual(r['DivisionUID'],32);self.assertEqual(r['FamilyUID'],555)
        self.assertTrue(r['ReserveHeuristicOnly']);self.assertEqual(r['IdentityStatus'],'TEAM_FAMILY_UID_MATCH_CANDIDATE')

    def test_different_family_uid_and_unresolved_reference_remain_reviews(self):
        r=self.join([self.row(777)])[0];self.assertEqual(r['IdentityStatus'],'TEAM_DIFFERS_FROM_FAMILY_UID_REVIEW')
        r=self.join([dict(self.row(),FamilyIndexCandidate=99,ReputationRaw=20000)])[0]
        self.assertIsNone(r['NameEN']);self.assertEqual(r['IdentityStatus'],'UNRESOLVED_FAMILY_REFERENCE')
        self.assertEqual(r['ReputationStatus'],'REVIEW_OUTSIDE_NATIVE_SCALE');self.assertEqual(r['ReputationRaw'],20000)

    def test_duplicate_native_identity_is_refused(self):
        with self.assertRaises(ValueError):self.join([self.row(),self.row()])


if __name__=='__main__':unittest.main()
