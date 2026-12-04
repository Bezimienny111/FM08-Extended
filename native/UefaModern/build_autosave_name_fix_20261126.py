"""Build only the managed save-name fix; test actual trace and preserve a recovery.

No game starts, hot patches, deletions or protected database/save rewrites.
"""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
SOURCE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/Reputation_X50_20261126_133751_725419'
EVIDENCE=BASE/'autosave-name-20261126T145156688988Z'
OUT=BASE/('autosave-fix-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
OUT.mkdir()
def load(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def save(p,data):
    with p.open('x',encoding='utf-8') as f:json.dump(data,f,indent=2)
def run(name,args):
    with (OUT/(name+'.log')).open('xb') as f:
        r=subprocess.run([str(x) for x in args],stdout=f,stderr=subprocess.STDOUT)
    if r.returncode:raise RuntimeError((OUT/(name+'.log')).read_text(encoding='utf-8-sig',errors='replace'))
proof=load(SOURCE/'runtime-binding-proof.json')
changed=[p['Path'] for p in proof['ControllerSources'] if sha(Path(p['Path']))!=p['Sha256']]
assert {Path(x).name for x in changed}=={'UefaNativeSaveTracker.cs','UefaPrivateSaveMonitor.cs'},changed
csc=next(Path('C:/Program Files/dotnet/sdk').glob('*/Roslyn/bincore/csc.dll'))
template=Path(proof['ControllerBuild'])/'main.rsp'
lines=template.read_text(encoding='utf-8-sig').splitlines()
lines=[('/out:"'+str(OUT/'FmLauncher.dll')+'"') if x.lower().startswith('/out:') else x for x in lines]
(OUT/'main.rsp').write_text('\n'.join(lines),encoding='utf-8')
run('main-build',['dotnet',csc,'@'+str(OUT/'main.rsp')])
print('Managed fix compiled',flush=True)
test_template=BASE/'classic-exclusion-20261125_110247_862087/DatabaseCatalogChecks20261124/test.rsp'
refs=[x for x in test_template.read_text(encoding='utf-8-sig').splitlines() if x.lower().startswith('/r:') and not x.lower().endswith('fmlauncher.dll"')]
def test(name,args):
    d=OUT/name;d.mkdir()
    shutil.copy2(OUT/'FmLauncher.dll',d/'FmLauncher.dll')
    shutil.copy2(SOURCE/'FmLauncher.runtimeconfig.json',d/'FmLauncher.Tests.runtimeconfig.json')
    rsp=['/nologo','/target:exe','/nostdlib+','/nullable:enable','/warnaserror+','/langversion:12.0',
         '/main:'+name,'/out:"'+str(d/'FmLauncher.Tests.dll')+'"',*refs,'/r:"'+str(d/'FmLauncher.dll')+'"',
         '"'+str(BASE/'classic-selector-glue-compile-20261124_202758/TestUsings.cs')+'"',
         '"'+str(ROOT/'FmLauncher/tests/UefaStateEnvelope.Checks'/(name+'.cs'))+'"']
    (d/'test.rsp').write_text('\n'.join(rsp),encoding='utf-8')
    run(name+'-build',['dotnet',csc,'@'+str(d/'test.rsp')])
    run(name,['dotnet',d/'FmLauncher.Tests.dll',*args])
    print(name+' PASS',flush=True)
    return d
recovered=ROOT/'Dane/games/UEFA_X50_RECOVERED_B.fm'
checks=test('AutoSaveNameChecks20261126',[EVIDENCE,OUT/'name-checks',recovered])
barrier=test('ModernSaveLoadBarrierChecks',[recovered,OUT/'barrier-checks','be3569c66bea24488514224cc0f92f483a0670983d1c8fb5c5f7454a485813d7'])
save(OUT/'RESULT.json',dict(Status='PASS_MANAGED_ASCII_AUTOSAVE_FIX_ACTUAL_TRACE_RECOVERY_AND_SAVE_LOAD_BARRIERS_NOT_FM',
    ChangedSources=changed,ControllerSHA256=sha(OUT/'FmLauncher.dll'),
    NativeDLLUnchangedSHA256=sha(SOURCE/'native/Fm08UefaDraw.dll'),
    NameChecks=str(OUT/'name-checks/RESULT.json'),Barriers=str(OUT/'barrier-checks/RESULT.json'),
    PreservedEvidence=str(EVIDENCE),RecoveredSave=str(recovered),Runtime='PENDING fresh-process user load',
    DatabaseChanges=0,ExistingSaveChanges=0,GameProcessesStarted=0,NoFilesDeleted=True))
print(str(OUT),flush=True)
