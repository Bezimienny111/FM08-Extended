"""Prepare/read back a separate complete annual-count GUI,without starting FM."""
import copy,json,shutil,subprocess
from pathlib import Path
import era_consumer as ec
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-package-20261203-a';out.mkdir(exist_ok=False)
    old=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace'
    new=old.with_name('FM08-Extended-Launcher-X54-AnnualRankInfo');assert not new.exists()
    native=wb.HERE/'runs/reputation-rankinfo-hookup-native-20261203-d'
    helper=wb.HERE/'runs/reputation-rankinfo-managed-plan-20261203-b/controller'
    pair=wb.HERE/'runs/reputation-rankinfo-full-pair-20261203-b/pair-checks-a'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    def files(root):
        skip={'journals','logs','profils','league-changes','league-diagnostics'}
        return {str(p.relative_to(root)):wb.digest(p) for p in root.rglob('*') if p.is_file() and p.suffix!='.bak' and not any(x in skip for x in p.relative_to(root).parts)}
    def call(args,log):
        with log.open('x',encoding='utf-8') as stream:result=subprocess.run(list(map(str,args)),stdout=stream,stderr=subprocess.STDOUT)
        if result.returncode:raise ValueError('Actual GUI readback refused; retained '+str(log))
    n=load(native/'BUILD.json');c=load(helper/'build.json');p=load(pair/'runtime-binding-proof.json')
    assert wb.digest(native/'Fm08UefaDraw.dll')==n['CandidateNativeSha256']==p['NativeDllSha256']
    assert wb.digest(helper/'FmLauncher.dll')==c['CandidateSha256']==p['ControllerSha256']
    assert all(wb.digest(Path(x))==h for x,h in n['InputPins'].items())
    assert all(wb.digest(helper/x)==h for x,h in c['Outputs'].items())
    pending=wb.HERE/'runs/reputation-rankinfo-annual-pending-20261203-a/RESULT.json';pr=load(pending)
    assert all(wb.digest(Path(x))==h for x,h in pr['InputPins'].items())
    before=files(old);runtime=files(old.parent/'runtime');wb.dump_new(out/'SOURCE_BEFORE.json',dict(Package=before,Runtime=runtime))
    for relative in before:
        target=new/relative;target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(old/relative,target)
    for name in ('uefa-deployment.json','runtime-binding-proof.json','RC_MANIFEST.json','UefaLauncherPackage.json'):
        target=new/'ANCESTRY'/('pre-annual-counts-'+name);target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(old/name,target)
    shutil.copyfile(native/'Fm08UefaDraw.dll',new/'native/Fm08UefaDraw.dll');shutil.copyfile(helper/'FmLauncher.dll',new/'FmLauncher.dll')
    shutil.copyfile(pair/'runtime-binding-proof.json',new/'runtime-binding-proof.json')
    original=load(old/'uefa-deployment.json');d=copy.deepcopy(original)
    d['Module']['Sha256']=n['CandidateNativeSha256'];d['Helper']['Sha256']=c['CandidateSha256']
    d['ModernMoney']['RuntimeProof']['Sha256']=wb.digest(new/'runtime-binding-proof.json')
    d['ReputationRefusalDiagnostics']['Build']=str(native/'BUILD.json')
    d.pop('RankInfoQueryDiagnostics',None)
    d['ReputationRankingTrial']['Status']='CORRECTED_STAGE_RANKS_PRESERVED_ANNUAL_COUNTS_FM_PENDING'
    d['ReputationRankingTrial']['RequiredStart']='Protected corrected J,not the overwritten normal save;fresh process only'
    d['AnnualRoundCounts']=dict(Status='COMPLETE_OWNED_CHECKED_CANDIDATE_FM_STARTUP_LOAD_PENDING',
        NativeBuild=str(native/'BUILD.json'),ControllerBuild=str(helper/'build.json'),PairProof=str(pair/'runtime-binding-proof.json'),
        ControlABI=1,ControlBytes=64+32+301*25964,Source='Complete authenticated qualifying graph for each consecutive season',
        CurrentAndArchive=True,InitialAndAnnual=True,CompanionSchemaChanged=False,GameStarted=False)
    for key in ('Game','Seed','SeedJson','Resources','Cups','RulesSha256','DatabaseSourceSha256','Annual','DatabaseInput'):
        assert d[key]==original[key],key
    money=copy.deepcopy(original['ModernMoney']);money['RuntimeProof']['Sha256']=wb.digest(new/'runtime-binding-proof.json');assert d['ModernMoney']==money
    (new/'uefa-deployment.json').write_text(json.dumps(d,indent=2),encoding='utf-8')
    outer=load(old/'UefaLauncherPackage.json');outer['ModernDeployment']['Sha256']=wb.digest(new/'uefa-deployment.json')
    (new/'UefaLauncherPackage.json').write_text(json.dumps(outer,indent=2),encoding='utf-8')
    (new/'README_RANKING_TRIAL.txt').write_text('PRIVATE annual round-count candidate. Not a release.\nFresh-process test must be agreed before opening.\nFirst checkpoint: protected UEFA_REPUTATION_DIAG_J.fm (4 September 2009),1290 credits.\nRead current 2009 and archive 2008 before holiday or saving.\nExisting QueryTrace sibling and shared runtime are unchanged.\n',encoding='utf-8')
    parser_before=wb.HERE/'runs/ucl-awards-audit-20261201-a/PlayerAwardsPackageReadback.cs'
    parser_source=out/'AnnualCountsPackageReadback.cs';source=parser_before.read_text(encoding='utf-8-sig')
    old_sha='95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148';assert source.count(old_sha)==1
    parser_source.write_text(source.replace(old_sha,c['CandidateSha256']),encoding='utf-8')
    parser=ec.build_check(parser_source,out/'parser',new/'FmLauncher.dll')
    call([ec.DOTNET,parser,new,out/'PACKAGE_READBACK.json'],out/'package-readback.log')
    catalog_source=wb.HERE/'managed/ReputationRankingPackageChecks.cs'
    catalog=ec.build_check(catalog_source,out/'catalog',new/'FmLauncher.dll')
    call([ec.DOTNET,catalog,new,wb.ROOT/'Dane/db',out/'CATALOG_READBACK.json'],out/'catalog-readback.log')
    manifest=files(new);manifest.pop('RC_MANIFEST.json')
    (new/'RC_MANIFEST.json').write_text(json.dumps(dict(Status='PRIVATE_COMPLETE_ANNUAL_COUNT_CANDIDATE_FM_PENDING',Files=manifest,
        NativeSha256=n['CandidateNativeSha256'],ControllerSha256=c['CandidateSha256'],RulesSha256=d['RulesSha256'],Runtime='../runtime',GameStarted=False),indent=2),encoding='utf-8')
    assert before==files(old) and runtime==files(old.parent/'runtime')
    wb.dump_new(out/'PACKAGE.json',dict(Status='SEPARATE_ANNUAL_COUNTS_GUI_READBACK_AND_CATALOG_PASS_NOT_STARTED',Launcher=str(new/'FmLauncher.exe'),
        NativeSha256=n['CandidateNativeSha256'],ControllerSha256=c['CandidateSha256'],RulesSha256=d['RulesSha256'],
        InputPins={str(x):wb.digest(x) for x in (Path(__file__),native/'BUILD.json',helper/'build.json',pair/'runtime-binding-proof.json',pending,parser_before,parser_source,catalog_source)},
        PackageFiles=files(new),OldPackageAndRuntimeUnchanged=True,GameStarted=False,HooksInstalled=False,
        Limits=['Owned checks and actual GUI parser/catalog pass,not actual fresh FM startup/load/year progression','Fresh-process FM test requires user agreement and protected J']))
    print(json.dumps(dict(Status='SEPARATE_ANNUAL_COUNTS_GUI_READY_FOR_AGREED_FRESH_PROCESS_TRIAL',Launcher=str(new/'FmLauncher.exe'),GameStarted=False)))

if __name__=='__main__':prepare()
