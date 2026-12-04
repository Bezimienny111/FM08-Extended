"""New private package for a subsequent fresh-process observation trial.

No process start, active-package edit, INI migration, database write or deletion.
Uses the existing strict deployment/catalogue and unchanged managed controller.
"""
from datetime import datetime,timezone
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

ROOT=Path(__file__).resolve().parents[3]
SOURCE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/AutosaveFix_X50_20261126_145904_429385'


def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()


def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))


def save(p,v):
    with p.open('x',encoding='utf-8') as f:json.dump(v,f,indent=2)


def main():
    parser=argparse.ArgumentParser();parser.add_argument('--build',required=True,type=Path)
    parser.add_argument('--source',type=Path,default=SOURCE)
    args=parser.parse_args();build=args.build.resolve();source=args.source.resolve();proof=read(build/'RESULT.json')
    assert proof['Status']=='PRIVATE_OBSERVER_DLL_BUILT_PREFLIGHT_PASS_NOT_DEPLOYED_NO_FM_RUNTIME'
    assert sha(build/'Fm08UefaDraw.dll')==proof['DllSha256']
    # Existing imported-function regression executables run against the NEW DLL.
    # No installer/game entry is called by these owned fixtures.
    parent=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261125-132710231'
    regressions={}
    regression=build/('regression-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
    regression.mkdir();shutil.copy2(build/'Fm08UefaDraw.dll',regression/'Fm08UefaDraw.dll')
    for name in ['NativeDrawChecks','NativeBracketChecks','NativeStageChecks']:
        dst=regression/(name+'.exe');shutil.copy2(parent/(name+'.exe'),dst)
        argv=[str(dst)]
        if name=='NativeDrawChecks':argv.append(str(parent/'draw-input.bin'))
        r=subprocess.run(argv,cwd=regression,capture_output=True)
        (regression/(name+'.log')).write_bytes(r.stdout+r.stderr)
        assert r.returncode==0,(name,r.stdout[-500:],r.stderr[-500:])
        regressions[name]=r.stdout.decode(errors='replace').strip()
    top=read(source/'UefaLauncherPackage.json')
    for key in ['Catalog','ModernDeployment']:
        assert sha(source/top[key]['Path'])==top[key]['Sha256']
    apply_newgen=proof.get('AttributeMutation',False)
    prefix='DomesticPermitTrial_DEV_' if proof.get('DomesticPermitTrial') else ('FeatureObservers_DEV_' if proof.get('AiObservation') else 'NewgenObserver_DEV_')
    if apply_newgen: prefix='NewgenShapingTrial_DEV_'
    out=source.parent/(prefix+datetime.now(timezone.utc).strftime('%Y%m%d_%H%M%S_%f'))
    out.mkdir()
    for name in ['FmLauncher.exe','FmLauncher.dll','FmLauncher.deps.json','FmLauncher.runtimeconfig.json','FmLauncher.languages.json','FmLauncher.ini','FmLauncher.config.json','database-catalog.json']:
        shutil.copy2(source/name,out/name);assert sha(source/name)==sha(out/name)
    (out/'native').mkdir();shutil.copy2(build/'Fm08UefaDraw.dll',out/'native/Fm08UefaDraw.dll')
    runtime=read(source/'runtime-binding-proof.json')
    runtime['NativeDllSha256']=proof['DllSha256']
    runtime['NativeBuild']=str(build)
    runtime['PriorNativeRuntimeProof']=dict(Path=str(source/'runtime-binding-proof.json'),Sha256=sha(source/'runtime-binding-proof.json'))
    runtime['NewgenObservation']=dict(Status=proof['Status'],BuildProof=str(build/'RESULT.json'),
        DllSha256=proof['DllSha256'],OwnedPreflight=proof['Checks'],RegressionAgainstNewDll=regressions,
        ParentObjectsPreserved=proof['ReusedObjects'],AttributeMutation=apply_newgen,
        NativeFactoryRuntimeObserved=False,FactoryCallerABIProved=False,
        OnceOnlyTrialCode=apply_newgen,OnceOnlyRuntimeVerified=False,RequiresFreshOwnedStartup=True)
    if proof.get('AiObservation'):
        runtime['AiObservation']=dict(Status='PRIVATE_COMPONENTS_AND_LOAD_PROTOCOL_OWNED_CHECKED_NOT_FM',
            ComponentProof=str(ROOT/'FmLauncher/data/research/AI_DECISION_PREPARATION_20261126/PRIVATE_INSTALL_READINESS.json'),
            LoadProtocolProof=str(ROOT/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120/native-modern-load-20261126-1802295225666/RESULT.json'),
            ReaderProof=str(ROOT/'FmLauncher/data/research/NEWGEN_POSITIONAL_SHAPING_20261125/private-observer-20261126T165937516250Z/AI_READER_CHECKS.json'),InitialNewCareer='Observation remains disabled until an authenticated enhanced save is loaded',
            DecisionOverride=False,OfferCommitEvidence=False)
    if proof.get('DomesticPermitTrial'):
        runtime['DomesticPermitTrial']=dict(Status='PRIVATE_SCOPED_ACTUAL_DECISION_TRIAL_NOT_FM_ACCEPTED',
            OwnedProof=str(ROOT/'FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/private-checks-20261126_181016_6936/RESULT.json'),
            Scope='Permanent purchase between clubs resolved to actual English transfer rules; exact902340 call only',
            NativeGrant='Original finalizer only, after completed transfer',
            ScoutAndAiPreflight='NOT_YET_OVERRIDDEN',GrantPersistenceVerified=False,PublicFeatureComplete=False,
            AiObservation=bool(proof.get('AiObservation')))
    runtime['NativeSourcePins'].update(proof['Sources'])
    save(out/'runtime-binding-proof.json',runtime)
    deployment=read(source/'uefa-deployment.json')
    deployment['Module']['Sha256']=proof['DllSha256']
    deployment['ModernMoney']['RuntimeProof']['Sha256']=sha(out/'runtime-binding-proof.json')
    deployment['TrialScope']='PRIVATE newgen factory and optional AI decision observation only; attributes/CA/PA and AI decisions unchanged. Fresh process after current holiday. Load a separate enhanced test career; AI is enabled only after authenticated restore.'
    if proof.get('DomesticPermitTrial'):
        ai_scope='AI observation enabled for this trial.' if proof.get('AiObservation') else 'AI observation and decision hooks are disabled.'
        deployment['TrialScope']='PRIVATE permit trial: scoped English domestic purchase decision at 902340 after an authenticated enhanced load. Native completion grants the permit. Scout/preflight and persistence tests remain pending. Use a separate test save. '+ai_scope
    if apply_newgen:
        deployment['TrialScope']='PRIVATE seasonal intake trial. Apply balanced visible attribute bonuses only after matched fresh club registration; CA/PA unchanged. Use a separate test save. No AI or permit changes.'
    save(out/'uefa-deployment.json',deployment)
    top['ModernDeployment']['Sha256']=sha(out/'uefa-deployment.json');save(out/'UefaLauncherPackage.json',top)
    inputs=[(key,deployment[key]) for key in ['Game','Module','Seed','SeedJson','Helper','Resources']]
    inputs.extend(('Cups.'+key,pin) for key,pin in deployment['Cups'].items())
    for section in ['Annual','ModernMoney']:
        inputs.extend((section+'.'+key,pin) for key,pin in deployment[section].items() if isinstance(pin,dict) and set(pin)=={'Path','Sha256'})
    assert len(inputs)==16
    for role,pin in inputs:
        assert sha((out/pin['Path']).resolve(strict=True))==pin['Sha256'],role
    # Detect source config changing while staging. The new package owns its
    # exact original INI/comment/unknown-key bytes; no schema/key is introduced.
    assert sha(source/'FmLauncher.ini')==sha(out/'FmLauncher.ini')
    status='PRIVATE_FEATURE_TRIAL_PREPARED_NOT_RUN' if proof.get('DomesticPermitTrial') else 'PRIVATE_OBSERVER_PACKAGE_PREPARED_NOT_RUN_NO_ATTRIBUTE_MUTATION'
    if apply_newgen: status='PRIVATE_NEWGEN_SHAPING_TRIAL_PREPARED_NOT_RUN'
    result=dict(Status=status,
        Package=str(out),Build=str(build),NativeDllSha256=proof['DllSha256'],
        ControllerSha256=sha(out/'FmLauncher.dll'),TypedInputsVerified=16,
        Regressions=regressions,INIIdentical=True,DatabaseWrites=0,ActiveProcessWrites=0,
        AiObservation=bool(proof.get('AiObservation')),AiDecisionMutation=False,
        DomesticPermitActualDecisionTrial=bool(proof.get('DomesticPermitTrial')),SponsorChanges=False,AttributeChanges=apply_newgen,
        NoFilesDeleted=True,Remaining=('Fresh FM seasonal correction run and save/load validation' if apply_newgen else
            'Fresh FM actual purchase and native grant/eligibility/save-load validation' if proof.get('DomesticPermitTrial') else
            'Fresh FM runtime factory/caller and seasonal-intake observation; no accepted mutation yet'))
    save(out/'READY_PRIVATE_OBSERVER.json',result)
    try:
        save(build/'PACKAGE.json',result)
    except FileExistsError:
        save(regression/'PACKAGE.json',result)
    print(json.dumps({'Package':str(out),'Status':result['Status'],'Regressions':regressions}))


if __name__=='__main__':main()
