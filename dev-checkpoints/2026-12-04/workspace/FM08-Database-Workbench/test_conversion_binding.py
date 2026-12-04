import copy
import unittest
from unittest.mock import patch
import conversion_binding as binding
import workbench as wb


class BindingTests(unittest.TestCase):
    def values(self):
        era=dict(Schema=1,Policy='PRESERVE_SOURCE_ERA_V1',SourceDatabaseSha256='a'*64,NativeSeasonMappings={'2006':'2006/07','2007':'2007/08'})
        return era,'b'*64,'c'*64

    def test_revision_binds_original_final_and_rules_independently(self):
        era,world,rules=self.values();original=binding.revision(era,world,rules)
        other=copy.deepcopy(era);other['SourceDatabaseSha256']='d'*64
        for values in ((other,world,rules),(era,'d'*64,rules),(era,world,'d'*64)):
            self.assertNotEqual(original,binding.revision(*values))
        self.assertEqual(original,binding.revision(copy.deepcopy(era),world,rules))

    def test_spec_preserves_separate_hashes_relative_roles_and_unadmitted_state(self):
        era,world,rules=self.values();pins={'Helper':dict(Path='FmLauncher.dll',Sha256='d'*64),'Annual:FirstDraw':dict(Path='inputs/FirstDraw.json',Sha256='e'*64)}
        value=binding.spec(era,world,rules,'CandidateEXT',pins)
        self.assertEqual(value['DatabaseSourceSha256'],world)
        self.assertEqual(value['AnnualSourceEraDatabaseSha256'],era['SourceDatabaseSha256'])
        self.assertEqual(value['Runtime']['ActiveInputs']['Helper']['Path'],'runtime/payload/FmLauncher.dll')
        self.assertEqual(value['Database']['Inventory'],'DATABASE_INPUT.json')
        self.assertFalse(value['CatalogAdmitted']);self.assertFalse(value['RuntimeAdmitted']);self.assertFalse(value['ConversionReady'])
        self.assertEqual(value['SourceEra'],era)

    def test_nonowned_output_rejected_before_source_checks(self):
        with patch.object(binding.database,'verify') as check:
            with self.assertRaises(ValueError):binding.prepare('notread','notread',wb.ROOT/'Dane/db/UNCREATED_BINDING')
            check.assert_not_called()


if __name__=='__main__':unittest.main()
