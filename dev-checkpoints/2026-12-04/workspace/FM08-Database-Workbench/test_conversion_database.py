import copy
import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import conversion_database as db
import workbench as wb


class DatabaseFinalizationTests(unittest.TestCase):
    def fixture(self):
        root=wb.HERE/'runs'/('database-final-unit-'+uuid.uuid4().hex);source=root/'SI/CandidateEXT';source.mkdir(parents=True)
        for name in ('people_db.dat','server_db.dat','client_db.dat','lang_db.dat','manifest.json','SHA256SUMS.txt','WORKBENCH_TECHNICAL_FIXTURE.json','CandidateEXT.xml','edt/retain.ddt'):
            path=source/name;path.parent.mkdir(exist_ok=True);path.write_bytes(('SYNTHETIC UNIT DATA '+name).encode())
        post=root/'post.json';ack=root/'ack.json';wb.dump_new(post,{'status':'SYNTHETIC UNIT ONLY'});wb.dump_new(ack,{'actor':'SYNTHETIC UNIT ONLY'})
        result=dict(database=str(source),post_si_files=wb.inventory(source),source_era=dict(Schema=1,Policy='PRESERVE_SOURCE_ERA_V1',SourceDatabaseSha256='a'*64,NativeSeasonMappings={'2006':'2025/26','2007':'2026/27'}),source_server_sha256='a'*64,world_inventory_sha256='b'*64)
        return root,source,post,ack,result,{'profile_id':'SYNTHETIC_PROFILE'}

    def prepare(self):
        root,source,post,ack,result,profile=self.fixture()
        with patch.object(db,'checked_post',return_value=(result,{},profile)):
            actual=db.prepare(post,ack,root/'final')
        return root,source,result,profile,actual

    def test_roundtrip_preserves_every_file_and_archives_stale_root_claims(self):
        root,source,post,profile,result=self.prepare();dest=Path(result['database'])
        with patch.object(db,'checked_post',return_value=(post,{},profile)):
            checked=db.verify(root/'final')
        self.assertEqual(checked['files'],len(post['post_si_files'])+1)
        for name in post['post_si_files']:
            mapped=db.HISTORY+name if name in db.OLD_METADATA else name
            self.assertEqual((source/name).read_bytes(),(dest/mapped).read_bytes())
        self.assertFalse((dest/'DATABASE_INPUT.json').exists())
        self.assertFalse((dest/'SHA256SUMS.txt').exists())
        self.assertEqual(result['deployment_fields']['Annual.SourceEraDatabaseSha256'],'a'*64)
        self.assertNotEqual(result['deployment_fields']['DatabaseSourceSha256'],'a'*64)
        self.assertNotEqual(result['world_inventory_sha256'],post['world_inventory_sha256'])
        self.assertFalse(result['conversion_ready']);self.assertFalse(result['runtime_admitted'])
        self.assertEqual(wb.inventory(source),post['post_si_files'])

    def test_mapping_rejects_missing_metadata_collision_and_path_escape(self):
        base={x:{} for x in db.OLD_METADATA}
        for changes in ({},dict(base,**{db.HISTORY+'manifest.json':{}}),dict(base,**{'../outside':{}})):
            with self.assertRaises(ValueError):db.mappings(changes)

    def test_manifest_has_explicit_pending_runtime_and_no_final_world_self_hash(self):
        root,source,post,ack,result,profile=self.fixture()
        value=db.manifest(result,profile,'c'*64,source.name)
        self.assertTrue(value['SiVerified']);self.assertFalse(value['RuntimeVerified']);self.assertFalse(value['CompatibilityCatalogFinalized'])
        self.assertNotIn('DatabaseSourceSha256',value)
        self.assertNotIn(str(source),json.dumps(value))
        self.assertEqual(value['SourceEra'],result['source_era'])

    def test_existing_or_nonowned_output_rejected_before_source_checks(self):
        for target in (wb.ROOT/'Dane/db/UNIT_NOT_CREATED',wb.ROOT):
            with patch.object(db,'checked_post') as check:
                with self.assertRaises(ValueError):db.prepare('unused','unused',target)
                check.assert_not_called()

    def test_metadata_data_and_inventory_tampering_refused(self):
        for kind in ('manifest','native','extra','inventory'):
            root,source,post,profile,result=self.prepare();dest=Path(result['database'])
            if kind=='manifest':
                p=dest/'manifest.json';r=json.loads(p.read_text());r['RuntimeVerified']=True;p.write_text(json.dumps(r))
            elif kind=='native':(dest/'people_db.dat').write_bytes(b'CHANGED SYNTHETIC PROFILE')
            elif kind=='extra':(dest/'new.ddt').write_bytes(b'UNREVIEWED')
            else:(root/'final/DATABASE_INPUT.json').write_bytes(b'[]')
            with patch.object(db,'checked_post',return_value=(post,{},profile)):
                with self.subTest(kind=kind),self.assertRaises(ValueError):db.verify(root/'final')

    def test_receipt_era_destination_and_admission_tampering_refused(self):
        for kind in ('era','destination','runtime','catalog','ready','source_writes','schema'):
            root,source,post,profile,result=self.prepare();path=root/'final/RESULT.json';r=copy.deepcopy(result)
            if kind=='era':r['source_era']['SourceDatabaseSha256']='d'*64
            elif kind=='destination':r['database']=str(source)
            elif kind=='source_writes':r['source_writes']=True
            elif kind=='schema':r['schema']=True
            else:r[{'runtime':'runtime_admitted','catalog':'catalog_admitted','ready':'conversion_ready'}[kind]]=True
            path.write_text(json.dumps(r))
            with patch.object(db,'checked_post',return_value=(post,{},profile)):
                with self.subTest(kind=kind),self.assertRaises(ValueError):db.verify(root/'final')

    def test_technical_or_unconfirmed_si_report_rejected_without_copy(self):
        root,source,post,ack,result,profile=self.fixture()
        with self.assertRaisesRegex(ValueError,'actual post-SI'):db.prepare(post,ack,root/'final')
        self.assertFalse((root/'final').exists())


if __name__=='__main__':unittest.main()
