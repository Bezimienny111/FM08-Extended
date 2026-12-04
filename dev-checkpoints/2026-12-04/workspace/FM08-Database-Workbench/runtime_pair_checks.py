"""Rebuild owned protocol checks for an exact private controller/native/policy pair; never runs FM."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import conversion_finalize as final
import era_consumer as ec
import ext_profile as ep
import workbench as wb

BASE_PACKAGE=wb.ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/FM08-Extended-Launcher-X54-TableReadFix'
BASE_PROOF_SHA='f00a7e19640ba004662dd36bf29bdfdcbfb238778d48119d43206f4884ef47a7'
MSVC=Path('V:/SDK/VS/VC/Tools/MSVC/14.41.34120')
SDK=Path('C:/Program Files (x86)/Windows Kits/10')
NATIVE=wb.ROOT/'FmLauncher/native/UefaModern'
TESTS=wb.ROOT/'FmLauncher/tests/UefaStateEnvelope.Checks'
REF=wb.ROOT/'reference/OpenFM2007_20261117/mod/src'
FINANCE=wb.ROOT/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
STAGE_NAMES=('Fm08UefaPrivateInstall Fm08UefaFinancialWorld Fm08UefaFinance Fm08UefaFinanceState Fm08UefaWorld Fm08UefaQualifying Fm08UefaBracket Fm08UefaAnnualBoundary Fm08UefaCoefficientInit Fm08UefaCoefficientProjection Fm08UefaCoefficientOwner Fm08UefaCoefficientRollover Fm08UefaScore Fm08UefaPickerView Fm08UefaPickerLabels Fm08UefaPickerBinding Fm08UefaPickerTransport Fm08UefaPickerNative Fm08UefaAllocationView Fm08UefaAllocationTransport Fm08UefaAllocationNative Fm08UefaPhaseDisplay Fm08UefaPhaseDisplayNative Fm08UefaSummaryImage Fm08UefaSummaryTransport Fm08UefaSummaryCache Fm08UefaSummaryNative Fm08UefaDomesticRulesImage Fm08UefaDomesticRules Fm08UefaDomesticRulesNative Fm08UefaMenu Fm08UefaMenuNative Fm08UefaHistory Fm08UefaHistoryNative Fm08UefaSuperCup Fm08UefaSuperCupBinding Fm08UefaSuperCupNative Fm08UefaClubInfo Fm08UefaClubInfoNative').split()
OWNER_NAMES='Fm08UefaFinance Fm08UefaFinanceState Fm08UefaFinance2 Fm08UefaWorld Fm08UefaWorld4 Fm08UefaQualifying Fm08UefaFinancialWorld Fm08UefaFinancialWorld2 Fm08UefaBracket'.split()


def need(ok,why):
    if not ok:raise ValueError(why)


def run(args,log,env=None):
    with log.open('x',encoding='utf-8') as stream:result=subprocess.run(list(map(str,args)),stdout=stream,stderr=subprocess.STDOUT,env=env)
    text=log.read_text(encoding='utf-8-sig',errors='replace')
    if result.returncode:raise ValueError('Owned check failed; preserved log '+str(log)+'\n'+text[-2500:])
    return text


def check(consumer,profile,output):
    consumer,profile,output=map(lambda p:Path(p).resolve(),(consumer,profile,output))
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New Workbench/runs protocol-check folder required')
    controller_report=final.checked_consumer(consumer);controller=Path(controller_report['controller']);target=ep.check(profile)
    old_proof=BASE_PACKAGE/'runtime-binding-proof.json';need(wb.digest(old_proof)==BASE_PROOF_SHA,'Frozen observed native baseline proof changed')
    baseline=ep.read_json(old_proof);native=BASE_PACKAGE/'native/Fm08UefaDraw.dll';build=Path(baseline['NativeBuild'])
    need(wb.digest(native)==baseline['NativeDllSha256']==wb.digest(build/'Fm08UefaDraw.dll'),'Native baseline DLL mismatch')
    objects={**baseline['FinancialMemoryCorrection']['ChangedNativeObjects'],**baseline['FinancialMemoryCorrection']['UnchangedNativeObjects']}
    for name,h in objects.items():need(wb.digest(build/name)==h,'Native object differs: '+name)
    module_sources=baseline['FinancialMemoryCorrection']['Sources']
    for path,h in module_sources.items():need(wb.digest(Path(path))==h,'Changed native source differs from actual pinned build')
    rates=Path(target['active_artifacts']['ModernMoney:Rates']['source_path']);approval=Path(target['active_artifacts']['ModernMoney:Approval']['source_path'])
    need(wb.digest(rates)==baseline['RatesSha256'] and wb.digest(approval)==baseline['ApprovalSha256'],'Reference policy differs from frozen native baseline')
    compiler=MSVC/'bin/Hostx64/x86/cl.exe';linker=MSVC/'bin/Hostx64/x86/link.exe'
    initial=wb.ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/initial-qualifying-20261119-164020/owned-20261119-164658708/initial-success'
    closed=wb.ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261119-154709445/annual-seeded/full-next-finals-2008.bin'
    owner_fixture=FINANCE/'classic-owner-regression-20261120-200628-893484/evidence'
    money_fixture=FINANCE/'financial-facts-aligned-20261121-102339-274333/evidence/owned-modern-paid.uefa-envelope.bin'
    barrier_fixture=ec.BASE/'authenticated-final.envelope.bin'
    selected=[compiler,linker,old_proof,controller,consumer,profile,native,build/'Fm08UefaDraw.lib',rates,approval,closed,money_fixture,barrier_fixture,
              *(initial/n for n in ('initial-pending.bin','initial-qualified.bin','initial-active.bin')),
              *(owner_fixture/n for n in ('financial-world-initial-active.bin','financial-world-complete.bin')),
              *(build/name for name in objects),*map(Path,module_sources),Path(__file__)]
    # Pin the reviewed C include roots as well as linked production objects. No old build script is run.
    for folder in (NATIVE,TESTS,REF):selected.extend(p for p in folder.rglob('*') if p.is_file() and p.suffix in ('.h','.c','.inc'))
    pins={str(p):wb.digest(p) for p in selected}
    output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'INPUTS_BEFORE.json',pins)
    native_out=output/'native';native_out.mkdir();shutil.copyfile(native,native_out/'Fm08UefaDraw.dll')
    fixture=(TESTS/'NativeFinancialWorldChecks.c').read_text(encoding='utf-8-sig');need(fixture.count('int main(')==1,'Owned financial fixture boundary changed')
    with (native_out/'OwnedFinancialFixture.inc').open('x',encoding='utf-8-sig') as stream:stream.write(fixture[:fixture.index('int main(')])
    env=dict(os.environ);env['INCLUDE']=';'.join(map(str,(MSVC/'include',SDK/'Include/10.0.22621.0/ucrt',SDK/'Include/10.0.22621.0/shared',SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(MSVC/'lib/x86',SDK/'Lib/10.0.22621.0/ucrt/x86',SDK/'Lib/10.0.22621.0/um/x86')));env['VSLANG']='1033'
    def compile_test(name):
        out=native_out/(name+'.obj')
        run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',*('/I'+str(p) for p in (native_out,NATIVE,TESTS,REF)),'/Fo'+str(out),TESTS/(name+'.c')],native_out/(name+'.build.log'),env)
        return out
    def link(name,test,dependencies):
        executable=native_out/(name+'.exe');run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE','/OUT:'+str(executable),test,*dependencies,'kernel32.lib'],native_out/(name+'.link.log'),env);return executable
    stage=link('Stage',compile_test('NativeStagePaymentChecks'),[*(build/(n+'.obj') for n in STAGE_NAMES),build/'Fm08UefaDraw.lib'])
    scope=link('Scope',compile_test('NativeStageFallbackChecks'),[])
    owner=link('Owner4',compile_test('NativeFinancialWorld2Checks'),[build/(n+'.obj') for n in OWNER_NAMES])
    stage_results=native_out/'stage-evidence';stage_results.mkdir();owner_results=native_out/'owner-evidence';owner_results.mkdir()
    stage_log=run([stage,closed,initial/'initial-pending.bin',initial/'initial-qualified.bin',initial/'initial-active.bin',stage_results],native_out/'stage.log')
    scope_log=run([scope,native_out/'Fm08UefaDraw.dll'],native_out/'scope.log')
    owner_log=run([owner,owner_fixture/'financial-world-initial-active.bin',owner_fixture/'financial-world-complete.bin',owner_results],native_out/'owner.log')
    need(re.search(r'PASS 83 actualstagecallback',stage_log) is not None and re.search(r'PASS 1150 stage fallback',scope_log) is not None,'Native routing/scope expected assertions differ')
    owner_proof=json.loads(owner_log);need(owner_proof['Status']=='PASS_OWNED_X86_WORLD4_LIFECYCLE_NOT_GAME_OR_NATIVE_TRANSPORT' and owner_proof['FullYearCredits']==324 and owner_proof['TV']==108 and owner_proof['NoReprice'] is True,'Real linked Finance2 lifecycle check differs')
    managed={}
    for name,source,args in (
        ('policy',wb.HERE/'managed/RuntimePolicySourceChecks.cs',[money_fixture,rates,approval,output/'policy.json']),
        ('money',TESTS/'ModernMoneyMonitorChecks.cs',[money_fixture,output/'money-evidence']),
        ('barriers',TESTS/'ModernSaveLoadBarrierChecks.cs',[barrier_fixture,output/'barriers-evidence'])):
        checker=ec.build_check(source,output/(name+'-checker'),controller)
        run([ec.DOTNET,checker,*args],output/(name+'.log'))
        evidence=output/'policy.json' if name=='policy' else output/(name+'-evidence')/'RESULT.json';managed[name]=ep.read_json(evidence)
    need(managed['policy']['ControllerSha256']==wb.digest(controller) and managed['policy']['RatesSha256']==wb.digest(rates) and managed['policy']['ApprovalSha256']==wb.digest(approval),'Managed checker loaded another controller/policy')
    need(managed['money']['Status']=='PASS_OWNED_MANAGED_MONEY_MONITOR_APPROVED_POLICY_MOCK_NATIVE_NOT_FM' and managed['money']['Scenarios']==5,'Money monitor checks incomplete')
    need(managed['barriers']['Checks']==14,'Managed save/load barriers incomplete')
    need(all(wb.digest(Path(p))==h for p,h in pins.items()),'Owned protocol input changed during checks')
    proof=dict(Schema=1,Status='PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM',NativeDispatch='PASS',ManagedMoneySaveLoad='PASS',NativeDllSha256=wb.digest(native),ControllerSha256=wb.digest(controller),RatesSha256=wb.digest(rates),ApprovalSha256=wb.digest(approval),
        PreviousProofPreserved=str(old_proof),PreviousProofSha256=BASE_PROOF_SHA,ControllerBuild=str(controller.parent),NativeBuild=str(build),
        NativeDispatchEvidence=str(native_out/'stage.log'),NativeScopeEvidence=str(native_out/'scope.log'),NativeFinance2Evidence=owner_proof,ManagedMoneySaveLoadEvidence=str(output/'barriers-evidence/RESULT.json'),ManagedApprovedPolicyEvidence=str(output/'money-evidence/RESULT.json'),ExactPolicyEvidence=str(output/'policy.json'),
        SourceEraConsumerEvidence=str(consumer),EvidenceLimit='Owned x86/native Finance2 and routing plus separately exercised managed mock-native FX/credits and save barriers. NOT an FM callback/interprocess integration proof. No claim of foreign-era facts,SI or package admission.',GameTests='PENDING_NEW_SOURCE_ERA_PACKAGE',GameStarted=False,ProcessMemoryAccess=False)
    wb.dump_new(output/'runtime-binding-proof.json',proof)
    receipt=dict(schema=1,status='PASS_EXACT_OWNED_CONTROLLER_NATIVE_POLICY_CHECKS_NO_FM_OR_DEPLOYMENT',proof_sha256=wb.digest(output/'runtime-binding-proof.json'),inputs=pins,
        outputs={str(p.relative_to(output)):wb.digest(p) for p in output.rglob('*') if p.is_file()},native_stage_checks=83,native_scope_checks=1150,native_finance_checks=owner_proof['Checks'],managed=managed,
        game_started=False,process_memory_access=False,deployed=False,conversion_ready=False)
    wb.dump_new(output/'RESULT.json',receipt);return receipt


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('consumer','profile','output'):p.add_argument('--'+name,required=True)
    a=p.parse_args();r=check(a.consumer,a.profile,a.output);print(json.dumps(dict(status=r['status'],native_stage=r['native_stage_checks'],native_scope=r['native_scope_checks'],native_finance=r['native_finance_checks'],deployed=False)))
