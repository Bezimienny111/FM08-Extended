import hashlib
import unittest
import native_export as native


class DerivedTeamSourceTests(unittest.TestCase):
    def source(self):
        return (native.wb.ROOT/'FM08-Database-Tools/FM08_Database_Editor.cs').read_text(encoding='utf-8-sig')

    def test_exact_frozen_method_replaced_without_changing_surrounding_source(self):
        old=self.source();new=native.structured_team_source(old)
        start=old.index('\tprivate static int GetNativeClubContractReference(')
        stop=old.index('\tprivate static bool IsNativeReserveClub(')
        self.assertEqual(new[:start],old[:start]);self.assertTrue(new.endswith(old[stop:]))
        self.assertIn('return ReadWorkbenchTeamTail(server, record).FamilyIndex;',new[start:])
        self.assertEqual(hashlib.sha256(self.source().encode()).digest(),hashlib.sha256(old.encode()).digest())

    def test_changed_or_duplicate_legacy_method_refuses(self):
        old=self.source()
        at=old.index('\tprivate static int GetNativeClubContractReference(')
        changed=old[:at]+old[at:].replace('record.Footer - 14','record.Footer - 13',1)
        for value in (changed,old+old,old.replace('GetNativeClubContractReference(','RenamedContractReference(')):
            with self.assertRaises(ValueError):native.structured_team_source(value)


if __name__=='__main__':unittest.main()
