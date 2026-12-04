import copy
import hashlib
import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import conversion_finalize as cf
import workbench as wb


class FinalizationTests(unittest.TestCase):
    def folder(self):
        p=wb.HERE/'runs'/('finalization-unit-'+uuid.uuid4().hex);p.mkdir();return p

    def test_world_hash_matches_original_sorted_path_json_algorithm(self):
        folder=self.folder()
        for name in ('z.dat','A.dat','SHA256SUMS.txt','server_db.dat','manifest.json','nested/item.ddt'):
            p=folder/name;p.parent.mkdir(exist_ok=True);p.write_bytes(('SYNTHETIC '+name).encode())
        files=wb.inventory(folder);rows,payload,identity=cf.world_inventory(files)
        legacy=[dict(Path=str(p.relative_to(folder)),Sha256=wb.digest(p)) for p in sorted(folder.rglob('*')) if p.is_file()]
        self.assertEqual(rows,legacy);self.assertEqual(payload,json.dumps(legacy,sort_keys=True).encode('utf-8'))
        self.assertEqual(identity,hashlib.sha256(json.dumps(legacy,sort_keys=True).encode()).hexdigest())
        self.assertNotEqual(identity,files['server_db.dat']['sha256'])
        self.assertEqual(json.loads(payload),rows)

    def test_world_identity_covers_manifest_and_extra_inputs_not_absolute_root(self):
        files={'server_db.dat':dict(sha256='a'*64,bytes=10),'manifest.json':dict(sha256='b'*64,bytes=10),'lnc/fake.lnc':dict(sha256='c'*64,bytes=10)}
        original=cf.world_inventory(files)[2]
        for name in files:
            changed=copy.deepcopy(files);changed[name]['sha256']='d'*64
            self.assertNotEqual(original,cf.world_inventory(changed)[2])
        changed=copy.deepcopy(files);changed['extra.ddt']=dict(sha256='e'*64,bytes=1)
        self.assertNotEqual(original,cf.world_inventory(changed)[2])
        self.assertNotIn('Source',cf.world_inventory(files)[1].decode())
        for bad in ({'../escape':dict(sha256='a'*64)},{str(wb.ROOT/'outside.dat'):dict(sha256='a'*64)},{}):
            with self.assertRaises(ValueError):cf.world_inventory(bad)

    def test_all_protected_exports_required_and_any_delta_refused(self):
        baseline=dict(exports={n:'a'*64 for n in cf.CSV});cf.compare_exports(baseline,copy.deepcopy(baseline))
        for name in cf.CSV:
            changed=copy.deepcopy(baseline);changed['exports'][name]='b'*64
            with self.assertRaises(ValueError):cf.compare_exports(baseline,changed)
        changed=copy.deepcopy(baseline);changed['exports'].pop('players.csv')
        with self.assertRaises(ValueError):cf.compare_exports(baseline,changed)

    def test_unknown_stage_status_refuses_before_copy_or_compilation(self):
        folder=self.folder();stage=folder/'stage';stage.mkdir()
        wb.dump_new(stage/'RESULT.json',dict(status='BUILD_ONLY_NO_READBACK'));wb.dump_new(stage/'COPY_PROOF.json',{})
        out=folder/'review'
        with patch.object(cf.ep,'check') as compiler:
            with self.assertRaisesRegex(ValueError,'Independent native'):cf.prepare(stage,folder/'baseline',folder/'seed',folder/'consumer',out)
            compiler.assert_not_called()
        self.assertFalse(out.exists())

    def review_fixture(self):
        folder=self.folder();source=folder/'source';source.mkdir();target=folder/'database/CandidateEXT';target.mkdir(parents=True)
        (target/'server_db.dat').write_bytes(b'FAKE_UNIT_INPUT');files=wb.inventory(target)
        r=dict(schema=1,status='PREPARED_ISOLATED_SI_REVIEW_NATIVE_IDENTITY_NOT_SI_OR_RUNTIME_ADMITTED',source=str(source),source_files={},database=str(target),pre_si_files=files,input_pins={},builder_sha256=wb.digest(Path(cf.__file__)))
        wb.dump_new(folder/'REVIEW.json',r)
        ack=dict(schema=1,action='SI_EDITOR_OPEN_SAVE_CLOSE_CONFIRMED',actor='USER',database=str(target),confirmed_files=files,statement='SYNTHETIC UNIT FIXTURE ONLY, not a real editor observation')
        return folder,target,r,ack

    def test_no_editor_acceptance_from_timestamps_tool_claim_or_wrong_snapshot(self):
        for change in ('tool','no_statement','wrong_snapshot','wrong_database','wrong_action','boolean_schema'):
            folder,target,r,ack=self.review_fixture()
            if change=='tool':ack['actor']='AUTOMATIC_TOOL_INFERENCE'
            elif change=='no_statement':ack['statement']=''
            elif change=='wrong_snapshot':ack['confirmed_files']['server_db.dat']['sha256']='0'*64
            elif change=='wrong_database':ack['database']=str(folder/'other')
            elif change=='wrong_action':ack['action']='FILE_MTIME_CHANGED'
            else:ack['schema']=True
            wb.dump_new(folder/'ACK.json',ack);out=folder/'post-si'
            with patch.object(cf.native_export,'export') as parser:
                with self.subTest(change=change),self.assertRaisesRegex(ValueError,'user-confirmed'):cf.post_si(folder/'REVIEW.json',folder/'ACK.json',out)
                parser.assert_not_called()
            self.assertFalse(out.exists())

    def test_si_adding_or_removing_inputs_requires_review_before_native_export(self):
        folder,target,r,ack=self.review_fixture();(target/'added.ddt').write_bytes(b'NEW_DIRECTIVE');ack['confirmed_files']=wb.inventory(target);wb.dump_new(folder/'ACK.json',ack)
        out=folder/'post-si'
        with patch.object(cf.native_export,'export') as parser:
            with self.assertRaisesRegex(ValueError,'added/removed'):cf.post_si(folder/'REVIEW.json',folder/'ACK.json',out)
            parser.assert_not_called()
        self.assertFalse(out.exists())


if __name__=='__main__':unittest.main()
