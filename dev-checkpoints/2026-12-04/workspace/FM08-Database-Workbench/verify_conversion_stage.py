"""Independent native readback of technical conversion copies, never starts FM."""
import argparse
import json
from pathlib import Path
import conversion_audit
import database_inspect
import domestic_refs
import ext_profile
import nation_export
import native_export
import relation_snapshot
import workbench as wb


def verify(run,baseline_export):
    run,baseline_export=Path(run).resolve(),Path(baseline_export).resolve()
    if (wb.HERE/'runs').resolve() not in run.parents:raise ValueError('Owned technical stage run required')
    copy=ext_profile.read_json(run/'COPY_PROOF.json');source=Path(copy['source']);destination=Path(copy['destination'])
    if destination.parent!=run or copy['status']!='TECHNICAL_EXT_COPY_WRITTEN_NATIVE_READBACK_PENDING':raise ValueError('Unsupported stage copy proof')
    if wb.inventory(source)!=copy['source_files'] or wb.inventory(destination)!=copy['output_files']:raise ValueError('Source or technical copy changed')
    marker=ext_profile.read_json(destination/'WORKBENCH_TECHNICAL_FIXTURE.json');manifest=ext_profile.read_json(destination/'manifest.json')
    if marker['purpose']!='NOT_FOR_GAME_OR_RELEASE' or manifest['Variant']!='EXT' or manifest['RequiresModernUefaModule'] is not True:raise ValueError('Technical EXT identity missing')
    if manifest['CompatibilityCatalogFinalized'] or manifest['RuntimeVerified'] or manifest['SiVerified']:raise ValueError('Technical copy must not claim SI/runtime/catalog acceptance')
    original=database_inspect.metadata(source/(source.name+'.xml'));actual=database_inspect.metadata(destination/(destination.name+'.xml'))
    if dict(original,name=destination.name)!=actual:raise ValueError('Unrelated native metadata changed')
    for name,relative in copy['copied_source_mapping'].items():
        if wb.digest(destination/relative)!=copy['source_files'][name]['sha256']:raise ValueError('Copied source/provenance differs')
    for name,digest in copy['changed_dat_hashes'].items():
        if wb.digest(destination/name)!=digest:raise ValueError('Written transform bytes differ')
    memory=ext_profile.read_json(run/'MEMORY_PROOF.json')
    if wb.digest(run/'MEMORY_PROOF.json')!=copy['memory_proof_sha256']:raise ValueError('Memory inverse proof changed')
    for name,digest in copy['changed_dat_hashes'].items():
        expected=memory['language']['compressed_sha256'] if name=='lang_db.dat' else memory['native']['files'][name]['compressed_sha256']
        if digest!=expected:raise ValueError('Actual written file not bound to full inverse')
    baseline,_=relation_snapshot.verify(baseline_export)
    if Path(baseline['source']).resolve()!=source or baseline['files']!=copy['source_files']:raise ValueError('Independent baseline export belongs to another source')
    readback=run/'native-readback';native_export.export(destination,readback)
    new,_=relation_snapshot.verify(readback)
    csv=sorted(name for name in baseline['exports'] if name.endswith('.csv'))
    differences=[name for name in csv if name not in new['exports'] or new['exports'][name]!=baseline['exports'][name]]
    if differences:raise ValueError('Independent whole native CSV differs: '+', '.join(differences))
    profile=ext_profile.check(copy['profile_path'])
    if manifest['TargetProfileId']!=profile['profile_id']:raise ValueError('Candidate target profile differs')
    typed=conversion_audit.audit(destination,readback,profile);typed['profile_sha256']=wb.digest(Path(copy['profile_path']))
    wb.dump_new(run/'typed-readback.json',typed)
    nations=nation_export.export(destination,run/'nation-readback')
    refs=domestic_refs.inspect(run/'typed-readback.json',run/'nation-readback/RESULT.json',profile)
    wb.dump_new(run/'domestic-readback.json',refs)
    if typed['missing_teams'] or typed['occupied_stage_conflicts'] or refs['role_blockers']:raise ValueError('Required conversion identities or domestic references differ')
    if any(r['action']!='REUSE_EXACT' for r in typed['stage_label_actions']) or any(r['action']!='REUSE_EXACT' for lang in typed['languages'] for r in lang['competition_name_changes']):raise ValueError('Written alias/competition names do not match target')
    if wb.inventory(source)!=copy['source_files'] or wb.inventory(destination)!=copy['output_files']:raise ValueError('Source/candidate changed during readback')
    result=dict(schema=1,status='PASS_NATIVE_TECHNICAL_CONVERSION_COPY_INDEPENDENT_READBACK_NOT_SI_OR_FM',source=str(source),destination=str(destination),
                copy_proof_sha256=wb.digest(run/'COPY_PROOF.json'),native_export_provenance_sha256=wb.digest(readback/'provenance.json'),
                typed_readback_sha256=wb.digest(run/'typed-readback.json'),domestic_readback_sha256=wb.digest(run/'domestic-readback.json'),
                all_source_csv_equal=csv,native_competitions=typed['native_comp']['count'],stage_names=typed['stage_tables']['client']['count'],
                languages=len(typed['languages']),required_teams=len(typed['required_teams']),native_nations=len(nations['rows']),domestic_roles=len(refs['roles']),
                people_byte_exact=wb.digest(destination/'people_db.dat')==copy['source_files']['people_db.dat']['sha256'],
                transformed_native_dat_files=3,copied_other_native_dat_files=7,protected_source_writes=0,game_accessed=False,conversion_ready=False,SI='PENDING',FM='PENDING',
                scope='Current own CLASSIC to technical EXT only; no foreign sporting inputs, catalog/deployment or release admission')
    wb.dump_new(run/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',required=True);p.add_argument('--baseline-export',required=True);a=p.parse_args()
    r=verify(a.run,a.baseline_export);print(json.dumps(r,indent=2))
