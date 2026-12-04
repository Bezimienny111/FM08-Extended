import unittest
from pathlib import PureWindowsPath
from unittest.mock import patch
import conversion_package as package
import workbench as wb


class PackageTests(unittest.TestCase):
    def test_native_xml_utf16_drive_and_spaces(self):
        raw='<?xml version="1.0" encoding="UTF-16"?><record><string id="valu" value="/J:/FM08dev/My Data"/></record>'.encode('utf-16')
        self.assertEqual(package.native_data_path(raw),PureWindowsPath('J:/FM08dev/My Data'))

    def test_missing_ambiguous_relative_unc_and_traversal_refuse(self):
        values=['','relative','/J:/base/../elsewhere','//server/share/data']
        for value in values:
            with self.assertRaises(ValueError):package.native_data_path(('<record><string id="valu" value="'+value+'"/></record>').encode())
        for raw in (b'<record/>',b'<record><string id="valu" value="J:/a"/><string id="valu" value="J:/b"/></record>',b'<!DOCTYPE record><record/>',b'x'*65537):
            with self.assertRaises(ValueError):package.native_data_path(raw)

    def test_relocation_keeps_hashes_and_changes_only_paths(self):
        pins={role:dict(Path='runtime/payload/'+name,Sha256=str(i)*64) for i,(role,name) in enumerate((('Game','images/fm.exe.image'),('Helper','FmLauncher.dll'),('Resources','inputs/Resources/comps.efa'),('Module','inputs/Module/a.dll')))}
        result=package.relocated(pins)
        self.assertEqual(result['Game']['Path'],'game/modern/fm.exe');self.assertEqual(result['Helper']['Path'],'FmLauncher.dll')
        self.assertEqual(result['Module']['Path'],'runtime/inputs/Module/a.dll')
        self.assertEqual({k:p['Sha256']for k,p in pins.items()},{k:p['Sha256']for k,p in result.items()})
        self.assertEqual(pins['Game']['Path'],'runtime/payload/images/fm.exe.image')

    def test_escaping_output_refused_before_any_source_or_pref_read(self):
        with patch.object(package.binding,'verify') as check,patch.object(package,'checked_preference') as pref:
            with self.assertRaises(ValueError):package.prepare('unused','unused',wb.ROOT/'Dane','unused','new',wb.ROOT/'NOT_A_PACKAGE')
            check.assert_not_called();pref.assert_not_called()


if __name__=='__main__':unittest.main()
