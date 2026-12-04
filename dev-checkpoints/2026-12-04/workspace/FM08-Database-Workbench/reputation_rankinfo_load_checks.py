"""Compile the actual controller changes and execute the real Load4/count bridge."""
import argparse
import json
import os
import shutil
from pathlib import Path
import era_consumer as ec
import runtime_pair_checks as build
import workbench as wb


def prepare(output,reuse_controller=None):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    src=wb.ROOT/'FmLauncher/src/FmLauncher';native=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    before=wb.HERE/'runs/reputation-rankinfo-load-before-20261203-a'
    flags,sources,_,_,baseline_pins=ec.recipe()
    changes=('UefaPrivateController.cs','UefaPrivateLoadMonitor.cs','UefaPrivateProgram.cs','UefaPrivateAnnualMonitor.cs')
    for path in sources:
        if path.name in changes:
            prior=before/path.name
            if path.name=='UefaPrivateAnnualMonitor.cs':prior=wb.HERE/'runs/reputation-rankinfo-managed-plan-before-20261203-a'/path.name
            assert wb.digest(prior)==wb.digest(path)
    extras=('UefaNativeRankInfoBookImage.cs','UefaPrivateRankInfoLoad.cs')
    checkpoint=wb.HERE/'runs/reputation-diagnostic-save-j-20261202-readback-a'
    saved=load(checkpoint/'PRESERVED.json');save=Path(saved['PreservedSave']);companion=Path(saved['PreservedCompanion'])
    assert wb.digest(save)==saved['SaveSha256'] and wb.digest(companion)==saved['CompanionSha256']
    world4=checkpoint/'decoded/section-6.bin'
    assert world4.stat().st_size==8227540 and world4.read_bytes()[:8]==bytes.fromhex('04000000d48a7d00')
    package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace'
    deployment=package/'uefa-deployment.json';metadata=load(deployment)
    files=[Path(__file__),deployment,save,companion,world4,*[src/n for n in (*changes,*extras)],
           wb.HERE/'runtime/Reputation/RankInfoLoadChecks.cs',wb.HERE/'runtime/Reputation/RankInfoPlanStageChecks.cs',
           *[native/n for n in ('ReputationRankInfoRuntime.c','ReputationRankInfoRuntime.h','ReputationRankInfoBook.c','ReputationRankInfoBook.h',
               'ReputationRankInfoOwner.c','ReputationRankInfoOwner.h','ReputationRankInfoCounts.c','ReputationRankInfoCounts.h','ReputationRankInfoQuery.h','RankInfoLoadChecks.c')],
           *[build.NATIVE/(n+'.c') for n in ('Fm08UefaPrivateLoad4','Fm08UefaWorld','Fm08UefaWorld4','Fm08UefaFinance','Fm08UefaFinanceState','Fm08UefaFinance2','Fm08UefaQualifying','Fm08UefaBracket')],
           build.TESTS/'NativeModernLoadChecks.c',build.TESTS/'ModernSaveLoadBarrierChecks.cs']
    pins={str(p):wb.digest(p) for p in files};out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,BaselineInputs=baseline_pins))
    folder=out/'controller';copies=folder/'sources';controller=folder/'FmLauncher.dll'
    chosen=[src/p.name if p.name in changes else p for p in sources]+[src/n for n in extras]
    assert len(chosen)==131
    if reuse_controller:
        previous=Path(reuse_controller).resolve();receipt=load(previous/'build.json')
        assert wb.digest(previous/'FmLauncher.dll')==receipt['CandidateSha256']
        assert all(wb.digest(previous/name)==digest for name,digest in receipt['Outputs'].items())
        assert receipt['BaselineInputs']==baseline_pins
        assert all(wb.digest(previous/'sources'/p.name)==wb.digest(p) for p in chosen)
        shutil.copytree(previous,folder,ignore=shutil.ignore_patterns('build.json'))
    else:
        copies.mkdir(parents=True)
        for path in chosen:shutil.copyfile(path,copies/path.name)
        response=folder/'Controller.rsp'
        response.write_text('\n'.join(flags+['"'+str(copies/p.name)+'"' for p in chosen]+['/out:"'+str(controller)+'"'])+'\n',encoding='utf-8')
        build.run([ec.DOTNET,ec.COMPILER,'@'+str(response)],folder/'build.log')
    new_metadata=dict(metadata);new_metadata['Helper']=dict(metadata['Helper'],Sha256=wb.digest(controller))
    new_deployment=out/'test-deployment.json';wb.dump_new(new_deployment,new_metadata)
    checker=ec.build_check(wb.HERE/'runtime/Reputation/RankInfoLoadChecks.cs',out/'managed-reader',controller)
    image=out/'book.bin'
    managed=json.loads(build.run([ec.DOTNET,checker,save,new_deployment,image],out/'managed.log'))
    assert managed['Status'].startswith('PASS') and image.read_bytes()[32:]==(wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin').read_bytes()
    plan_checker=ec.build_check(wb.HERE/'runtime/Reputation/RankInfoPlanStageChecks.cs',out/'plan-reader',controller)
    managed_plan=json.loads(build.run([ec.DOTNET,plan_checker,save,new_deployment],out/'managed-plan.log'))
    assert managed_plan['Status']=='PASS_MANAGED_INITIAL_ANNUAL_STAGE_ACK_LAST_PENDING_AND_REFUSALS'
    legacy_checker=ec.build_check(build.TESTS/'ModernSaveLoadBarrierChecks.cs',out/'legacy-reader',controller)
    legacy=build.run([ec.DOTNET,legacy_checker,save,out/'legacy-barrier',metadata['RulesSha256']],out/'legacy.log')
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    native_dir=out/'native';native_dir.mkdir();objects=[]
    native_sources=[native/(n+'.c') for n in ('ReputationRankInfoRuntime','ReputationRankInfoBook','ReputationRankInfoOwner','ReputationRankInfoCounts','RankInfoLoadChecks')]
    native_sources += [build.NATIVE/(n+'.c') for n in ('Fm08UefaPrivateLoad4','Fm08UefaWorld','Fm08UefaWorld4','Fm08UefaFinance','Fm08UefaFinanceState','Fm08UefaFinance2','Fm08UefaQualifying','Fm08UefaBracket')]
    for source in native_sources:
        obj=native_dir/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/DFM08_PRIVATE_RANKINFO',
            '/I'+str(native),'/I'+str(build.NATIVE),'/I'+str(build.REF),'/Fo'+str(obj),source],native_dir/(source.stem+'.build.log'),env)
    exe=native_dir/'RankInfoLoadChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],native_dir/'link.log',env)
    cases=[]
    for case in range(7):
        result=json.loads(build.run([exe,world4,image,case,managed['PackedDate']],native_dir/('case-'+str(case)+'.log')))
        assert result['Status'].startswith('PASS') and result['Case']==case
        assert result['PackedDate']==managed['PackedDate'] and result['Token']==managed['Token']
        cases.append(result)
    assert all(wb.digest(Path(p))==digest for p,digest in pins.items())
    assert all(wb.digest(Path(p))==digest for p,digest in baseline_pins.items())
    outputs={str(p.relative_to(folder)):wb.digest(p) for p in folder.rglob('*') if p.is_file()}
    wb.dump_new(folder/'build.json',dict(Status='COMPLETE_131_SOURCE_CONTROLLER_COMPILED_NOT_PACKAGED',BaselineSha256=ec.BASE_SHA,
        CandidateSha256=wb.digest(controller),ChangedSources=changes,AddedSources=extras,Inputs=pins,BaselineInputs=baseline_pins,Outputs=outputs,
        ReusedController=str(reuse_controller) if reuse_controller else None))
    report=dict(Status='PASS_REAL_MANAGED_LOAD_STAGING_AND_NATIVE_LOAD4_COUNT_BOUNDARIES',Managed=managed,ManagedPlan=managed_plan,
                LegacyBarrier=legacy.strip(),NativeCases=cases,ControllerSha256=wb.digest(controller),InputPins=pins,
                Installed=False,GameStarted=False,PackageChanges=0,
                Limits=['Actual changed controller and Load4 execute with owned memory and mock archive/runtime/finance owner; not FM startup/load evidence',
                        'Fresh installer must configure the native count owner; getter entry/new-career/annual/archive replacement hooks still pending'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins','Limits')}))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);p.add_argument('--reuse-controller')
    a=p.parse_args();prepare(a.output,a.reuse_controller)
