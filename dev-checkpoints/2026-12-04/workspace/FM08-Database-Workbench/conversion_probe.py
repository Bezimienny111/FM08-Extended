"""Read-only in-memory transformation/inverse probe; writes JSON proof only."""
import argparse
import json
from pathlib import Path
import time
import conversion_audit as audit
import conversion_language
import conversion_native
import ext_profile
import workbench as wb


def prepare(plan_path,profile_path,output):
    plan_path,profile_path,output=Path(plan_path).resolve(),Path(profile_path).resolve(),Path(output).resolve()
    plan=ext_profile.read_json(plan_path);profile=ext_profile.check(profile_path)
    if plan.get('status')!='READ_ONLY_C03_REQUIREMENT_PLAN_NOT_APPLY_AUTHORIZATION' or plan.get('blocking_collisions')!=0 or plan['profile_id']!=profile['profile_id']:raise ValueError('Nonconflicting exact requirement plan required')
    for path,value in plan['input_pins'].items():
        if wb.digest(Path(path))!=value:raise ValueError('Requirement plan input changed')
    if plan['input_pins'].get(str(profile_path))!=wb.digest(profile_path):raise ValueError('Probe profile is not the planned profile')
    if wb.digest(wb.HERE/'config/conversion_era_policy.json')!=plan['foreign_era_policy_sha256']:raise ValueError('Source-era policy changed')
    source,reference=Path(plan['source']),Path(plan['reference'])
    if any(output==p or p in output.parents for p in (source,reference)):raise ValueError('JSON proof must stay outside sources')
    audits=[ext_profile.read_json(path) for path in plan['input_pins'] if ext_profile.read_json(path).get('status')=='PASS_TYPED_READ_ONLY_AUDIT_CONVERSION_NOT_ADMITTED']
    if len(audits)!=2:raise ValueError('Both planned typed audits required')
    by_source={r['source']:r for r in audits};a,b=by_source[str(source)],by_source[str(reference)]
    for p,r in ((source,a),(reference,b)):
        if wb.inventory(p)!=r['source_files']:raise ValueError('Source inventory differs from typed audit')
    names=('client_db.dat','server_db.dat');raw={k:(source/k).read_bytes() for k in names};ref={k:(reference/k).read_bytes() for k in names}
    started=time.perf_counter();buffers,native=conversion_native.transform(raw,a['native_comp']['count'],ref,b['native_comp']['count']);native_seconds=time.perf_counter()-started
    comp,_=conversion_native.helpers();ct=comp.find_client_comp_table(conversion_native.body(raw['client_db.dat']),a['native_comp']['count']);rt=comp.find_client_comp_table(conversion_native.body(ref['client_db.dat']),b['native_comp']['count'])
    started=time.perf_counter();lang,lang_proof=conversion_language.transform((source/'lang_db.dat').read_bytes(),{r['uid'] for r in ct['records']},(reference/'lang_db.dat').read_bytes(),{r['uid'] for r in rt['records']});language_seconds=time.perf_counter()-started
    for p,r in ((source,a),(reference,b)):
        if wb.inventory(p)!=r['source_files']:raise ValueError('Protected source changed during probe')
    result=dict(schema=1,status='PASS_NATIVE_LANG_IN_MEMORY_TRANSFORMS_INVERSE_NOT_DATABASE_COPY',profile_id=profile['profile_id'],source=str(source),reference=str(reference),
                plan_sha256=wb.digest(plan_path),profile_sha256=wb.digest(profile_path),source_files=a['source_files'],reference_files=b['source_files'],
                native=native,language=lang_proof,timing_seconds=dict(native=native_seconds,language=language_seconds),
                language_memory_policy='ONE_SOURCE_REFERENCE_LANGUAGE_PAIR_AT_A_TIME;ONLY_COMPRESSED_OUTPUT_BLOCKS_RETAINED',
                reference_comparison='New Conference/alias payloads exact; whole reference equality separately reported, not presumed for independent sources. Complete SOURCE-byte inverse is mandatory.',
                source_components={str(p.relative_to(wb.ROOT)):wb.digest(p) for p in [Path(__file__),Path(conversion_native.__file__),Path(conversion_language.__file__),conversion_native.ROUND_SOURCE,conversion_language.NAME_SOURCE,audit.COMP_SCHEMA,audit.READERS,wb.ROOT/'FM08-Database-Tools/scratch/analyze_stadium_creation_b1_20261108.py']},
                native_files_written=0,conversion_ready=False,game_accessed=False,
                pending=['Copy-only whole DB finalization and independent typed readback','Source-era sporting inputs for foreign conversion','SI/new catalog/package/FM gates'])
    return result,dict(buffers,**{'lang_db.dat':lang})


def probe(plan_path,profile_path,output):
    result,_=prepare(plan_path,profile_path,output)
    wb.dump_new(Path(output),result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--plan',required=True);p.add_argument('--profile',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=probe(a.plan,a.profile,a.output);print(json.dumps(dict(status=r['status'],languages=len(r['language']['languages']),native_files_written=0,timing_seconds=r['timing_seconds'],conversion_ready=False)))
