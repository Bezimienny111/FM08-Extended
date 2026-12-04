import hashlib
import unittest
import xml.etree.ElementTree as ET
import competition_inventory
import conversion_audit as audit
import superleague_resources as resources


class HostResourceTests(unittest.TestCase):
    def test_country_only_new_league_one_rule_without_nationality_or_reserve_definitions(self):
        root=ET.fromstring(resources.country_xml(1900000001))
        self.assertEqual(root.attrib,dict(nation='793'))
        for key in ['division_levels','competitions']:
            self.assertEqual([n.get('competition') for n in root.findall("list[@id='"+key+"']/record")],['1900000001'])
        self.assertEqual(root.find("list[@id='required_teams']/record").get('number_teams'),'20')
        self.assertEqual(len(root.findall("list[@id='fixture_rules']/record")),1)
        self.assertEqual(len(root.findall(".//list[@id='squad_selection_rules']/*")),0)
        self.assertIsNone(root.find("flags[@id='reserve_teams']"))
        self.assertIsNone(root.find("list[@id='reserve_leagues']"))

    def test_league_closed380_and_zero_is_only_stock_money_guard(self):
        root=ET.fromstring(resources.league_xml(1900000001))
        stage=root.find("list[@id='stages']/record")
        self.assertEqual(len(root.findall("list[@id='stages']/record")),1)
        self.assertEqual(stage.get('type'),'league')
        self.assertEqual(stage.find("integer[@id='number_teams']").get('value'),'20')
        self.assertEqual(stage.find("integer[@id='number_rounds']").get('value'),'2')
        self.assertEqual(stage.find("list[@id='schedule']/record/integer[@id='number_dates']").get('value'),'38')
        self.assertEqual(root.find("integer[@id='initial_tv_money']").get('value'),'0')
        self.assertEqual([n.get('value') for n in stage.findall("list[@id='prize_money']/integer")],['0']*20)
        self.assertFalse(any(n.get('id') in ['promotion','relegation','qualification','top_playoff','bottom_playoff'] for n in root.iter()))

    def test_calendar_capacity25years_is_not_a_native_calendar_claim(self):
        for year in range(2006,2031):
            row=resources.calendar_slots(year)
            self.assertGreaterEqual(row['candidate_slots'],38);self.assertFalse(row['native_calendar_tested'])

    def test_archive_original_payload_members_preserved_and_duplicate_refused(self):
        p=audit.load_pure(competition_inventory.EFA_READER,'resource_test_efa')
        raw=p.repack(dict(header=p.OUTER_HEADER,data=b'\x05\0\0\0\0',tree=dict(name='',files=[],directories=[]),members={}))
        arc=p.add_member(p.parse(raw),'sco/sco.xml',b'<properties nation="793"/>')
        arc=p.add_member(arc,'config.xml',b'<record/>');raw=p.repack(arc)
        output,proof=resources.archive_bytes(raw,hashlib.sha256(raw).hexdigest(),resources.country_xml(1900000001),resources.league_xml(1900000001),p)
        self.assertEqual(proof['resulting_members'],3)
        self.assertEqual(p.parse(output)['members']['config.xml'],b'<record/>')
        self.assertTrue(proof['original_payload_preserved'])
        with self.assertRaises(ValueError):resources.archive_bytes(output,hashlib.sha256(output).hexdigest(),resources.country_xml(1900000001),resources.league_xml(1900000001),p)


if __name__=='__main__':unittest.main()
