"""Finalize metadata in a new post-SI database copy; no runtime/catalog admission."""
import argparse
import json
from pathlib import Path
import shutil
import conversion_finalize as cf
import conversion_plan
import database_inspect as intake
import domestic_refs
import ext_profile as ep
import native_export
import relation_snapshot as relations
import workbench as wb

POST='PASS_USER_DECLARED_SI_AND_NATIVE_IDENTITY_BRIDGE_NOT_RUNTIME_OR_CATALOG_ADMITTED'
STATUS='PASS_FINAL_METADATA_DATABASE_COPY_SOURCE_WORLD_IDENTITY_NOT_RUNTIME_OR_CATALOG_ADMITTED'
HISTORY='_workbench_conversion_provenance/SI_INPUT/'
OLD_METADATA={'manifest.json','SHA256SUMS.txt','WORKBENCH_TECHNICAL_FIXTURE.json'}


def need(ok,why):
    if not ok:raise ValueError(why)


def checked_post(path,confirmation):
    path,confirmation=Path(path).resolve(),Path(confirmation).resolve()
    r=ep.read_json(path)
    need(r.get('status')==POST and r.get('builder_sha256')==wb.digest(Path(cf.__file__)),'Current actual post-SI bridge required')
    review=Path(r['review']);need(wb.digest(review)==r['review_sha256'],'Post-SI review changed')
    v=ep.read_json(review);target=Path(r['database']).resolve();original=Path(r['original_source']).resolve()
    need(v['builder_sha256']==wb.digest(Path(cf.__file__)) and target==Path(v['database']).resolve()
         and original==Path(v['source']).resolve() and original!=target,'Review database/producer differs')
    before=wb.inventory(target)
    need(before==r['post_si_files'] and wb.inventory(original)==r['original_source_files']==v['source_files'],'Post-SI or original source changed')
    need(wb.digest(confirmation)==r['confirmation_sha256'],'Actual USER confirmation changed')
    ack=ep.read_json(confirmation)
    need(set(ack)=={'schema','action','actor','database','confirmed_files','statement'} and type(ack['schema'])is int and ack['schema']==1
         and ack['actor']=='USER' and ack['action']=='SI_EDITOR_OPEN_SAVE_CLOSE_CONFIRMED' and Path(ack['database']).resolve()==target
         and ack['confirmed_files']==before and isinstance(ack['statement'],str) and ack['statement'].strip(),'Actual USER editor declaration for exact snapshot required')
    if 'si_location_copy'in v:
        import review_location
        review_location.validate(review,v)
    else:need(target.parent==review.parent/'database','Wrong isolated SI review location')
    for name,h in v['input_pins'].items():need(wb.digest(Path(name))==h,'SI review input changed')
    _,copy,profile,baseline=cf.checked_stage(v['stage'],v['baseline_export'])
    seed,_=cf.checked_seed(v['seed_report'],copy,profile);cf.checked_consumer(v['consumer_report'])
    need(r['source_era']==v['source_era']==seed['source_era'] and r['source_server_sha256']==v['source_server_sha256']==r['original_source_files']['server_db.dat']['sha256'],'Original source-era identity differs')
    need(r['post_si_server_sha256']==before['server_db.dat']['sha256'],'Post-SI SERVER pin differs')
    for name,key in (('native-readback/provenance.json','post_si_native_provenance_sha256'),('typed-readback.json','typed_readback_sha256'),('domestic-readback.json','domestic_readback_sha256')):
        need(wb.digest(path.parent/name)==r[key],'Post-SI native evidence changed')
    parsed,_=relations.verify(path.parent/'native-readback')
    need(parsed['source']==str(target) and parsed['files']==before and parsed['parser_sha256']==wb.digest(native_export.build()),'Current complete read-only native export required')
    cf.compare_exports(baseline,parsed)
    typed=conversion_plan.verified_audit(path.parent/'typed-readback.json',profile)
    roles=domestic_refs.inspect(path.parent/'typed-readback.json',path.parent/'nation-readback/RESULT.json',profile)
    need(roles==ep.read_json(path.parent/'domestic-readback.json') and not roles['role_blockers'],'Post-SI domestic readback differs')
    need(not typed['missing_teams'] and not typed['occupied_stage_conflicts']
         and all(x['action']=='REUSE_EXACT' for x in typed['stage_label_actions'])
         and all(x['action']=='REUSE_EXACT' for lang in typed['languages'] for x in lang['competition_name_changes']),'Post-SI native identity/labels differ')
    _,canonical,world=cf.world_inventory(before)
    need((path.parent/'DATABASE_INPUT.json').read_bytes()==canonical and world==r['world_inventory_sha256']
         and r['world_hash_scheme']==cf.WORLD_SCHEME,'Post-SI canonical world inventory differs')
    need(r['deployment_fields']=={'Annual.SourceEraDatabaseSha256':r['source_server_sha256'],'DatabaseSourceSha256':world},'Post-SI source/world bridge differs')
    props=intake.metadata(target/(target.name+'.xml'))
    need(props.get('name')==target.name and props.get('required_version')=='8.0.2','SI metadata/folder identity differs')
    return r,v,profile


