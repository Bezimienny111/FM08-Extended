import unittest
import competition_inventory as inventory


class ResourceInventoryTests(unittest.TestCase):
    def test_version_zero_is_description_not_deactivation_or_activity(self):
        r=inventory.xml_description('eur/example.xml',b'<properties competition="1301394"><integer id="version" value="0"/><integer id="type" value="club_champions_cup"/></properties>')
        self.assertEqual(r['competition_uid'],1301394);self.assertEqual(r['top_level_properties']['version']['value'],'0')
        self.assertIn('NOT_ACTIVE',r['scope'])

    def test_nation_template_and_resource_configuration_remain_distinct(self):
        r=inventory.xml_description('sco/sco.xml',b'<properties nation="795"><list id="stages"><record id="group"/></list></properties>')
        self.assertIsNone(r['competition_uid']);self.assertEqual(r['nation_attribute'],'795');self.assertEqual(r['stage_keys'],['group'])
        r=inventory.xml_description('config.xml',b'<record><boolean id="store_resource_list" value="true"/></record>')
        self.assertIsNone(r['competition_uid'])

    def test_unsupported_xml_and_duplicate_properties_refused(self):
        for raw in (b'<!DOCTYPE record><record/>',b'<properties competition="0"/>',b'<bad/>',b'<record><integer id="version" value="0"/><integer id="version" value="1"/></record>'):
            with self.assertRaises(ValueError):inventory.xml_description('bad.xml',raw)


if __name__=='__main__':unittest.main()
