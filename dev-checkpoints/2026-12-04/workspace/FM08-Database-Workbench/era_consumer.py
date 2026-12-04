"""Compile a private source-era controller from authenticated frozen sources; no MSBuild or game launch."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import uuid
import workbench as wb

BASE=wb.ROOT/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120/load-table-hold-20261130'
BASE_SHA='95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148'
DOTNET=Path(r'C:/Program Files/dotnet/dotnet.exe')
COMPILER=Path(r'C:/Program Files/dotnet/sdk/8.0.403/Roslyn/bincore/csc.dll')
OVERRIDES=('UefaInitialDomesticResults.cs','UefaNativeQualifyingImage.cs','UefaPrivateProgram.cs')


def recipe():
    receipt=BASE/'ControllerSources.json';rsp=BASE/'Controller.rsp';controller=BASE/'FmLauncher.dll'
    if wb.digest(controller)!=BASE_SHA:raise ValueError('Frozen baseline controller changed')
    rows=json.loads(receipt.read_text(encoding='utf-8'));known={str(Path(r['Path']).resolve()):r for r in rows}
    if len(known)!=129 or len(known)!=len(rows):raise ValueError('Expected exact129 frozen controller sources')
    for r in rows:
        if wb.digest(Path(r['Path']))!=r['Sha256']:raise ValueError('Frozen controller source changed: '+r['Path'])
    inputs=[receipt,rsp,controller,DOTNET,COMPILER,Path(__file__)];sources=[];flags=[]
    for line in rsp.read_text(encoding='utf-8-sig').splitlines():
        if not line:continue
        if line.startswith('/out:'):continue
        if line.startswith('"') and line.endswith('"'):
            path=Path(line[1:-1]).resolve()
            if str(path) not in known:raise ValueError('Unpinned controller source in response file')
            inputs.append(path);sources.append(path);continue
        if line.startswith(('/r:','/analyzer:','/resource:')):
            found=re.match(r'/[^:]+:"([^"]+)"',line)
            if found is None:raise ValueError('Unreviewed external compiler input syntax')
            path=Path(found.group(1)).resolve()
            if not path.is_file() or not (wb.ROOT in path.parents or Path('C:/Program Files/dotnet').resolve() in path.parents):raise ValueError('Compiler input outside reviewed roots')
            inputs.append(path)
        elif not line.startswith(('/nologo','/nullable:','/warnaserror','/langversion:','/optimize','/deterministic','/nostdlib','/target:','/main:')):
            raise ValueError('Unknown controller compiler option: '+line)
        flags.append(line)
    if len(sources)!=129 or len({p.name for p in sources})!=129:raise ValueError('Controller source set differs')
    overrides={name:wb.HERE/'runtime/SourceEra'/name for name in OVERRIDES}
    extra=wb.HERE/'runtime/SourceEra/UefaSourceEraBinding.cs';inputs.extend([*overrides.values(),extra])
    pins={str(p):wb.digest(p) for p in inputs}
    return flags,sources,overrides,extra,pins


def build():
    flags,sources,overrides,extra,pins=recipe();key=hashlib.sha256(json.dumps(pins,sort_keys=True).encode()).hexdigest()[:16]
    for folder in sorted((wb.HERE/'builds').glob('source-era-controller-'+key+'-*')):
        receipt=folder/'build.json'
        if not receipt.exists():continue
        r=json.loads(receipt.read_text(encoding='utf-8'))
        if r['inputs']!=pins or any(wb.digest(folder/name)!=h for name,h in r['outputs'].items()):raise ValueError('Source-era build receipt/output changed')
        return folder/'FmLauncher.dll'
    folder=wb.HERE/'builds'/('source-era-controller-'+key+'-'+uuid.uuid4().hex[:8]);copies=folder/'sources';copies.mkdir(parents=True,exist_ok=False)
    chosen=[]
    for path in sources:
        src=overrides.get(path.name,path);target=copies/path.name;shutil.copyfile(src,target);chosen.append(target)
    target=copies/extra.name;shutil.copyfile(extra,target);chosen.append(target)
    response=folder/'Controller.rsp';lines=flags+['"'+str(p)+'"' for p in chosen]+['/out:"'+str(folder/'FmLauncher.dll')+'"']
    response.write_text('\n'.join(lines)+'\n',encoding='utf-8')
    with (folder/'build.log').open('x',encoding='utf-8') as log:r=subprocess.run([str(DOTNET),str(COMPILER),'@'+str(response)],stdout=log,stderr=subprocess.STDOUT)
    if r.returncode:raise ValueError((folder/'build.log').read_text(encoding='utf-8-sig'))
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Source/compiler inputs changed while compiling')
    outputs={str(p.relative_to(folder)):wb.digest(p) for p in folder.rglob('*') if p.is_file()}
    wb.dump_new(folder/'build.json',dict(status='PRIVATE_SOURCE_ERA_CONTROLLER_COMPILED_NOT_DEPLOYED',inputs=pins,outputs=outputs,baseline_controller_sha256=BASE_SHA,
        changed_existing_sources=list(OVERRIDES),new_source=extra.name,source_count=130,no_msbuild=True,no_cleanup=True,game_started=False))
    return folder/'FmLauncher.dll'


def build_check(source,folder,controller):
    source,folder,controller=Path(source).resolve(),Path(folder).resolve(),Path(controller).resolve()
    if folder.exists() or (wb.HERE/'runs').resolve() not in folder.parents:raise ValueError('New checker directory under Workbench/runs required')
    flags,_,_,_,pins=recipe();folder.mkdir(parents=True,exist_ok=False)
    # Only compiler/reference options; tests refer to the actual complete controller assembly.
    options=[f for f in flags if not f.startswith(('/resource:','/target:','/main:'))]
    options+=['/target:exe','/r:"'+str(controller)+'"','/out:"'+str(folder/'FmLauncher.Tests.dll')+'"','"'+str(source)+'"']
    response=folder/'checks.rsp';response.write_text('\n'.join(options)+'\n',encoding='utf-8')
    with (folder/'build.log').open('x',encoding='utf-8') as log:r=subprocess.run([str(DOTNET),str(COMPILER),'@'+str(response)],stdout=log,stderr=subprocess.STDOUT)
    if r.returncode:raise ValueError((folder/'build.log').read_text(encoding='utf-8-sig'))
    shutil.copyfile(controller,folder/'FmLauncher.dll')
    wb.dump_new(folder/'FmLauncher.Tests.runtimeconfig.json',{'runtimeOptions':{'tfm':'net8.0','frameworks':[{'name':'Microsoft.NETCore.App','version':'8.0.0'},{'name':'Microsoft.WindowsDesktop.App','version':'8.0.0'}]}})
    wb.dump_new(folder/'build.json',dict(source=str(source),source_sha256=wb.digest(source),controller_sha256=wb.digest(controller),compiler_inputs=pins,outputs={p.name:wb.digest(p) for p in folder.iterdir() if p.is_file()}))
    return folder/'FmLauncher.Tests.dll'


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('command',choices=['build']);p.parse_args()
    path=build();print(json.dumps(dict(status='PRIVATE_COMPILED_NOT_DEPLOYED',controller=str(path),sha256=wb.digest(path),game_started=False)))
