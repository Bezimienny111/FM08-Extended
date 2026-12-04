"""Stage the checked managed-only autosave fix in a new sibling package."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
BUILD=BASE/'autosave-fix-20261126T145745933422Z'
SOURCE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/Reputation_X50_20261126_133751_725419'
OUT=SOURCE.parent/('AutosaveFix_X50_'+datetime.now(timezone.utc).strftime('%Y%m%d_%H%M%S_%f'))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def save(p,v):
    with p.open('x',encoding='utf-8') as f:json.dump(v,f,indent=2)
verified=read(BUILD/'RESULT.json')
assert verified['Status']=='PASS_MANAGED_ASCII_AUTOSAVE_FIX_ACTUAL_TRACE_RECOVERY_AND_SAVE_LOAD_BARRIERS_NOT_FM'
checks=read(BUILD/'name-checks/RESULT.json');barriers=read(BUILD/'barrier-checks/RESULT.json')
assert checks['Count']==26 and barriers['Checks']==14
assert sha(BUILD/'FmLauncher.dll')==verified['ControllerSHA256']
top=read(SOURCE/'UefaLauncherPackage.json')
for key in ['Catalog','ModernDeployment']:
    assert sha(SOURCE/top[key]['Path'])==top[key]['Sha256']
OUT.mkdir()
for name in ['FmLauncher.exe','FmLauncher.deps.json','FmLauncher.runtimeconfig.json','FmLauncher.languages.json','FmLauncher.ini','FmLauncher.config.json','database-catalog.json']:
    shutil.copy2(SOURCE/name,OUT/name)
    assert sha(SOURCE/name)==sha(OUT/name)
shutil.copy2(BUILD/'FmLauncher.dll',OUT/'FmLauncher.dll')
(OUT/'native').mkdir()
shutil.copy2(SOURCE/'native/Fm08UefaDraw.dll',OUT/'native/Fm08UefaDraw.dll')
proof=read(SOURCE/'runtime-binding-proof.json')
original_proof_hash=sha(SOURCE/'runtime-binding-proof.json')
proof['ControllerSha256']=sha(OUT/'FmLauncher.dll')
proof['ControllerBuild']=str(BUILD)
proof['ControllerSources']=[dict(p,Sha256=sha(Path(p['Path']))) for p in proof['ControllerSources']]
proof['AutosaveNameCorrection']=dict(Status='PASS_OWNED_ACTUAL_TRACE_REPLAY_NOT_NEW_FM',
    LiteralAddress='0x0125B300',LiteralASCII='auto save',NativeDLLUnchanged=True,
    NativeDispatch='Inherited unchanged native binary and adapter sources; no new native runtime claim',
    OriginalRuntimeProofSHA256=original_proof_hash,ActualTraceChecks=str(BUILD/'name-checks/RESULT.json'),
    ManagedSaveLoadBarriers=str(BUILD/'barrier-checks/RESULT.json'))
save(OUT/'runtime-binding-proof.json',proof)
deployment=read(SOURCE/'uefa-deployment.json')
deployment['Helper']['Sha256']=sha(OUT/'FmLauncher.dll')
deployment['ModernMoney']['RuntimeProof']['Sha256']=sha(OUT/'runtime-binding-proof.json')
deployment['TrialScope']='Load existing UEFA_X50_RECOVERED_B.fm and pause; no new career, SI or holiday until authenticated readback'
save(OUT/'uefa-deployment.json',deployment)
top['ModernDeployment']['Sha256']=sha(OUT/'uefa-deployment.json')
save(OUT/'UefaLauncherPackage.json',top)
inputs=[]
for key in ['Game','Module','Seed','SeedJson','Helper','Resources']:
    inputs.append((key,deployment[key]))
inputs.extend(('Cups.'+key,pin) for key,pin in deployment['Cups'].items())
for section in ['Annual','ModernMoney']:
    inputs.extend((section+'.'+key,pin) for key,pin in deployment[section].items() if isinstance(pin,dict) and set(pin)=={'Path','Sha256'})
assert len(inputs)==16
for role,pin in inputs:
    target=(OUT/pin['Path']).resolve(strict=True)
    assert sha(target)==pin['Sha256'],role
checker=BASE/'classic-exclusion-20261125_110247_862087/DatabaseCatalogChecks20261124/FmLauncher.Tests.dll'
with (OUT/'catalog-readback.log').open('xb') as f:
    ret=subprocess.run(['dotnet',str(checker),str(OUT/'database-catalog.json'),top['Catalog']['Sha256'],str(ROOT/'Dane/db'),top['RulesSha256']],stdout=f,stderr=subprocess.STDOUT)
assert ret.returncode==0
save(OUT/'READY_AUTOSAVE_FIX.json',dict(Status='READY_MANAGED_ASCII_AUTOSAVE_FIX_AND_RECOVERED_COPY_NOT_YET_FM',
    Source=str(SOURCE),Build=str(BUILD),LauncherAssemblySHA256=sha(OUT/'FmLauncher.dll'),
    NativeModuleSHA256=sha(OUT/'native/Fm08UefaDraw.dll'),TypedInputsVerified=16,
    ActualTraceChecks=26,ManagedSaveLoadBarrierChecks=14,RecoveredSave=checks['RecoveredSave'],
    RecoveredSHA256=checks['Companion']['SaveSha256'],FinancialReceipts=504,
    RecoveryDate=(datetime(2008,1,1)+__import__('datetime').timedelta(days=checks['SaveDate']&65535)).strftime('%Y-%m-%d'),
    INIAndConfigByteIdentical=True,INICompatibilityUnchanged=True,DatabaseWrites=0,SourceSaveWrites=0,
    GameProcessesStarted=0,NoFilesDeleted=True,Next='User closes old FM and launcher without saving; open this GUI and load recovered B only'))
save(BUILD/'PACKAGE.json',dict(Path=str(OUT),Status='READY_USER_CLOSE_REQUIRED',RecoveredSave=checks['RecoveredSave']))
print(str(OUT),flush=True)
