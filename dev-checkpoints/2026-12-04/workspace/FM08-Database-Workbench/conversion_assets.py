"""Copy reviewed full game footprint for modern/classic private tests; never starts FM."""
import argparse
import json
from pathlib import Path
import shutil
import competition_inventory as ci
import conversion_audit as audit
import conversion_binding as binding
import ext_profile as ep
import workbench as wb

STATUS='PASS_COPIED_MODERN_AND_STOCK_GAME_FOOTPRINT_NOT_LAUNCHER_OR_FM_ADMITTED'
REQUIRED={'fm.exe','dbghelp.dll','msvcp71.dll','msvcr71.dll','unicows.dll','data/comps.efa','data/updates/update-802/data/comps.efa'}
EFA=('data/comps.efa','data/updates/update-802/data/comps.efa')


def need(ok,why):
    if not ok:raise ValueError(why)


def plan(modern,stock,game_hash,resources_hash,original_efa):
    modern,stock=Path(modern).resolve(),Path(stock).resolve();files=wb.inventory(modern)
    need(REQUIRED<=set(files),'Complete reviewed game footprint required')
    need(files['fm.exe']['sha256']==game_hash and files[EFA[1]]['sha256']==resources_hash,'Modern EXE/resources differ from binding')
    result={'modern':{},'stock':{}}
    # Enumerate the reviewed game footprint, never the entire development workspace.
    for mode,root in (('modern',modern),('stock',stock)):
        for relative in files:
            path=root/relative
            need(path.is_file() and not path.is_symlink() and root in path.resolve().parents,'Missing/escaping '+mode+' game asset: '+relative)
            result[mode][relative]=dict(source=str(path),sha256=wb.digest(path),bytes=path.stat().st_size)
    need(result['stock']['fm.exe']['sha256']==game_hash,'Original stock EXE differs')
    for relative in EFA:need(result['stock'][relative]['sha256']==original_efa[relative],'Stock competition resources are modified')
    need(wb.inventory(modern)==files,'Modern assets changed during inventory')
    return result


def verify(folder):
    folder=Path(folder).resolve();r=ep.read_json(folder/'ASSETS.json')
    need(r.get('status')==STATUS and r.get('builder_sha256')==wb.digest(Path(__file__)),'Current full asset copy required')
    need(r.get('game_started')is False and r.get('launcher_admitted')is False,'Asset copy cannot claim game/launcher admission')
    need(set(r['files'])=={'modern','stock'} and set(r['files']['modern'])==set(r['files']['stock']) and REQUIRED<=set(r['files']['modern']),'Both complete reviewed footprints required')
    for mode,files in r['files'].items():need(wb.inventory(folder/(mode+'-game'))==files,'Copied '+mode+' asset set/hash changed')
    need(r['files']['modern']['fm.exe']['sha256']==r['files']['stock']['fm.exe']['sha256']==r['game_sha256'],'Copied game EXE changed')
    need(r['files']['modern'][EFA[1]]['sha256']==r['modern_resources_sha256'],'Copied modern resource changed')
    parser=audit.load_pure(ci.EFA_READER,'conversion_assets_verify_efa')
    expected={rel:parser.EXPECTED_SOURCE_SHA256[rel] for rel in EFA}
    need(r['stock_resource_sha256']==expected,'Original stock resource declarations differ')
    members={}
    for relative in EFA:
        path=folder/'stock-game'/relative;need(wb.digest(path)==expected[relative],'Copied original stock EFA differs')
        members[relative]=len(parser.parse(path.read_bytes())['members'])
    need(members=={EFA[0]:15,EFA[1]:7},'Original resource membership differs')
    expected_files={mode+'-game/'+name:pin for mode,files in r['files'].items() for name,pin in files.items()}
    actual=wb.inventory(folder)
    need({k:v for k,v in actual.items() if k not in ('ASSETS.json','VERIFICATION.json')}==expected_files,'Unexpected asset-bundle files')
    return dict(status='PASS_BOTH_COPIED_GAME_FOOTPRINTS_AND_ORIGINAL_STOCK_ARCHIVES_NOT_FM',files_each=len(r['files']['modern']),stock_members=members,source_paths_used=False,game_started=False)


def prepare(binding_folder,modern_source,stock_source,output):
    binding_folder,modern_source,stock_source,output=map(lambda p:Path(p).resolve(),(binding_folder,modern_source,stock_source,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New game asset copy under Workbench/runs required')
    binding.verify(binding_folder);b=ep.read_json(binding_folder/'BINDING.json');runtime=ep.read_json(binding_folder/'runtime/BUNDLE.json')
    need(modern_source==Path(runtime['game_asset_source']).resolve(),'Explicit reviewed modern asset root required')
    parser=audit.load_pure(ci.EFA_READER,'conversion_assets_plan_efa');original={rel:parser.EXPECTED_SOURCE_SHA256[rel] for rel in EFA}
    pins=b['Runtime']['ActiveInputs'];game_hash=pins['Game']['Sha256'];resources_hash=pins['Resources']['Sha256']
    sources=plan(modern_source,stock_source,game_hash,resources_hash,original)
    need(shutil.disk_usage(wb.HERE).free>sum(pin['bytes'] for files in sources.values() for pin in files.values())+1024**3,'Two game copies require assets plus1GiB reserve')
    output.mkdir(parents=True,exist_ok=False)
    for mode,files in sources.items():
        for relative,pin in files.items():
            path=output/(mode+'-game')/relative;path.parent.mkdir(parents=True,exist_ok=True)
            with Path(pin['source']).open('rb') as incoming,path.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
            need(wb.digest(path)==pin['sha256'],'Copied game asset differs')
    need(all(wb.digest(Path(pin['source']))==pin['sha256'] for files in sources.values() for pin in files.values()),'Source assets changed during copy')
    r=dict(schema=1,status=STATUS,files={mode:{name:{k:pin[k] for k in ('sha256','bytes')} for name,pin in files.items()} for mode,files in sources.items()},
        source_roots=dict(modern=str(modern_source),stock=str(stock_source)),binding_sha256=wb.digest(binding_folder/'BINDING.json'),game_sha256=game_hash,
        modern_resources_sha256=resources_hash,stock_resource_sha256=original,parser_sha256=wb.digest(ci.EFA_READER),builder_sha256=wb.digest(Path(__file__)),
        stock_scope='Exact reviewed modern game relative footprint read from supplied stock installation root;unrelated development files excluded',
        source_writes=0,game_started=False,launcher_admitted=False,conversion_ready=False)
    wb.dump_new(output/'ASSETS.json',r);wb.dump_new(output/'VERIFICATION.json',verify(output));return r


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare')
    for name in ('binding-folder','modern-source','stock-source','output'):a.add_argument('--'+name,required=True)
    a=sub.add_parser('verify');a.add_argument('--folder',required=True)
    a=p.parse_args();r=prepare(a.binding_folder,a.modern_source,a.stock_source,a.output)if a.command=='prepare'else verify(a.folder)
    print(json.dumps(dict(status=r['status'],game_started=False,launcher_admitted=False)))
