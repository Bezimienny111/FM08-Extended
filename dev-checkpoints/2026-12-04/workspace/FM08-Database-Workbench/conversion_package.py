"""Assemble a private converted-source test package; no FM start or global preference writes."""
import argparse
import json
from pathlib import Path, PureWindowsPath
import shutil
import subprocess
import xml.etree.ElementTree as ET
import conversion_assets as assets
import conversion_binding as binding
import conversion_bundle as bundle
import conversion_catalog as catalog
import conversion_finalize as cf
import era_consumer as ec
import ext_profile as ep
import runtime_pair_checks as runtime
import workbench as wb

STATUS='PRIVATE_CONVERTED_SOURCE_PACKAGE_PREPARED_FM_ACCEPTANCE_PENDING'
DEPLOYMENT_STATUS='PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE'
ANCILLARY=('FmLauncher.exe','FmLauncher.deps.json','FmLauncher.runtimeconfig.json','FmLauncher.languages.json','LICENSE')


def need(ok,why):
    if not ok:raise ValueError(why)


def native_data_path(raw):
    need(len(raw)<=65536 and b'<!DOCTYPE' not in raw.upper().replace(b'\0',b''),'Bounded plain preference XML required')
    root=ET.fromstring(raw);values=root.findall("string[@id='valu']")
    need(root.tag=='record' and len(values)==1,'Single native user-data value required')
    value=values[0].get('value','')
    # Native Windows preference serialization prefixes local drive paths with '/'.
    if len(value)>3 and value[0]=='/' and value[1].isalpha() and value[2:4]==':/':value=value[1:]
    path=PureWindowsPath(value)
    need(path.is_absolute() and not path.drive.startswith('\\\\') and '..' not in path.parts,'Explicit local absolute native data directory required')
    return path


def checked_preference(path,expected):
    path=Path(path).resolve();raw=path.read_bytes()
    need(native_data_path(raw)==PureWindowsPath(str(Path(expected).resolve())),'Launcher/native user-data paths differ; global settings left unchanged')
    return dict(path=str(path),sha256=wb.digest(path),native_data_path=str(native_data_path(raw)))


def relocated(pins):
    result={role:dict(pin) for role,pin in pins.items()}
    for role,pin in result.items():
        old=Path(pin['Path']);prefix=Path('runtime/payload')
        need(old.is_relative_to(prefix),'Expected finalized relative input path')
        relative=old.relative_to(prefix)
        pin['Path']=('game/modern/fm.exe' if role=='Game' else
                     'game/modern/data/updates/update-802/data/comps.efa' if role=='Resources' else
                     'FmLauncher.dll' if role=='Helper' else 'runtime/'+relative.as_posix())
    return result


def deployment(original,b,pins):
    d=json.loads(json.dumps(original));d.update(Status=DEPLOYMENT_STATUS,DatabaseSourceSha256=b['DatabaseSourceSha256'])
    for role,pin in pins.items():
        if ':' in role:
            section,key=role.split(':',1);d['Cups' if section=='Cup' else section][key]=pin
        else:d[role]=pin
    return d


