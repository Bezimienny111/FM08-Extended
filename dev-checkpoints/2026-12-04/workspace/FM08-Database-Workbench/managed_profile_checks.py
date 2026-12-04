"""Build/run pure existing managed data validators. No MSBuild or game launch."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import uuid
import workbench as wb


def build(controller):
    controller=Path(controller).resolve();source=wb.HERE/'managed/ProfileChecks.cs'
    dotnet=Path(r'C:\Program Files\dotnet\dotnet.exe')
    compiler=Path(r'C:\Program Files\dotnet\sdk\8.0.403\Roslyn\bincore\csc.dll')
    folders=[Path(r'C:\Program Files\dotnet\packs\Microsoft.NETCore.App.Ref\8.0.10\ref\net8.0'),Path(r'C:\Program Files\dotnet\packs\Microsoft.WindowsDesktop.App.Ref\8.0.10\ref\net8.0')]
    if not dotnet.is_file() or not compiler.is_file() or any(not p.is_dir() for p in folders):raise ValueError('Reviewed .NET8 compiler/reference set unavailable; new toolchain review required')
    all_refs=sorted(p for folder in folders for p in folder.glob('*.dll'));selected={}
    # Desktop facades extend these same-version Core facades for a Windows target.
    reviewed_facades={'microsoft.visualbasic.dll','system.drawing.dll','windowsbase.dll'}
    for folder in folders:
        for path in sorted(folder.glob('*.dll')):
            key=path.name.lower()
            if key in selected and key not in reviewed_facades:raise ValueError('Unreviewed duplicate reference assembly '+key)
            selected[key]=path
    refs=list(selected.values())
    pins={str(p):wb.digest(p) for p in [source,controller,dotnet,compiler,*all_refs]};pins['builder']=wb.digest(Path(__file__))
    key=hashlib.sha256(json.dumps(pins,sort_keys=True).encode()).hexdigest()[:16]
    for folder in sorted((wb.HERE/'builds').glob('managed-profile-'+key+'-*')):
        receipt=folder/'build.json'
        if not receipt.exists():continue
        proof=json.loads(receipt.read_text(encoding='utf-8'))
        if proof['inputs']!=pins or any(wb.digest(folder/name)!=sha for name,sha in proof['outputs'].items()):raise ValueError('Managed checker build changed')
        return dotnet,folder/'FmLauncher.Tests.dll'
    folder=wb.HERE/'builds'/('managed-profile-'+key+'-'+uuid.uuid4().hex[:8]);folder.mkdir(parents=True)
    out=folder/'FmLauncher.Tests.dll'
    args=[str(dotnet),str(compiler),'/nologo','/noconfig','/nostdlib+','/target:exe','/optimize+','/nullable:enable','/out:'+str(out),'/r:'+str(controller)]
    args+=['/r:'+str(p) for p in refs]
    with (folder/'build.log').open('x',encoding='utf-8') as log:r=subprocess.run(args+[str(source)],stdout=log,stderr=subprocess.STDOUT)
    if r.returncode:raise RuntimeError((folder/'build.log').read_text(encoding='utf-8'))
    shutil.copyfile(controller,folder/'FmLauncher.dll')
    wb.dump_new(folder/'FmLauncher.Tests.runtimeconfig.json',{'runtimeOptions':{'tfm':'net8.0','frameworks':[{'name':'Microsoft.NETCore.App','version':'8.0.0'},{'name':'Microsoft.WindowsDesktop.App','version':'8.0.0'}]}})
    outputs={p.name:wb.digest(p) for p in folder.iterdir() if p.is_file()}
    wb.dump_new(folder/'build.json',dict(inputs=pins,outputs=outputs,no_msbuild=True,no_cleanup=True))
    return dotnet,out


def check(package):
    package=Path(package).resolve();host,checker=build(package/'FmLauncher.dll')
    result=subprocess.run([str(host),str(checker),str(package)],capture_output=True,text=True,encoding='utf-8')
    if result.returncode:raise ValueError('Managed input checks refused target: '+result.stderr.strip())
    proof=json.loads(result.stdout)
    if proof.get('status')!='PASS_REUSED_MANAGED_INPUT_VALIDATORS_NOT_FM' or proof.get('gameStarted') or proof.get('processMemoryAccess'):raise ValueError('Unexpected managed checker result')
    return dict(checker=str(checker),checker_sha256=wb.digest(checker),build_receipt_sha256=wb.digest(checker.parent/'build.json'),result=proof)
