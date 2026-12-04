import hashlib
import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import conversion_stage as stage
import database_inspect
import workbench as wb


class CopyStageTests(unittest.TestCase):
    def fixture(self):
        run=wb.HERE/'runs'/('copy-stage-test-'+uuid.uuid4().hex);run.mkdir();source=run/'SOURCE';source.mkdir()
        for name in stage.CHANGED|{'people_db.dat'}:(source/name).write_bytes(('old '+name).encode())
        (source/'SOURCE.xml').write_bytes(b'<properties version="1"><string id="name" value="SOURCE"/><string id="author" value="Kept"/><string id="required_version" value="8.0.2"/><string id="unknown" value="Preserved"/></properties>')
        wb.dump_new(source/'manifest.json',dict(Variant='CLASSIC',Status='OLD_SOURCE_ACCEPTANCE'))
        (source/'SHA256SUMS.txt').write_text('OLD SOURCE SUMS',encoding='utf-8')
        files=wb.inventory(source);buffers={name:('new '+name).encode() for name in stage.CHANGED}
        native={name:dict(compressed_sha256=hashlib.sha256(buffers[name]).hexdigest(),inverse_expanded_exact=True,reviewed_new_records_exact=True) for name in ('client_db.dat','server_db.dat')}
        proof=dict(status='PASS_NATIVE_LANG_IN_MEMORY_TRANSFORMS_INVERSE_NOT_DATABASE_COPY',source=str(source),source_files=files,native_files_written=0,profile_id='FIXTURE',native=dict(files=native),language=dict(compressed_sha256=hashlib.sha256(buffers['lang_db.dat']).hexdigest(),languages=[dict(inverse_expanded_exact=True,reviewed_alias_payload_and_flags_exact=True) for _ in range(20)]))
        return run,source,buffers,proof

    def write(self,run,source,buffers,proof,name='CandidateEXT'):
        with patch.object(stage,'validate_registry',return_value=dict(evidence_scope='TECHNICAL_TEST_ONLY')):
            registry=run/'registry.json'
            if not registry.exists():wb.dump_new(registry,dict(schema=1))
            return stage.write_copy(source,run/name,buffers,proof,registry)

    def test_new_copy_preserves_source_unknown_metadata_and_moves_only_copy_provenance(self):
        run,source,buffers,proof=self.fixture();result=self.write(run,source,buffers,proof);dest=Path(result['destination'])
        self.assertEqual(wb.inventory(source),proof['source_files']);self.assertEqual((dest/'people_db.dat').read_bytes(),(source/'people_db.dat').read_bytes())
        meta=database_inspect.metadata(dest/'CandidateEXT.xml');self.assertEqual(meta['name'],'CandidateEXT');self.assertEqual(meta['unknown'],'Preserved')
        self.assertEqual((dest/'_workbench_source_provenance/SHA256SUMS.txt').read_bytes(),(source/'SHA256SUMS.txt').read_bytes())
        manifest=json.loads((dest/'manifest.json').read_text(encoding='utf-8'));self.assertEqual(manifest['Variant'],'EXT');self.assertFalse(manifest['SiVerified'])
        self.assertIn('NOT_FOR_GAME',manifest['Status']);self.assertFalse(result['conversion_ready'])

    def test_existing_destination_and_bad_buffer_never_overwrite(self):
        run,source,buffers,proof=self.fixture();dest=run/'ExistingEXT';dest.mkdir();(dest/'keep.txt').write_bytes(b'preserved')
        with self.assertRaises(ValueError):self.write(run,source,buffers,proof,'ExistingEXT')
        self.assertEqual((dest/'keep.txt').read_bytes(),b'preserved')
        with self.assertRaisesRegex(ValueError,'buffer differs'):self.write(run,source,dict(buffers,**{'client_db.dat':b'altered'}),proof)
        self.assertFalse((run/'CandidateEXT').exists());self.assertEqual(wb.inventory(source),proof['source_files'])

    def test_stale_source_or_false_inverse_refuses_before_candidate(self):
        run,source,buffers,proof=self.fixture();proof['language']['languages'][0]['inverse_expanded_exact']=False
        with self.assertRaisesRegex(ValueError,'inverse'):self.write(run,source,buffers,proof)
        self.assertFalse((run/'CandidateEXT').exists())
        proof['language']['languages'][0]['inverse_expanded_exact']=True;(source/'people_db.dat').write_bytes(b'changed source')
        with self.assertRaisesRegex(ValueError,'Source changed'):self.write(run,source,buffers,proof)
        self.assertFalse((run/'CandidateEXT').exists())

    def test_duplicate_native_metadata_name_is_refused(self):
        with self.assertRaises(ValueError):stage.metadata(b'<properties><string id="name"/><string id="name"/></properties>','EXT')


if __name__=='__main__':unittest.main()