def verify(folder):
    folder=Path(folder).resolve();r=ep.read_json(folder/'PACKAGE.json')
    need(r.get('status')==STATUS and r.get('builder_sha256')==wb.digest(Path(__file__)),'Current private package producer required')
    need(r.get('game_started')is False and r.get('conversion_ready')is False,'Preparation is not FM acceptance')
    pref=checked_preference(r['preference']['path'],r['user_data_path'])
    # Rewriting the same path by FM is harmless; a different effective path refuses.
    target=Path(r['database']);need(target.parent==Path(r['user_data_path'])/'db','Database outside declared native data root')
    files=wb.inventory(target);need(files==r['database_files'],'Private converted database changed')
    need(cf.world_inventory(files)[2]==r['database_world_sha256'],'Private converted world changed')
    expected=r['files'];actual=wb.inventory(folder)
    need({k:v for k,v in actual.items() if k not in ('PACKAGE.json','VERIFICATION.json')}==expected,'Private package file set/hash changed')
    b=ep.read_json(folder/'binding/BINDING.json');d=ep.read_json(folder/'uefa-deployment.json')
    pins=relocated(b['Runtime']['ActiveInputs'])
    need(bundle.fingerprint(pins,b['SourceEra'])==b['RulesSha256']==r['rules_sha256'],'Relocated runtime rules changed')
    for pin in pins.values():need(wb.digest(bundle.local(folder,pin['Path']))==pin['Sha256'],'Runtime role changed')
    need(d==deployment(ep.read_json(folder/'binding/deployment.candidate.json'),b,pins),'Deployment differs from finalized binding')
    value=ep.read_json(folder/'database-catalog.json');row=value['Databases'][0]
    expected_catalog=catalog.catalog(b['Database']['Path'].split('/')[-1],b['RulesSha256'],files)
    expected_catalog['Databases'][0]['Directory']=target.name;expected_catalog['ModernOnlyDirectories']=[target.name]
    need(value==expected_catalog,'Private catalog identity/file pins changed')
    outer=ep.read_json(folder/'UefaLauncherPackage.json')
    need(outer==dict(Schema=1,Catalog=dict(Path='database-catalog.json',Sha256=wb.digest(folder/'database-catalog.json')),
        ModernDeployment=dict(Path='uefa-deployment.json',Sha256=wb.digest(folder/'uefa-deployment.json')),
        RulesSha256=b['RulesSha256'],GameSha256=pins['Game']['Sha256'],ClassicResourcesSha256=assets_stock_hash()),'Outer package pins differ')
    need(wb.digest(folder/'game/stock/fm.exe')==pins['Game']['Sha256'] and
         wb.digest(folder/'game/stock/data/updates/update-802/data/comps.efa')==assets_stock_hash(),'Stock launch/resource check changed')
    return dict(status='PASS_COPIED_PRIVATE_PACKAGE_AND_NATIVE_DATA_PATH_NOT_FM',database_files=len(files),runtime_roles=len(pins),
                native_data_path=pref['native_data_path'],preference_written=False,game_started=False,conversion_ready=False)


def assets_stock_hash():return 'd5aed6f0058c10a1c4688474e1b2c9c819c052ccdf785d54e368409259473d78'


