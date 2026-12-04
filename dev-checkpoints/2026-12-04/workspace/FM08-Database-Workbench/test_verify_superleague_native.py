import unittest
from verify_superleague_native import verify_club_rows


class NativeMembershipReadbackTests(unittest.TestCase):
    def test_only_selected_current_memberships_allowed(self):
        old=[dict(TeamUID='1',CurrentDivisionIndex='7',PreviousDivisionIndex='7'),
             dict(TeamUID='2',CurrentDivisionIndex='8',PreviousDivisionIndex='8')]
        new=[dict(old[0],CurrentDivisionIndex='1332'),old[1]]
        self.assertEqual(verify_club_rows(old,new,{1},1332),[1])
        bad=[dict(new[0],PreviousDivisionIndex='1332'),new[1]]
        with self.assertRaises(ValueError):verify_club_rows(old,bad,{1},1332)
        with self.assertRaises(ValueError):verify_club_rows(old,new+new[:1],{1},1332)
        with self.assertRaises(ValueError):verify_club_rows(old,old,{1},1332)
        with self.assertRaises(ValueError):verify_club_rows(old,new,{1,3},1332)


if __name__=='__main__':unittest.main()
