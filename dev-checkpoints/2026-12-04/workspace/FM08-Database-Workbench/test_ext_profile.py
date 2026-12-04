import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import ext_profile as ep
import workbench as wb


class TargetProfileTests(unittest.TestCase):
    def fixture(self):
        folder=wb.HERE/'runs'/('target-profile-test-'+uuid.uuid4().hex);folder.mkdir()
        def write(name,data):
            path=folder/name
            with path.open('xb') as f:f.write(data)
            return dict(Path=name,Sha256=wb.digest(path))
        d=dict(Schema=3,Status='PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE',RulesSha256='a'*64)
        for key in ep.MAIN_ROLES:d[key]=write('FmLauncher.dll' if key=='Helper' else key+'.bin',('TEST_ONLY_'+key).encode())
        d['Cups']={str(uid):write(str(uid)+'.xml',b'TEST_XML') for uid in ep.CUPS}
        d['Annual']={key:write(key+'.json',b'{}') for key in ep.ANNUAL_ROLES}
        d['ModernMoney']={key:write(key+'.json',b'{}') for key in ep.MONEY_ROLES[:2]}
        proof=dict(Status='PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM',NativeDispatch='PASS',ManagedMoneySaveLoad='PASS',ControllerSha256=d['Helper']['Sha256'],NativeDllSha256=d['Module']['Sha256'],RatesSha256=d['ModernMoney']['Rates']['Sha256'],ApprovalSha256=d['ModernMoney']['Approval']['Sha256'])
        d['ModernMoney']['RuntimeProof']=write('proof.json',json.dumps(proof).encode())
        catalog=write('database-catalog.json',b'{}');deployment=write('uefa-deployment.json',json.dumps(d).encode())
        outer=dict(Schema=1,Catalog=catalog,ModernDeployment=deployment,RulesSha256=d['RulesSha256'],GameSha256=d['Game']['Sha256'])
        write('UefaLauncherPackage.json',json.dumps(outer).encode());return folder,d,outer
    def rewrite_deployment(self,folder,d,outer):
        (folder/'uefa-deployment.json').write_text(json.dumps(d),encoding='utf-8');outer['ModernDeployment']['Sha256']=wb.digest(folder/'uefa-deployment.json')
        (folder/'UefaLauncherPackage.json').write_text(json.dumps(outer),encoding='utf-8')
    def test_all_active_roles_and_mutated_helper(self):
        folder,_,_=self.fixture();_,_,pins,_=ep.active_inputs(folder)
        self.assertEqual(len(pins),16)
        (folder/'FmLauncher.dll').write_bytes(b'CHANGED_TEST_HELPER')
        with self.assertRaisesRegex(ValueError,'hash mismatch'):ep.active_inputs(folder)
    def test_stale_runtime_proof_cannot_be_fixed_by_outer_hash_only(self):
        folder,d,outer=self.fixture();proof=json.loads((folder/'proof.json').read_text(encoding='utf-8'));proof['ControllerSha256']='b'*64
        (folder/'proof.json').write_text(json.dumps(proof),encoding='utf-8');d['ModernMoney']['RuntimeProof']['Sha256']=wb.digest(folder/'proof.json');self.rewrite_deployment(folder,d,outer)
        with self.assertRaisesRegex(ValueError,'ControllerSha256'):ep.active_inputs(folder)
    def test_unknown_controller_never_reaches_managed_execution(self):
        folder,_,_=self.fixture()
        with patch.object(ep.managed,'check',side_effect=AssertionError('Unknown assembly must not execute')):
            with self.assertRaisesRegex(ValueError,'reviewed target matrix'):ep.build(folder,folder)
    def test_outer_paths_and_hash_types(self):
        folder,_,_=self.fixture();file=folder.parent/('scope-test-'+uuid.uuid4().hex);file.write_bytes(b'TEST_ONLY')
        with self.assertRaises(ValueError):ep.resolve_pin(folder,dict(Path=str(file),Sha256=wb.digest(file)),folder)
        with self.assertRaises(ValueError):ep.resolve_pin(folder,dict(Path='Game.bin',Sha256=None),folder)
    def test_exact_target_revision_rejects_rebound_unreviewed_input(self):
        row=ep.read_json(ep.TARGETS)['targets'][0]
        pins={k:dict(Sha256=v,Path=k) for k,v in row['active_input_sha256'].items()};d=dict(RulesSha256=row['rules_sha256'])
        self.assertEqual(ep.target_identity(d,pins)['id'],row['id'])
        pins['Seed']['Sha256']='f'*64
        with self.assertRaisesRegex(ValueError,'reviewed target revision'):ep.target_identity(d,pins)
    def test_native_names_are_separate_from_presentation_aliases(self):
        self.assertEqual(ep.sporting_name_uid(1301394,'leag'),145)
        self.assertEqual(ep.sporting_name_uid(1301396,'e1mn'),149)
        self.assertEqual(ep.sporting_name_uid(1301394,'c4ch'),6)
        labels=ep.literals(wb.ROOT/'FM08-Database-Tools/operations/stage_uefa_round_names.py',{'ROUND_NAMES'})['ROUND_NAMES']
        self.assertEqual(labels['leag'],186);self.assertNotEqual(labels['e1mn'],149)
    def test_competition_name_uid_keys_survive_json_roundtrip(self):
        names=ep.competition_name_definitions(wb.ROOT/'FM08-Database-Tools/operations/stage_uefa_competition_names.py')
        self.assertEqual(names,json.loads(json.dumps(names,ensure_ascii=False)))
        self.assertEqual(set(names['NAMES_EN']),set(map(str,ep.CUPS)))
    def test_swapped_or_missing_initial_seasons_refused(self):
        folder,_,_=self.fixture();draw=folder/'first.json';domestic=folder/'initial.json'
        d=dict(Schema=2,Seasons=[dict(NativeSeason=2006,Data=dict(SourceSeason='2026/27',Rows=[])),dict(NativeSeason=2007,Data=dict(SourceSeason='2025/26',Rows=[]))])
        s=dict(Seasons=[dict(NativeSeason=2006,CompetitionSeason='2025/26',Countries=[],Titleholders=[]),dict(NativeSeason=2007,CompetitionSeason='2026/27',Countries=[],Titleholders=[])])
        draw.write_text(json.dumps(d),encoding='utf-8');domestic.write_text(json.dumps(s),encoding='utf-8')
        paths={'Annual:FirstDraw':draw,'Annual:InitialDomesticResults':domestic}
        with self.assertRaisesRegex(ValueError,'Swapped'):ep.season_requirements(paths)
        d['Seasons']=d['Seasons'][:1];draw.write_text(json.dumps(d),encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'Both explicit'):ep.season_requirements(paths)


if __name__=='__main__':unittest.main()
