import struct
import unittest
import superleague_native as native


class MembershipTransformTests(unittest.TestCase):
    def fixture(self):
        raw=bytearray(150);raw[8]=10
        struct.pack_into('<iii',raw,15,7,22,33)
        struct.pack_into('<i',raw,41,99)
        struct.pack_into('<ii',raw,120,5,1139)
        rows=[dict(TeamUID=1139,TeamIndex=5,RecordStart=8,RecordFooter=120,CurrentDivisionIndex=7)]
        return bytes(raw),rows,[dict(team_uid=1139)]

    def test_only_current_division_changes_and_inverse_is_exact(self):
        raw,rows,members=self.fixture();changed,proof=native.patch_memberships(raw,rows,members,1332)
        self.assertEqual(struct.unpack_from('<i',changed,15)[0],1332)
        self.assertEqual(changed[:15],raw[:15]);self.assertEqual(changed[19:],raw[19:])
        self.assertEqual(proof,[dict(uid=1139,at=15,before=7,after=1332)])

    def test_identity_prestate_offset_duplicate_and_reapplication_refused(self):
        raw,rows,members=self.fixture()
        for bad in [dict(rows[0],TeamUID=999),dict(rows[0],CurrentDivisionIndex=9),dict(rows[0],RecordStart=-1),dict(rows[0],RecordFooter=140)]:
            with self.assertRaises(ValueError):native.patch_memberships(raw,[bad],members,1332)
        with self.assertRaises(ValueError):native.patch_memberships(raw,rows,members*2,1332)
        with self.assertRaises(ValueError):native.patch_memberships(raw,rows,members,7)
        for target in [-1,True]:
            with self.assertRaises(ValueError):native.patch_memberships(raw,rows,members,target)


if __name__=='__main__':unittest.main()