def prepare(binding_folder,asset_folder,user_data_path,preference,database_directory,output):
    source,asset_folder,data,preference,output=map(lambda p:Path(p).resolve(),(binding_folder,asset_folder,user_data_path,preference,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New private package under Workbench/runs required')
    need(data==wb.ROOT/'Dane','First private package uses existing reviewed Dane root without preference changes')
    need(database_directory and Path(database_directory).name==database_directory and database_directory not in ('.','..'),'Contained new database directory required')
    target=data/'db'/database_directory;need(not target.exists(),'Private database destination already exists; never overwrite SI/source files')
    preference_pin=checked_preference(preference,data)
    binding.verify(source);assets.verify(asset_folder);b=ep.read_json(source/'BINDING.json')
    original=ep.read_json(source/'runtime/payload/uefa-deployment.candidate.json')
    source_db=source/b['Database']['Path'];db_files=wb.inventory(source_db)
    pins=relocated(b['Runtime']['ActiveInputs']);copies={}
    for mode in ('modern','stock'):
        copies.update({'game/'+mode+'/'+rel:asset_folder/(mode+'-game')/rel for rel in wb.inventory(asset_folder/(mode+'-game'))})
    for role,pin in pins.items():
        if role not in ('Game','Resources'):copies[pin['Path']]=source/b['Runtime']['ActiveInputs'][role]['Path']
    copies.update({name:runtime.BASE_PACKAGE/name for name in ANCILLARY})
    source_pins={str(p):wb.digest(p) for p in copies.values()}
    need(shutil.disk_usage(wb.HERE).free>sum(p.stat().st_size for p in copies.values())+sum(p['bytes'] for p in db_files.values())+1024**3,'Package requires copies plus1GiB reserve')
    output.mkdir(parents=True,exist_ok=False)
    for relative,src in copies.items():
        dst=output/relative;dst.parent.mkdir(parents=True,exist_ok=True)
        with src.open('rb') as incoming,dst.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
    # New folder only; exact DB bytes/world remain independent of physical folder name.
    target.mkdir(parents=True,exist_ok=False)
    for relative in db_files:
        dst=target/relative;dst.parent.mkdir(parents=True,exist_ok=True)
        with (source_db/relative).open('rb') as incoming,dst.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
    need(wb.inventory(source_db)==wb.inventory(target)==db_files,'Source/copied database differs')
    (output/'binding').mkdir()
    wb.dump_new(output/'binding/BINDING.json',b);wb.dump_new(output/'binding/deployment.candidate.json',original)
    wb.dump_new(output/'uefa-deployment.json',deployment(original,b,pins))
    c=catalog.catalog(source_db.name,b['RulesSha256'],db_files);c['Databases'][0]['Directory']=target.name;c['ModernOnlyDirectories']=[target.name]
    wb.dump_new(output/'database-catalog.json',c)
    wb.dump_new(output/'UefaLauncherPackage.json',dict(Schema=1,Catalog=dict(Path='database-catalog.json',Sha256=wb.digest(output/'database-catalog.json')),
        ModernDeployment=dict(Path='uefa-deployment.json',Sha256=wb.digest(output/'uefa-deployment.json')),RulesSha256=b['RulesSha256'],
        GameSha256=pins['Game']['Sha256'],ClassicResourcesSha256=assets_stock_hash()))
    checker=ec.build_check(wb.HERE/'managed/ConvertedPackageChecks.cs',output.parent/(output.name+'-checks'),output/'FmLauncher.dll')
    result=output.parent/(output.name+'-checks')/'PREPARE.json'
    run=subprocess.run([str(ec.DOTNET),str(checker),str(output),str(data),str(result),'prepare'],capture_output=True,encoding='utf-8')
    (result.parent/'prepare.log').write_text(run.stdout+run.stderr,encoding='utf-8');need(run.returncode==0,'Actual package/INI checks failed: '+run.stderr)
    need(all(wb.digest(Path(p))==h for p,h in source_pins.items()),'Package sources changed during copy')
    need(checked_preference(preference,data)==preference_pin,'Native preferences changed while preparing')
    r=dict(schema=1,status=STATUS,builder_sha256=wb.digest(Path(__file__)),binding=str(source),binding_sha256=wb.digest(source/'BINDING.json'),
        preference=preference_pin,user_data_path=str(data),database=str(target),database_files=db_files,database_world_sha256=b['DatabaseSourceSha256'],
        rules_sha256=b['RulesSha256'],source_era=b['SourceEra'],source_pins=source_pins,actual_controller_checks=ep.read_json(result),
        files=wb.inventory(output),game_started=False,conversion_ready=False,global_preferences_written=False,accepted_sources_written=False,
        scope='Private local machine package; native data root checked, not redirected. No GUI/FM launch or production catalog admission.')
    wb.dump_new(output/'PACKAGE.json',r);wb.dump_new(output/'VERIFICATION.json',verify(output));return r


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare')
    for name in ('binding-folder','asset-folder','user-data-path','preference','database-directory','output'):a.add_argument('--'+name,required=True)
    a=sub.add_parser('verify');a.add_argument('--folder',required=True)
    a=p.parse_args();r=prepare(a.binding_folder,a.asset_folder,a.user_data_path,a.preference,a.database_directory,a.output)if a.command=='prepare'else verify(a.folder)
    print(json.dumps(dict(status=r['status'],game_started=False,conversion_ready=False)))
