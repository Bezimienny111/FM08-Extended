import unittest
from unittest.mock import patch
import conversion_catalog as catalog
import workbench as wb


class CatalogTests(unittest.TestCase):
    def test_explicit_ext_all_file_pins_and_no_classic_allow_list(self):
        files={'people_db.dat':dict(sha256='a'*64,bytes=3),'manifest.json':dict(sha256='b'*64,bytes=2)}
        value=catalog.catalog('CandidateEXT','c'*64,files)
        self.assertEqual(value['Schema'],2);self.assertEqual(value['ModernOnlyDirectories'],['CandidateEXT'])
        self.assertEqual(len(value['Databases']),1);row=value['Databases'][0]
        self.assertEqual(row['Variant'],'EXT');self.assertEqual(row['Xml'],'CandidateEXT.xml');self.assertEqual(len(row['Files']),2)
        self.assertEqual(row['RulesSha256'],'c'*64)

    def test_escaping_name_or_unbound_rules_refused(self):
        for name,rules in (('../outside','a'*64),('','a'*64),('CandidateEXT','not-rules')):
            with self.assertRaises(ValueError):catalog.catalog(name,rules,{'a':dict(sha256='b'*64,bytes=1)})

    def test_nonowned_output_rejected_before_source_checks(self):
        with patch.object(catalog.binding,'verify') as check:
            with self.assertRaises(ValueError):catalog.prepare('unused',wb.ROOT/'Dane/db/UNCREATED_CATALOG')
            check.assert_not_called()


if __name__=='__main__':unittest.main()