def mappings(files):
    need(OLD_METADATA<=set(files),'Complete old technical metadata required for provenance preservation')
    result={name:HISTORY+name if name in OLD_METADATA else name for name in files}
    need(len(set(result.values()))==len(result),'Provenance path collision')
    need(all(not Path(name).is_absolute() and '..'not in Path(name).parts for name in result.values()),'Contained relative database files required')
    need('manifest.json'not in result.values(),'Final manifest collision')
    return result


def manifest(post,profile,post_sha,name):
    return dict(Schema=1,Name=name,Database=name,Variant='EXT',RequiresModernUefaModule=True,
        Status='SI_VERIFIED_CONVERSION_COPY_PENDING_RUNTIME_CATALOG',SiVerified=True,RuntimeVerified=False,CompatibilityCatalogFinalized=False,
        SourceEra=post['source_era'],SourceEraDatabaseSha256=post['source_server_sha256'],TargetProfileId=profile['profile_id'],
        PostSiReadbackSha256=post_sha,HistoricalSiMetadata=HISTORY,
        VerificationScope='Actual USER SI open/save/close plus independent native protected PLAYER/relations/COMP/STAGE/LANG/NATION/domestic readback;not complete PERSON/runtime/FM admission')


def verify(folder):
    folder=Path(folder).resolve();r=ep.read_json(folder/'RESULT.json')
    need(type(r.get('schema'))is int and r['schema']==1 and r.get('status')==STATUS
         and r.get('builder_sha256')==wb.digest(Path(__file__)),'Current finalized-copy producer required')
    need(all(r.get(k)is False for k in ('runtime_admitted','catalog_admitted','conversion_ready')),'A copied database cannot claim runtime/catalog admission')
    need(r.get('game_started')is False and type(r.get('source_writes'))is int and r['source_writes']==0,'Copy-only finalization scope required')
    post_path,ack=Path(r['post_si']),Path(r['confirmation'])
    need(wb.digest(post_path)==r['post_si_sha256'] and wb.digest(ack)==r['confirmation_sha256'],'Finalization inputs changed')
    post,review,profile=checked_post(post_path,ack);source=Path(post['database']);target=folder/'database'/source.name
    need(r['source_era']==post['source_era'],'Final original-source era changed')
    need(Path(r['database']).resolve()==target.resolve() and target!=source,'Wrong finalized-copy destination')
    mapping=mappings(post['post_si_files']);need(r['copied_mapping']==mapping,'Source/provenance mapping changed')
    expected={dest:post['post_si_files'][name] for name,dest in mapping.items()}
    text=manifest(post,profile,wb.digest(post_path),source.name)
    need(ep.read_json(target/'manifest.json')==text,'Final metadata differs from actual SI proof')
    expected['manifest.json']={'sha256':wb.digest(target/'manifest.json'),'bytes':(target/'manifest.json').stat().st_size}
    need(wb.inventory(target)==expected==r['database_files'],'Final database file set/bytes changed')
    rows,canonical,world=cf.world_inventory(expected)
    need((folder/'DATABASE_INPUT.json').read_bytes()==canonical and world==r['world_inventory_sha256'] and r['world_hash_scheme']==cf.WORLD_SCHEME,'Final canonical inventory differs')
    need(r['catalog_file_pins']==rows and r['deployment_fields']=={'Annual.SourceEraDatabaseSha256':post['source_server_sha256'],'DatabaseSourceSha256':world},'Final source/world fields differ')
    need(r['post_si_world_inventory_sha256']==post['world_inventory_sha256'] and r['post_si_server_sha256']==expected['server_db.dat']['sha256'],'Post-SI native bytes differ')
    need(wb.inventory(source)==post['post_si_files'],'User SI snapshot changed during verification')
    return dict(status='PASS_FINALIZED_DATABASE_BYTES_METADATA_AND_CANONICAL_IDENTITY_NOT_RUNTIME',files=len(expected),world_inventory_sha256=world,source_writes=0,game_started=False)


