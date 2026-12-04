"""Create a technical EXT copy in Workbench/runs; never writes game database folders."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import xml.etree.ElementTree as ET
import conversion_probe
import database_inspect
import ext_profile
import workbench as wb

CHANGED={'client_db.dat','server_db.dat','lang_db.dat'}
SOURCE_REPORTS={'manifest.json','SHA256SUMS.txt','SPONSOR_DATE_CORRECTION_REPORT.json'}


def metadata(raw,new_name):
    if len(raw)>1048576 or b'<!DOCTYPE' in raw.replace(b'\0',b'').upper() or b'<!ENTITY' in raw.replace(b'\0',b'').upper():raise ValueError('Unsupported SI metadata')
    root=ET.fromstring(raw)
    if root.tag!='properties':raise ValueError('Expected SI properties')
    nodes=root.findall("string[@id='name']")
    if len(nodes)!=1:raise ValueError('Exactly one native database display name required')
    nodes[0].set('value',new_name);nodes[0].text=None
    return ET.tostring(root,encoding='utf-8',xml_declaration=True)


def validate_registry(registry_path,source,files):
    registry=ext_profile.read_json(registry_path)
    if registry.get('schema')!=1 or registry.get('evidence_sha256')!=wb.digest(wb.ROOT/wb.EVIDENCE):raise ValueError('Current registered source evidence required')
    matches=[r for r in registry['sources'] if Path(r['path']).resolve()==source]
    if len(matches)!=1:raise ValueError('Exactly one registered own source required')
    row=matches[0]
    if row.get('variant')!='CLASSIC':raise ValueError('Technical conversion starts from own CLASSIC; existing EXT is not converted again')
    if row.get('source_status')!='MATCHES_POST_SI_SERVER_EVIDENCE' or row.get('lineage')!='FM08dev_TEST_X' or row.get('files')!=files:raise ValueError('Registered CLASSIC source snapshot changed')
    return row


def target_for(relative,source_name):
    return '_workbench_source_provenance/'+relative if relative in SOURCE_REPORTS or relative==source_name+'.xml' else relative


def write_copy(source,destination,buffers,proof,registry_path):
    source,destination=Path(source).resolve(),Path(destination).resolve();runs=(wb.HERE/'runs').resolve()
    if runs not in destination.parents or destination.exists() or source==destination or source in destination.parents:raise ValueError('New technical database directory under Workbench/runs required')
    if not destination.name.endswith('EXT'):raise ValueError('Technical EXT identity must be explicit in folder/metadata')
    if set(buffers)!=CHANGED or any(not isinstance(v,bytes) for v in buffers.values()):raise ValueError('Exactly three transformed byte buffers required')
    if proof.get('native_files_written')!=0 or proof.get('status')!='PASS_NATIVE_LANG_IN_MEMORY_TRANSFORMS_INVERSE_NOT_DATABASE_COPY' or proof['source']!=str(source):raise ValueError('Exact memory-transform proof required')
    if any(not row.get('inverse_expanded_exact') or not row.get('reviewed_new_records_exact') for row in proof['native']['files'].values()) or len(proof['language']['languages'])!=20 or any(not row.get('inverse_expanded_exact') or not row.get('reviewed_alias_payload_and_flags_exact') for row in proof['language']['languages']):raise ValueError('Full native/language inverse and new-payload proof required')
    files=proof['source_files'];registered=validate_registry(registry_path,source,files)
    if wb.inventory(source)!=files:raise ValueError('Source changed before copy')
    if source.name+'.xml' not in files:raise ValueError('Matching native source XML required')
    for name,data in buffers.items():
        expected=proof['language']['compressed_sha256'] if name=='lang_db.dat' else proof['native']['files'][name]['compressed_sha256']
        if hashlib.sha256(data).hexdigest()!=expected:raise ValueError('Prepared buffer differs from its inverse proof')
    xml=metadata((source/(source.name+'.xml')).read_bytes(),destination.name)
    mappings={name:target_for(name,source.name) for name in files if name not in CHANGED}
    if len(set(mappings.values()))!=len(mappings) or any(Path(p).is_absolute() or '..' in Path(p).parts for p in mappings.values()):raise ValueError('Unsafe/colliding source output paths')
    if set(mappings.values())&{destination.name+'.xml','manifest.json','SHA256SUMS.txt','WORKBENCH_TECHNICAL_FIXTURE.json'}:raise ValueError('Source file collides with candidate metadata')
    destination.mkdir(parents=True,exist_ok=False)
    for name,relative in mappings.items():
        target=destination/relative;target.parent.mkdir(parents=True,exist_ok=True)
        if target.exists():raise ValueError('Copy target already exists')
        with (source/name).open('rb') as incoming,target.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
        if wb.digest(target)!=files[name]['sha256']:raise ValueError('Copied source file readback differs')
    for name,data in buffers.items():
        with (destination/name).open('xb') as stream:stream.write(data)
        if wb.digest(destination/name)!=hashlib.sha256(data).hexdigest():raise ValueError('Transformed file readback differs')
    with (destination/(destination.name+'.xml')).open('xb') as stream:stream.write(xml)
    original=database_inspect.metadata(source/(source.name+'.xml'));new=database_inspect.metadata(destination/(destination.name+'.xml'))
    if dict(original,name=destination.name)!=new:raise ValueError('Unrelated SI metadata changed')
    manifest=dict(Name=destination.name,Database=destination.name,Variant='EXT',RequiresModernUefaModule=True,
                  Status='TECHNICAL_CONVERSION_FIXTURE_NOT_FOR_GAME_OR_RELEASE',Source=str(source),SourcePins=files,
                  TargetProfileId=proof['profile_id'],
                  SiVerified=False,RuntimeVerified=False,CompatibilityCatalogFinalized=False,
                  OriginalRootMetadata='Preserved under _workbench_source_provenance; historical source reports are not this candidate acceptance')
    wb.dump_new(destination/'manifest.json',manifest)
    wb.dump_new(destination/'WORKBENCH_TECHNICAL_FIXTURE.json',dict(schema=1,purpose='NOT_FOR_GAME_OR_RELEASE',scope='COMP/STAGE_NAME/LANG only; source PEOPLE/history/club data preserved',SI='PENDING',FM='PENDING'))
    sums=wb.inventory(destination)
    with (destination/'SHA256SUMS.txt').open('x',encoding='utf-8') as stream:
        for name,value in sums.items():stream.write(value['sha256']+'  '+name+'\n')
    if wb.inventory(source)!=files:raise ValueError('Source changed during copy')
    return dict(schema=1,status='TECHNICAL_EXT_COPY_WRITTEN_NATIVE_READBACK_PENDING',source=str(source),destination=str(destination),
                source_files=files,output_files=wb.inventory(destination),copied_source_mapping=mappings,
                changed_dat_hashes={name:wb.digest(destination/name) for name in sorted(CHANGED)},
                source_registry_sha256=wb.digest(Path(registry_path)),source_evidence_scope=registered['evidence_scope'],
                metadata_changed_only='name',SI='PENDING',FM='PENDING',conversion_ready=False)


def stage(plan,profile,registry,output):
    output=Path(output).resolve();runs=(wb.HERE/'runs').resolve()
    if runs not in output.parents or output.exists():raise ValueError('New stage run under Workbench/runs required')
    plan_data=ext_profile.read_json(plan);source=Path(plan_data['source']).resolve()
    validate_registry(registry,source,wb.inventory(source))
    # All heavy transformation/collision checks finish before any candidate folder is created.
    proof,buffers=conversion_probe.prepare(plan,profile,output/'MEMORY_PROOF.json')
    output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'MEMORY_PROOF.json',proof)
    try:
        result=write_copy(source,output/'WorkbenchConvertedEXT',buffers,proof,registry)
        result.update(memory_proof_sha256=wb.digest(output/'MEMORY_PROOF.json'),builder_sha256=wb.digest(Path(__file__)),profile_path=str(Path(profile).resolve()))
        wb.dump_new(output/'COPY_PROOF.json',result);return result
    except Exception as error:
        wb.dump_new(output/'FAILED_STAGE_NOT_ADMITTED.json',dict(status='FAILED_STAGE_NOT_ADMITTED',error=str(error),source=str(source),candidate_preserved=True))
        raise


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--plan',required=True);p.add_argument('--profile',required=True);p.add_argument('--source-registry',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=stage(a.plan,a.profile,a.source_registry,a.output);print(json.dumps(dict(status=r['status'],destination=r['destination'],conversion_ready=False)))
