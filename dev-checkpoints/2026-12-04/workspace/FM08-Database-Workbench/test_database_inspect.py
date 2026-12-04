import json
from pathlib import Path
import struct
import unittest
import uuid
import zlib
import database_inspect as di


class IntakeTests(unittest.TestCase):
    def fixture(self,name='LOOKS_EXT_BUT_UNDECLARED'):
        root=Path(__file__).resolve().parent/'runs'/('intake-test-'+uuid.uuid4().hex);root.mkdir();source=root/name;source.mkdir()
        for file in di.MAIN+di.HISTORY:
            payload=struct.pack('<iiii',7,1,1,1)+b'\0'*64
            (source/file).write_bytes(di.expected_header(file)+(payload if file=='lang_db.dat' else zlib.compress(payload)))
        (source/(source.name+'.xml')).write_text('<properties><string id="required_version" value="8.0.2"/></properties>',encoding='utf-8')
        return source
    def test_candidate_is_never_conversion_ready_or_suffix_ext(self):
        r=di.inspect_source(self.fixture());self.assertTrue(r['recognized_format']);self.assertFalse(r['conversion_ready'])
        self.assertEqual(r['declaration']['classification'],'UNDECLARED_CANDIDATE_NOT_COMPATIBILITY_PROOF')
        self.assertIn('STRUCTURES_PENDING',r['status'])
    def test_fm07_signature_refused_even_with_802_xml(self):
        source=self.fixture();path=source/'people_db.dat';data=path.read_bytes();path.write_bytes(di.HEADER_702+data[9:])
        r=di.inspect_source(source);self.assertFalse(r['recognized_format']);self.assertIn('signature',' '.join(r['reasons']))
    def test_wrong_required_version_refused(self):
        source=self.fixture();(source/(source.name+'.xml')).write_text('<properties><string id="required_version" value="7.0.2"/></properties>',encoding='utf-8')
        self.assertIn('7.0.2',' '.join(di.inspect_source(source)['reasons']))
    def test_missing_history_and_save_input_refused(self):
        source=self.fixture();missing=source.parent/'missing';missing.mkdir()
        for name in di.MAIN:(missing/name).write_bytes((source/name).read_bytes())
        (missing/'missing.xml').write_bytes((source/(source.name+'.xml')).read_bytes())
        r=di.inspect_source(missing);self.assertFalse(r['recognized_format']);self.assertIn('Incomplete database',' '.join(r['reasons']))
        (source/'pl_hist_index.dat').write_bytes(b'')
        r=di.inspect_source(source);self.assertFalse(r['recognized_format'])
        r=di.inspect_source(source/'people_db.dat');self.assertFalse(r['recognized_format']);self.assertIn('single files',' '.join(r['reasons']))
    def test_corrupt_compression_and_manifest_conflict_refused(self):
        source=self.fixture();path=source/'people_db.dat';path.write_bytes(path.read_bytes()[:-2])
        self.assertFalse(di.inspect_source(source)['recognized_format'])
        source=self.fixture();(source/'manifest.json').write_text(json.dumps(dict(Variant='CLASSIC',RequiresModernUefaModule=True)),encoding='utf-8')
        self.assertFalse(di.inspect_source(source)['recognized_format'])
    def test_explicit_ext_declaration_is_not_reconversion_admission(self):
        source=self.fixture('ORDINARY_NAME');(source/'manifest.json').write_text(json.dumps(dict(Variant='EXT',RequiresModernUefaModule=True)),encoding='utf-8')
        r=di.inspect_source(source);self.assertTrue(r['recognized_format']);self.assertFalse(r['conversion_ready'])
        self.assertTrue(r['declaration']['classification'].startswith('DECLARED_EXT'))
    def test_history_data_header_is_distinct_from_game_index(self):
        source=self.fixture();path=source/'pl_hist_dt.dat';data=path.read_bytes();path.write_bytes(di.HEADER_802+data[9:])
        self.assertFalse(di.inspect_source(source)['recognized_format'])


if __name__=='__main__':unittest.main()