def prepare(post_si,confirmation,output):
    post_si,confirmation,output=map(lambda p:Path(p).resolve(),(post_si,confirmation,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New finalized copy under Workbench/runs required')
    post,review,profile=checked_post(post_si,confirmation);source=Path(post['database']);mapping=mappings(post['post_si_files'])
    need(shutil.disk_usage(wb.HERE).free>sum(x['bytes'] for x in post['post_si_files'].values())+1024**3,'Final copy requires files plus1GiB reserve')
    target=output/'database'/source.name;target.mkdir(parents=True,exist_ok=False)
    for name,dest in mapping.items():
        path=target/dest;path.parent.mkdir(parents=True,exist_ok=True)
        with (source/name).open('rb') as incoming,path.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
        need(wb.digest(path)==post['post_si_files'][name]['sha256'],'Copied SI file differs')
    wb.dump_new(target/'manifest.json',manifest(post,profile,wb.digest(post_si),source.name))
    # Freeze all database metadata before hashing. The inventory never hashes itself.
    files=wb.inventory(target);rows,canonical,world=cf.world_inventory(files)
    with (output/'DATABASE_INPUT.json').open('xb') as stream:stream.write(canonical)
    need(wb.inventory(source)==post['post_si_files'],'User SI snapshot changed during copy')
    r=dict(schema=1,status=STATUS,post_si=str(post_si),post_si_sha256=wb.digest(post_si),confirmation=str(confirmation),confirmation_sha256=wb.digest(confirmation),
        database=str(target),database_files=files,copied_mapping=mapping,post_si_world_inventory_sha256=post['world_inventory_sha256'],
        world_inventory_sha256=world,world_hash_scheme=cf.WORLD_SCHEME,post_si_server_sha256=files['server_db.dat']['sha256'],
        source_era=post['source_era'],catalog_file_pins=rows,
        deployment_fields={'Annual.SourceEraDatabaseSha256':post['source_server_sha256'],'DatabaseSourceSha256':world},
        source_writes=0,game_started=False,runtime_admitted=False,catalog_admitted=False,conversion_ready=False,builder_sha256=wb.digest(Path(__file__)),
        pending=['Exact new source-era target/runtime-policy proof and portable resources/catalog','Foreign sporting facts,TEAM runtime/retention and actual FM career/save/season checks'])
    wb.dump_new(output/'RESULT.json',r);wb.dump_new(output/'VERIFICATION.json',verify(output));return r


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare')
    for name in ('post-si','confirmation','output'):a.add_argument('--'+name,required=True)
    a=sub.add_parser('verify');a.add_argument('--folder',required=True)
    a=p.parse_args();r=prepare(a.post_si,a.confirmation,a.output)if a.command=='prepare'else verify(a.folder)
    print(json.dumps(dict(status=r['status'],world_inventory_sha256=r['world_inventory_sha256'],runtime_admitted=False,conversion_ready=False)))
