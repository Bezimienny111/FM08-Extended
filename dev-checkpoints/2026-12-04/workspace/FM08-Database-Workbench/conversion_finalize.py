"""Prepare an isolated SI review and verify post-SI identity; no runtime/catalog admission."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import conversion_audit as audit
import database_inspect as intake
import domestic_refs
import ext_profile as ep
import nation_export
import native_export
import relation_snapshot as relations
import source_era_seed as seed
import source_team_gate as team_gate
import workbench as wb

CSV={'clubs.csv','future-transfers.csv','loans.csv','ownership.csv','players.csv','retirements.csv','rosters.csv'}
WORLD_SCHEME='FM08_PRIVATE_SORTED_RELATIVE_FILE_SHA256_JSON_V1'


def need(ok,why):
    if not ok:raise ValueError(why)


def world_inventory(files):
    """Match prepare_private_deployment.py; hash canonical JSON, not pretty report bytes."""
    need(files and all(isinstance(name,str) and not Path(name).is_absolute() and '..' not in Path(name).parts for name in files),'Bounded relative inventory paths required')
    # WindowsPath ordering is case-insensitive, exactly as sorted(database.rglob('*')).
    rows=[dict(Path=str(path),Sha256=files[path.as_posix()]['sha256']) for path in sorted(map(Path,files))]
    payload=json.dumps(rows,sort_keys=True).encode('utf-8')
    return rows,payload,hashlib.sha256(payload).hexdigest()


def compare_exports(baseline,readback):
    need(CSV.issubset(baseline['exports']) and CSV.issubset(readback['exports']),'Complete seven protected CSV exports required')
    need(all(baseline['exports'][name]==readback['exports'][name] for name in CSV),'Protected source CSV changed during conversion/SI')


def checked_stage(folder,baseline):
    folder,baseline=Path(folder).resolve(),Path(baseline).resolve()
    need((wb.HERE/'runs').resolve() in folder.parents,'Owned C05 stage required')
    result=ep.read_json(folder/'RESULT.json');copy=ep.read_json(folder/'COPY_PROOF.json')
    need(result.get('status')=='PASS_NATIVE_TECHNICAL_CONVERSION_COPY_INDEPENDENT_READBACK_NOT_SI_OR_FM','Independent native stage readback required')
    for name,key in (('COPY_PROOF.json','copy_proof_sha256'),('native-readback/provenance.json','native_export_provenance_sha256'),('typed-readback.json','typed_readback_sha256'),('domestic-readback.json','domestic_readback_sha256')):
        need(wb.digest(folder/name)==result[key],'C05 readback proof changed: '+name)
    source,destination=Path(copy['source']).resolve(),Path(copy['destination']).resolve()
    need(destination.parent==folder and source!=destination and result['source']==str(source) and result['destination']==str(destination),'Stage source/destination differs')
    need(wb.inventory(source)==copy['source_files'] and wb.inventory(destination)==copy['output_files'],'Protected source or stage candidate changed')
    need(wb.digest(folder/'MEMORY_PROOF.json')==copy['memory_proof_sha256'],'Native inverse proof changed')
    memory=ep.read_json(folder/'MEMORY_PROOF.json')
    need(memory['source']==str(source) and memory['source_files']==copy['source_files'] and memory['status']=='PASS_NATIVE_LANG_IN_MEMORY_TRANSFORMS_INVERSE_NOT_DATABASE_COPY','Original transform binding differs')
    need(all(r['inverse_expanded_exact'] and r['reviewed_new_records_exact'] for r in memory['native']['files'].values()) and len(memory['language']['languages'])==20 and all(r['inverse_expanded_exact'] and r['reviewed_alias_payload_and_flags_exact'] for r in memory['language']['languages']),'Full native/language inverse evidence required')
    b,_=relations.verify(baseline);new,_=relations.verify(folder/'native-readback')
    need(b['source']==str(source) and b['files']==copy['source_files'] and new['source']==str(destination) and new['files']==copy['output_files'],'Baseline/readback belongs to another snapshot')
    compare_exports(b,new)
    profile=ep.check(copy['profile_path'])
    need(memory['profile_id']==profile['profile_id'],'Structural target differs')
    return result,copy,profile,b


def checked_seed(path,copy,profile):
    path=Path(path).resolve();r=ep.read_json(path)
    need(r.get('status')=='PASS_SOURCE_ERA_TECHNICAL_SEED_JSON_BINARY_XML_NOT_DEPLOYED_OR_FM' and r['builder_sha256']==wb.digest(Path(seed.__file__)),'Current technical source-era seed report required')
    need(r['source']==copy['source'] and r['source_files']==copy['source_files'] and r['template_profile_id']==profile['profile_id'],'Seed/source/structural target differs')
    inputs=[Path(p) for p in r['input_pins']];need(len(inputs)==3,'Explicit seed producer inputs required')
    for p in inputs:need(wb.digest(p)==r['input_pins'][str(p)],'Seed producer input changed')
    candidate,payloads=seed.verify_candidate(inputs[0])
    need(candidate['source_files']==copy['source_files'],'Source-era original inventory differs')
    gate=r.get('source_team_gate')
    need(gate is not None and Path(gate['model']).resolve()==Path(candidate['input_roles']['teams']).resolve(),'Seed must retain the compiler source TEAM evidence')
    slot_data=ep.read_json(inputs[2])
    team_gate.restore(gate,candidate['source_files'],[uid for cup in slot_data['Cups']for uid in cup['TeamUids']])
    need(ep.read_json(inputs[1])==profile,'Seed structural profile differs')
    art=profile['active_artifacts'];xmls={uid:Path(art['Cup:'+str(uid)]['source_path']).read_bytes() for uid in seed.CUPS}
    actual,binary=seed.compile_seed(ep.read_json(art['SeedJson']['source_path']),Path(art['Seed']['source_path']).read_bytes(),xmls,payloads['first_draw'],payloads['domestic'],slot_data,set(candidate['proof']['retained_team_uids']))
    need(r['source_era']==actual['SourceEra'],'Seed source-era metadata differs')
    for name,h in r['output_pins'].items():need(wb.digest(path.parent/name)==h,'Seed output changed')
    need((path.parent/'runtime-seed.bin').read_bytes()==binary and (path.parent/'runtime-seed.json').read_bytes()==seed.si.encode_payload(actual),'Seed output not independently reproduced')
    return r,inputs[0]


def checked_consumer(path):
    path=Path(path).resolve();r=ep.read_json(path)
    need(r.get('status')=='PASS_SOURCE_ERA_SEED_BUILDER_PRESTART_BINDING_AND_COMPATIBILITY_NOT_DEPLOYED_OR_FM','Seed-aware complete private controller delivery required')
    for name,h in r['source_pins'].items():need(wb.digest(wb.HERE/name)==h,'Private source-era consumer changed')
    controller=Path(r['controller']);need(wb.digest(controller)==r['controller_sha256'],'Private compiled controller changed')
    build=ep.read_json(wb.HERE/r['build_receipt'])
    need(build['status']=='PRIVATE_SOURCE_ERA_CONTROLLER_COMPILED_NOT_DEPLOYED' and build['source_count']==130,'Full private build receipt required')
    for p,h in build['inputs'].items():need(wb.digest(Path(p))==h,'Consumer compiler/source input changed')
    for name,h in build['outputs'].items():need(wb.digest(controller.parent/name)==h,'Consumer build output changed')
    return r


def prepare(stage,baseline,seed_report,consumer,output):
    stage,baseline,seed_report,consumer,output=map(lambda p:Path(p).resolve(),(stage,baseline,seed_report,consumer,output))
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New review under Workbench/runs required')
    result,copy,profile,b=checked_stage(stage,baseline);seed_state,inputs=checked_seed(seed_report,copy,profile);controller=checked_consumer(consumer)
    pins={str(p):wb.digest(p) for p in (stage/'RESULT.json',stage/'COPY_PROOF.json',baseline/'provenance.json',seed_report,consumer,inputs)}
    original=Path(copy['source']);prior=Path(copy['destination']);target=output/'database'/prior.name
    need(shutil.disk_usage(wb.HERE).free>sum(x['bytes'] for x in copy['output_files'].values())+1024**3,'SI review requires copied database plus1GiB reserve')
    # Keep the original technical C05 copy immutable; SI works on this separate review copy.
    target.mkdir(parents=True,exist_ok=False)
    for name,info in copy['output_files'].items():
        src=prior/name;dst=target/name;dst.parent.mkdir(parents=True,exist_ok=True)
        with src.open('rb') as incoming,dst.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
        need(wb.digest(dst)==info['sha256'],'SI review copy differs')
    files=wb.inventory(target);need(files==copy['output_files'],'Review inventory differs')
    rows,canonical,identity=world_inventory(files)
    with (output/'DATABASE_INPUT.pre-si.json').open('xb') as stream:stream.write(canonical)
    need(wb.digest(output/'DATABASE_INPUT.pre-si.json')==identity,'Canonical pre-SI identity bytes differ')
    need(wb.inventory(original)==copy['source_files'] and wb.inventory(prior)==copy['output_files'] and all(wb.digest(Path(p))==h for p,h in pins.items()),'Inputs changed during SI review copy')
    review=dict(schema=1,status='PREPARED_ISOLATED_SI_REVIEW_NATIVE_IDENTITY_NOT_SI_OR_RUNTIME_ADMITTED',source=str(original),source_files=copy['source_files'],stage=str(stage),baseline_export=str(baseline),database=str(target),pre_si_files=files,
        input_pins=pins,seed_report=str(seed_report),consumer_report=str(consumer),candidate_inputs=str(inputs),structural_profile=str(Path(copy['profile_path']).resolve()),
        source_era=seed_state['source_era'],source_server_sha256=copy['source_files']['server_db.dat']['sha256'],pre_si_server_sha256=files['server_db.dat']['sha256'],pre_si_world_inventory_sha256=identity,world_hash_scheme=WORLD_SCHEME,
        expected_original_binding=seed_state['source_era']['SourceDatabaseSha256'],private_controller_sha256=controller['controller_sha256'],builder_sha256=wb.digest(Path(__file__)),source_writes=0,conversion_ready=False,SI='AWAITING_USER_EDITOR_SAVE_CLOSE',runtime_pair='PENDING',FM='PENDING')
    wb.dump_new(output/'REVIEW.json',review)
    with (output/'SI_REQUEST.txt').open('x',encoding='utf-8') as stream:stream.write('Open this separate database in SI8.0.2, save, close the editor and confirm the exact folder. Do not start FM on it yet.\n'+str(target)+'\nOriginal sources and the earlier C05 copy remain protected. A file timestamp or changed hash alone is not proof of SI save.\n')
    return review


def post_si(review,confirmation,output):
    review,confirmation,output=map(lambda p:Path(p).resolve(),(review,confirmation,output))
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New post-SI report under Workbench/runs required')
    r=ep.read_json(review);need(r.get('status')=='PREPARED_ISOLATED_SI_REVIEW_NATIVE_IDENTITY_NOT_SI_OR_RUNTIME_ADMITTED' and r['builder_sha256']==wb.digest(Path(__file__)),'Current prepared SI review required')
    source,target=Path(r['source']),Path(r['database']);before=wb.inventory(target)
    ack=ep.read_json(confirmation)
    need(set(ack)=={'schema','action','actor','database','confirmed_files','statement'} and type(ack['schema']) is int and ack['schema']==1 and ack['action']=='SI_EDITOR_OPEN_SAVE_CLOSE_CONFIRMED' and ack['actor']=='USER' and Path(ack['database']).resolve()==target and ack['confirmed_files']==before and isinstance(ack['statement'],str) and ack['statement'].strip(),'Actual user-confirmed SI save/close for this exact inventory required; never infer from timestamps')
    for p,h in r['input_pins'].items():need(wb.digest(Path(p))==h,'SI review input changed')
    need(wb.inventory(source)==r['source_files'],'Original source changed')
    if 'si_location_copy'in r:
        import review_location
        review_location.validate(review,r)
    else:need(target.parent==review.parent/'database' and target.name.endswith('EXT'),'Wrong isolated review database')
    expected=set(r['pre_si_files']);need(set(before)==expected,'SI added/removed database inputs; explicit review required')
    props=intake.metadata(target/(target.name+'.xml'));need(props.get('name')==target.name and props.get('required_version')=='8.0.2','Post-SI native metadata differs')
    baseline,_=relations.verify(r['baseline_export']);need(baseline['source']==str(source) and baseline['files']==r['source_files'],'Baseline snapshot differs')
    profile=ep.check(r['structural_profile']);checked_consumer(r['consumer_report'])
    output.mkdir(parents=True,exist_ok=False)
    native_export.export(target,output/'native-readback');new,_=relations.verify(output/'native-readback');compare_exports(baseline,new)
    typed=audit.audit(target,output/'native-readback',profile);typed['profile_sha256']=wb.digest(Path(r['structural_profile']));wb.dump_new(output/'typed-readback.json',typed)
    nation_export.export(target,output/'nation-readback');roles=domestic_refs.inspect(output/'typed-readback.json',output/'nation-readback/RESULT.json',profile);wb.dump_new(output/'domestic-readback.json',roles)
    need(not typed['missing_teams'] and not typed['occupied_stage_conflicts'] and not roles['role_blockers'],'Post-SI competition/TEAM/NATION identities differ')
    need(all(x['action']=='REUSE_EXACT' for x in typed['stage_label_actions']) and all(x['action']=='REUSE_EXACT' for lang in typed['languages'] for x in lang['competition_name_changes']),'Post-SI labels differ')
    need(wb.inventory(target)==before and wb.inventory(source)==r['source_files'],'Input changed during post-SI readback')
    rows,canonical,world=world_inventory(before)
    with (output/'DATABASE_INPUT.json').open('xb') as stream:stream.write(canonical)
    final=dict(schema=1,status='PASS_USER_DECLARED_SI_AND_NATIVE_IDENTITY_BRIDGE_NOT_RUNTIME_OR_CATALOG_ADMITTED',review=str(review),review_sha256=wb.digest(review),confirmation_sha256=wb.digest(confirmation),si_evidence='User declaration bound to exact files plus separate complete native readback;editor internals not observed',original_source=str(source),original_source_files=r['source_files'],source_era=r['source_era'],source_server_sha256=r['source_server_sha256'],database=str(target),post_si_files=before,post_si_server_sha256=before['server_db.dat']['sha256'],world_inventory_sha256=world,world_hash_scheme=WORLD_SCHEME,
        deployment_fields={'Annual.SourceEraDatabaseSha256':r['source_server_sha256'],'DatabaseSourceSha256':world},catalog_file_pins=[dict(Path=name,Sha256=v['sha256']) for name,v in sorted(before.items())],protected_csv_equal=sorted(CSV),
        post_si_native_provenance_sha256=wb.digest(output/'native-readback/provenance.json'),typed_readback_sha256=wb.digest(output/'typed-readback.json'),domestic_readback_sha256=wb.digest(output/'domestic-readback.json'),builder_sha256=wb.digest(Path(__file__)),
        source_writes=0,game_started=False,runtime_pair='PENDING',catalog_admitted=False,conversion_ready=False,pending=['Final portable database metadata then rebuild exact identity/catalog pins','Native/controller/policy pair proof and exact new target revision','TEAM01/foreign sporting facts/retention and actual FM tests'])
    wb.dump_new(output/'RESULT.json',final);return final


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare')
    for name in ('stage','baseline','seed-report','consumer','output'):a.add_argument('--'+name,required=True)
    a=sub.add_parser('post-si')
    for name in ('review','confirmation','output'):a.add_argument('--'+name,required=True)
    a=p.parse_args()
    r=prepare(a.stage,a.baseline,a.seed_report,a.consumer,a.output) if a.command=='prepare' else post_si(a.review,a.confirmation,a.output)
    print(json.dumps(dict(status=r['status'],database=r['database'],conversion_ready=False)))
