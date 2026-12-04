"""Build/test the new OFF exclusion policy in retained NEW directories only."""
from pathlib import Path
from datetime import datetime
import hashlib,json,subprocess,os,re,shutil

ROOT=Path(r'J:\FM08dev')
BASE=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
OUTPUT=BASE/('classic-exclusion-'+datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
OUTPUT.mkdir()
CSC=next(Path(r'C:\Program Files\dotnet\sdk').glob('*/Roslyn/bincore/csc.dll'))
TEMPLATE=BASE/'whole-module-esi-20261124_213028_841823/WholeModulePackageUiChecks20261124/test.rsp'
SOURCE=ROOT/'FmLauncher/src/FmLauncher'

def run(name,command,env=None):
    result=subprocess.run([str(x) for x in command],capture_output=True,env=env)
    (OUTPUT/(name+'.stdout.log')).write_bytes(result.stdout)
    (OUTPUT/(name+'.stderr.log')).write_bytes(result.stderr)
    if result.returncode:
        print(result.stdout.decode('utf-8',errors='replace'))
        print(result.stderr.decode('utf-8',errors='replace'))
        raise RuntimeError(f'{name} failed exit{result.returncode}; retained {OUTPUT}')
    return result.stdout.decode('utf-8',errors='replace')

def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()

lines=(BASE/'exit-disposal-fix-20261124_213649_135447/main.rsp').read_text(encoding='utf-8-sig').splitlines()
lines=[('/out:"'+str(OUTPUT/'FmLauncher.dll')+'"') if x.lower().startswith('/out:') else x for x in lines]
(OUTPUT/'main.rsp').write_text('\n'.join(lines),encoding='utf-8')
run('main-build',['dotnet',CSC,'@'+str(OUTPUT/'main.rsp')])
original_runtime=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/FmLauncher.runtimeconfig.json'
compiled={}

def test_program(name):
    directory=OUTPUT/name;directory.mkdir()
    shutil.copyfile(OUTPUT/'FmLauncher.dll',directory/'FmLauncher.dll')
    shutil.copyfile(original_runtime,directory/'FmLauncher.Tests.runtimeconfig.json')
    refs=[x for x in TEMPLATE.read_text(encoding='utf-8-sig').splitlines()
          if x.lower().startswith('/r:') and not x.lower().endswith('fmlauncher.dll"')]
    sources=[BASE/'classic-selector-glue-compile-20261124_202758/TestUsings.cs',ROOT/'FmLauncher/tests/UefaStateEnvelope.Checks'/(name+'.cs')]
    response=['/nologo','/target:exe','/nostdlib+','/nullable:enable','/warnaserror+','/langversion:12.0',
              '/main:'+name,'/out:"'+str(directory/'FmLauncher.Tests.dll')+'"',*refs,
              '/r:"'+str(directory/'FmLauncher.dll')+'"',*['"'+str(x)+'"' for x in sources]]
    rsp=directory/'test.rsp';rsp.write_text('\n'.join(response),encoding='utf-8')
    run(name+'-build',['dotnet',CSC,'@'+str(rsp)])
    compiled[name]=directory
    return directory/'FmLauncher.Tests.dll'

catalog=test_program('DatabaseCatalogChecks20261124')
print(run('catalog-checks',['dotnet',catalog,OUTPUT/'catalog-cases']).strip(),flush=True)
ui=test_program('WholeModulePackageUiChecks20261124')
print(run('ui-checks',['dotnet',ui,OUTPUT/'ui-cases',SOURCE/'FmLauncher.languages.json']).strip(),flush=True)
generator=test_program('DatabaseFilterCases20261124')
print(run('x86-generator',['dotnet',generator,OUTPUT/'x86-cases']).strip(),flush=True)
msvc=Path(r'V:\SDK\VS\VC\Tools\MSVC\14.41.34120')
sdk=Path(r'C:\Program Files (x86)\Windows Kits\10')
env=os.environ.copy();env['INCLUDE']=';'.join(str(x) for x in (msvc/'include',sdk/'Include/10.0.22621.0/ucrt',sdk/'Include/10.0.22621.0/shared',sdk/'Include/10.0.22621.0/um'))
env['LIB']=';'.join(str(x) for x in (msvc/'lib/x86',sdk/'Lib/10.0.22621.0/ucrt/x86',sdk/'Lib/10.0.22621.0/um/x86'))
fixture=OUTPUT/'DatabaseFilterFixture.exe'
run('x86-fixture-build',[msvc/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
    '/Fo'+str(OUTPUT/'fixture.obj'),'/Fe'+str(fixture),ROOT/'FmLauncher/tests/UefaStateEnvelope.Checks/DatabaseFilterFixture20261124.c'],env)
results=[]
for binary in sorted((OUTPUT/'x86-cases').glob('*.bin')):
    # Retry only address-allocation collision in a separate OWNED fixture host.
    # Each attempt is retained; semantic mismatches are never retried unchanged.
    for attempt in range(1,9):
        process=subprocess.run([str(fixture),str(binary)],capture_output=True)
        (OUTPUT/(binary.stem+f'.attempt{attempt}.log')).write_bytes(process.stdout+process.stderr)
        if process.returncode==3 and b'Owned allocation unavailable' in process.stderr:continue
        if process.returncode:raise RuntimeError(f'Native semantic fixture failure {binary}: '+process.stderr.decode(errors='replace'))
        results.append({'Case':binary.stem,'Attempts':attempt,'Result':process.stdout.decode().strip()});break
    else:raise RuntimeError('Owned allocation unavailable after bounded attempts')
assert len(results)==19
print('PASS19 real owned x86 filter cases',flush=True)
barrier=test_program('ModernSaveLoadBarrierChecks')
print(run('managed-save-load',['dotnet',barrier,ROOT/'Dane/games/UEFA_LAUNCHER_F.fm',OUTPUT/'barrier-cases',
    'be3569c66bea24488514224cc0f92f483a0670983d1c8fb5c5f7454a485813d7']).strip(),flush=True)
receipt={'Status':'PASS_CLASSIC_EXCLUSION_BUILD_CATALOG_UI_19X86_AND_MANAGED_SAVE_LOAD_NOT_FM',
    'Build':str(OUTPUT),'AssemblySha256':sha(OUTPUT/'FmLauncher.dll'),'NativeCases':results,
    'CatalogLog':str(OUTPUT/'catalog-checks.stdout.log'),'UiResult':str(OUTPUT/'ui-cases/RESULT.json'),
    'BarrierResult':str(OUTPUT/'barrier-cases/RESULT.json'),
    'Sources':{str(Path(x.strip('"'))):sha(Path(x.strip('"'))) for x in lines if x.startswith('"') and x.endswith('.cs"')},
    'GameProcessesStarted':0,'FilesDeleted':0,'NativeUefaModuleRebuilt':False}
(OUTPUT/'RESULT.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
(BASE/'CURRENT_CLASSIC_EXCLUSION_BUILD.txt').write_text(str(OUTPUT)+'\n',encoding='utf-8')
print(json.dumps({k:v for k,v in receipt.items() if k not in ('Sources','NativeCases')}),flush=True)
