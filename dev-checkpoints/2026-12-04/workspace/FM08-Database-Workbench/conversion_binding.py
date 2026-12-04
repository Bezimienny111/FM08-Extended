"""Bind copied finalized DB and relative runtime inputs; still no active launcher/game."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import conversion_bundle as runtime
import conversion_database as database
import conversion_finalize as cf
import ext_profile as ep
import workbench as wb

STATUS='SOURCE_ERA_DATABASE_RUNTIME_BINDING_CANDIDATE_NOT_GAME_OR_LAUNCHER_ADMITTED'


def need(ok,why):
    if not ok:raise ValueError(why)


def revision(era,world,rules):
    row=dict(SourceEra=era,DatabaseSourceSha256=world,RulesSha256=rules)
    return 'UEFA_SOURCE_ERA_V1_'+hashlib.sha256(json.dumps(row,sort_keys=True,separators=(',',':'),allow_nan=False).encode()).hexdigest()


def spec(era,world,rules,name,pins):
    return dict(Schema=1,Status=STATUS,TargetRevision=revision(era,world,rules),SourceEra=era,
        Database=dict(Path='database/'+name,Inventory='DATABASE_INPUT.json',Sha256=world),
        DatabaseSourceSha256=world,AnnualSourceEraDatabaseSha256=era['SourceDatabaseSha256'],RulesSha256=rules,
        Runtime=dict(Path='runtime/payload',ActiveInputs={role:dict(Path='runtime/payload/'+pin['Path'],Sha256=pin['Sha256']) for role,pin in pins.items()}),
        RuntimeAdmitted=False,CatalogAdmitted=False,ConversionReady=False)


def verify(folder):
    folder=Path(folder).resolve();proof=ep.read_json(folder/'BUNDLE_PROOF.json')
    need(type(proof.get('schema'))is int and proof['schema']==1 and proof.get('builder_sha256')==wb.digest(Path(__file__))
         and proof.get('status')==STATUS,'Current unadmitted binding bundle required')
    need(all(proof.get(k)is False for k in ('game_started','launcher_admitted','conversion_ready')),'Binding is not game/launcher admission')
    actual=wb.inventory(folder)
    need({k:v for k,v in actual.items() if k not in ('BUNDLE_PROOF.json','VERIFICATION.json')}==proof['files'],'Binding bundle file set/hash changed')
    runtime.verify(folder/'runtime');r=ep.read_json(folder/'runtime/BUNDLE.json')
    binding=ep.read_json(folder/'BINDING.json');name=proof['database_name']
    need(isinstance(name,str) and name and Path(name).name==name and name not in ('.','..'),'Contained database basename required')
    target=folder/'database'/name;files=wb.inventory(target);_,canonical,world=cf.world_inventory(files)
    need((folder/'DATABASE_INPUT.json').read_bytes()==canonical,'Final canonical inventory changed')
    manifest=ep.read_json(target/'manifest.json')
    need(manifest.get('Status')=='SI_VERIFIED_CONVERSION_COPY_PENDING_RUNTIME_CATALOG' and manifest.get('SiVerified')is True
         and manifest.get('RuntimeVerified')is False and manifest.get('CompatibilityCatalogFinalized')is False,'Copied SI metadata cannot admit runtime')
    need(manifest['Name']==manifest['Database']==name and manifest['SourceEra']==r['source_era']
         and manifest['SourceEraDatabaseSha256']==r['source_era']['SourceDatabaseSha256'],'Database/runtime source-era differs')
    need(binding==spec(r['source_era'],world,r['rules_sha256'],name,r['active_inputs']),'Source/world/runtime binding differs')
    need(proof['database_world_sha256']==world and proof['rules_sha256']==binding['RulesSha256'] and proof['target_revision']==binding['TargetRevision'],'Binding receipt differs')
    need(not (folder/'FmLauncher.exe').exists() and not (folder/'UefaLauncherPackage.json').exists()
         and not (folder/'database-catalog.json').exists(),'Unadmitted bundle must not expose an active launcher/catalog')
    return dict(status='PASS_COPIED_DATABASE_AND_RELATIVE_RUNTIME_BINDING_NOT_FM_OR_CATALOG',files=len(files),runtime_inputs=16,
        database_world_sha256=world,target_revision=binding['TargetRevision'],game_started=False,source_paths_used=False)


def prepare(final_database,runtime_bundle,output):
    final_database,runtime_bundle,output=map(lambda p:Path(p).resolve(),(final_database,runtime_bundle,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New binding bundle under Workbench/runs required')
    database.verify(final_database);runtime.verify(runtime_bundle)
    d=ep.read_json(final_database/'RESULT.json');r=ep.read_json(runtime_bundle/'BUNDLE.json')
    need(d['source_era']==r['source_era'],'Final DB and runtime belong to different source-era inputs')
    sources={'runtime/'+name:(runtime_bundle/name,value) for name,value in wb.inventory(runtime_bundle).items()}
    source_db=Path(d['database']);name=source_db.name
    sources.update({'database/'+name+'/'+rel:(source_db/rel,value) for rel,value in d['database_files'].items()})
    inventory=final_database/'DATABASE_INPUT.json';sources['DATABASE_INPUT.json']=(inventory,dict(sha256=wb.digest(inventory),bytes=inventory.stat().st_size))
    need(shutil.disk_usage(wb.HERE).free>sum(v['bytes'] for _,v in sources.values())+1024**3,'Binding copies require files plus1GiB reserve')
    output.mkdir(parents=True,exist_ok=False)
    for relative,(src,pin) in sources.items():
        dst=output/relative;dst.parent.mkdir(parents=True,exist_ok=True)
        with src.open('rb') as incoming,dst.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
        need(wb.digest(dst)==pin['sha256'],'Binding copy differs')
    value=spec(r['source_era'],d['world_inventory_sha256'],r['rules_sha256'],name,r['active_inputs'])
    wb.dump_new(output/'BINDING.json',value)
    need(all(wb.digest(src)==pin['sha256'] for src,pin in sources.values()),'Input changed during binding copy')
    proof=dict(schema=1,status=STATUS,files=wb.inventory(output),database_name=name,
        database_world_sha256=d['world_inventory_sha256'],rules_sha256=r['rules_sha256'],target_revision=value['TargetRevision'],
        source_reports={str(final_database/'RESULT.json'):wb.digest(final_database/'RESULT.json'),str(runtime_bundle/'BUNDLE.json'):wb.digest(runtime_bundle/'BUNDLE.json')},
        builder_sha256=wb.digest(Path(__file__)),game_started=False,launcher_admitted=False,conversion_ready=False,source_writes=0,
        pending=['Full game assets and separate stock-game/UI prerequisite','New exact target/catalog/private launcher deployment and actual FM career/save/season acceptance'])
    wb.dump_new(output/'BUNDLE_PROOF.json',proof);wb.dump_new(output/'VERIFICATION.json',verify(output));return proof


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare')
    for name in ('final-database','runtime-bundle','output'):a.add_argument('--'+name,required=True)
    a=sub.add_parser('verify');a.add_argument('--folder',required=True)
    a=p.parse_args();r=prepare(a.final_database,a.runtime_bundle,a.output)if a.command=='prepare'else verify(a.folder)
    print(json.dumps(dict(status=r['status'],target_revision=r['target_revision'],conversion_ready=False)))
