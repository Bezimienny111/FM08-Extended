"""Prepare a separate checked GUI sibling;never launch or replace the active copy."""
import copy,json,shutil,subprocess
from pathlib import Path
import workbench as wb

def prepare():
    run=wb.HERE/'runs/reputation-rankinfo-trace-package-20261202-a';run.mkdir(exist_ok=False)
    old=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-Diagnostics'
    new=old.with_name('FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace')
    if new.exists():raise ValueError('New package directory required')
    build=wb.HERE/'runs/reputation-rankinfo-trace-native-20261202-a'
    pair=wb.HERE/'runs/reputation-rankinfo-trace-pair-20261202-a/pair-checks-a'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    def files(root):
        skip={'journals','logs','profils','league-changes','league-diagnostics'}
        return {str(p.relative_to(root)):wb.digest(p) for p in root.rglob('*') if p.is_file() and p.suffix!='.bak' and not any(x in skip for x in p.relative_to(root).parts)}
    def call(args,log):
        with log.open('x',encoding='utf-8') as stream:p=subprocess.run(list(map(str,args)),stdout=stream,stderr=subprocess.STDOUT)
        if p.returncode:raise ValueError('Actual GUI check refused;see '+str(log))
    before=files(old);runtime=files(old.parent/'runtime');wb.dump_new(run/'SOURCE_BEFORE.json',dict(Package=before,Runtime=runtime))
    record=load(build/'BUILD.json');assert all(wb.digest(Path(p))==h for p,h in record['Inputs'].items())
    sha=record['CandidateNativeSha256'];assert wb.digest(build/'Fm08UefaDraw.dll')==sha
    pp=load(pair/'runtime-binding-proof.json');assert pp['NativeDllSha256']==sha and pp['ControllerSha256']=='95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148'
    for relative in before:
        target=new/relative;target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(old/relative,target)
    for name in ('uefa-deployment.json','runtime-binding-proof.json','RC_MANIFEST.json','UefaLauncherPackage.json'):
        target=new/'ANCESTRY'/('pre-query-trace-'+name);target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(old/name,target)
    shutil.copyfile(build/'Fm08UefaDraw.dll',new/'native/Fm08UefaDraw.dll')
    shutil.copyfile(pair/'runtime-binding-proof.json',new/'runtime-binding-proof.json')
    original=load(old/'uefa-deployment.json');d=copy.deepcopy(original)
    d['Module']['Sha256']=sha;d['ModernMoney']['RuntimeProof']['Sha256']=wb.digest(new/'runtime-binding-proof.json')
    d['ReputationRefusalDiagnostics']['Build']=str(build/'BUILD.json')
    d['ReputationRankingTrial']['Status']='TWO_FULL_SEASONS_PODIUM_REPUTATION_PASS_QUERY_WINDOW_DIAGNOSTIC_PENDING'
    d['ReputationRankingTrial']['RequiredStart']='Existing corrected reputation checkpoint after protection;first enhanced load in fresh process'
    d['RankInfoQueryDiagnostics']=dict(Status='OWNED_CHECKED_FM_STARTUP_LOAD_PENDING',Build=str(build/'BUILD.json'),ABI=1,Bytes=393296,
        WindowBudget=32768,Capacity=4096,CountsChanged=False,ReputationsChanged=False,RawContextNotCanonicalAdmission=True)
    for key in ('Game','Seed','SeedJson','Helper','Resources','Cups','RulesSha256','DatabaseSourceSha256','Annual','DatabaseInput'):
        assert d[key]==original[key],key
    expected_money=copy.deepcopy(original['ModernMoney']);expected_money['RuntimeProof']['Sha256']=wb.digest(new/'runtime-binding-proof.json')
    assert d['ModernMoney']==expected_money
    (new/'uefa-deployment.json').write_text(json.dumps(d,indent=2),encoding='utf-8')
    outer=load(old/'UefaLauncherPackage.json');outer['ModernDeployment']['Sha256']=wb.digest(new/'uefa-deployment.json')
    (new/'UefaLauncherPackage.json').write_text(json.dumps(outer,indent=2),encoding='utf-8')
    dotnet=Path('C:/Program Files/dotnet/dotnet.exe')
    parser=wb.HERE/'runs/ucl-awards-audit-20261201-a/package-parser-check-a/FmLauncher.Tests.dll'
    catalog=wb.HERE/'runs/reputation-ranking-prototype-20261202-a/catalog-checks/FmLauncher.Tests.dll'
    call([dotnet,parser,new,run/'PACKAGE_READBACK.json'],run/'package-readback.log')
    call([dotnet,catalog,new,wb.ROOT/'Dane/db',run/'CATALOG_READBACK.json'],run/'catalog-readback.log')
    manifest=files(new);manifest.pop('RC_MANIFEST.json')
    (new/'RC_MANIFEST.json').write_text(json.dumps(dict(Status='PRIVATE_BOUNDED_RANK_QUERY_TRACE_FM_PENDING',Files=manifest,
        NativeSha256=sha,ControllerSha256=pp['ControllerSha256'],RulesSha256=d['RulesSha256'],Runtime='../runtime',GameStarted=False),indent=2),encoding='utf-8')
    assert files(old)==before and files(old.parent/'runtime')==runtime
    result=dict(Status='SEPARATE_PASSIVE_QUERY_TRACE_GUI_PREFLIGHT_PASS_NOT_STARTED',Launcher=str(new/'FmLauncher.exe'),ModuleSha256=sha,
        ControllerSha256=pp['ControllerSha256'],RulesSha256=d['RulesSha256'],OldPackageAndRuntimeUnchanged=True,
        CountsProjectionIncluded=False,SportingPolicyChanged=False,GameStarted=False,
        InputPins={str(p):wb.digest(p) for p in (Path(__file__),build/'BUILD.json',pair/'runtime-binding-proof.json',parser,catalog)},
        PackageFiles=files(new),Limits=['User must first protect G and authorize closing/restarting before this diagnostic copy is opened',
            'New module observes root query windows only;actual entry/lifecycle evidence still pending',
            'No reputation/source/annual-count changes,release or merge'])
    wb.dump_new(run/'PACKAGE.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','PackageFiles','Limits')}))

if __name__=='__main__':prepare()
