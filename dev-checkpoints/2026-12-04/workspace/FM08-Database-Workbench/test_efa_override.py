import hashlib
import unittest
import conversion_audit as audit
import competition_inventory
import efa_override


class EfaOverrideTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.parser = audit.load_pure(competition_inventory.EFA_READER, 'test_efa_override_reader')

    def fixture(self):
        p = self.parser
        raw = p.repack(dict(header=p.OUTER_HEADER, data=b'\x05\0\0\0\0',
                            tree=dict(name='', files=[], directories=[]), members={}))
        arc = p.add_member(p.parse(raw), 'sco/sco.xml', b'<properties nation="793"/>')
        arc = p.add_member(arc, 'sco/sco_first.xml', b'<properties competition="46"/>')
        return p.repack(arc)

    def change(self):
        return {'sco/sco.xml':dict(expected_old_sha256=hashlib.sha256(b'<properties nation="793"/>').hexdigest(),
                                   content=b'<properties nation="793"><integer id="version" value="1"/></properties>')}

    def test_new_effective_xml_old_payload_and_other_member_exact(self):
        raw = self.fixture(); original = self.parser.parse(raw)
        output, proof = efa_override.override_bytes(raw, self.change(), hashlib.sha256(raw).hexdigest(), self.parser)
        actual = self.parser.parse(output)
        self.assertEqual(actual['data'][4:len(original['data'])], original['data'][4:])
        self.assertEqual(actual['members']['sco/sco_first.xml'], original['members']['sco/sco_first.xml'])
        self.assertEqual(actual['members']['sco/sco.xml'], self.change()['sco/sco.xml']['content'])
        self.assertTrue(proof['original_payload_bytes_preserved'])
        self.assertEqual(len(actual['members']), 2)
        self.assertEqual(self.parser.repack(original), raw)

    def test_expected_archive_old_xml_and_noop_are_refused(self):
        raw = self.fixture(); sha = hashlib.sha256(raw).hexdigest()
        with self.assertRaises(ValueError): efa_override.override_bytes(raw, self.change(), '0'*64, self.parser)
        changed = self.change(); changed['sco/sco.xml']['expected_old_sha256'] = '0'*64
        with self.assertRaises(ValueError): efa_override.override_bytes(raw, changed, sha, self.parser)
        changed = self.change(); changed['sco/sco.xml']['content'] = b'<properties nation="793"/>'
        with self.assertRaises(ValueError): efa_override.override_bytes(raw, changed, sha, self.parser)

    def test_case_alias_missing_traversal_and_entity_are_refused(self):
        raw = self.fixture(); sha = hashlib.sha256(raw).hexdigest(); value = self.change()['sco/sco.xml']
        for path in ['SCO/sco.xml', 'new.xml', '../sco.xml', '/sco.xml']:
            with self.assertRaises(ValueError): efa_override.override_bytes(raw, {path:value}, sha, self.parser)
        value = dict(value, content=b'<!DOCTYPE properties [<!ENTITY x "x">]><properties/>')
        with self.assertRaises(ValueError): efa_override.override_bytes(raw, {'sco/sco.xml':value}, sha, self.parser)


if __name__ == '__main__': unittest.main()
