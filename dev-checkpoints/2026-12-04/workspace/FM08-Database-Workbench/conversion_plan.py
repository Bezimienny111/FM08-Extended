"""Read-only conversion requirements and collision decisions; no database writer."""
import argparse
import json
from pathlib import Path
import conversion_audit as audit
import ext_profile
import workbench as wb


def compare(source,reference,profile):
    req=profile['data_requirements']
    era_policy_path=wb.HERE/'config/conversion_era_policy.json'
    era=ext_profile.read_json(era_policy_path)
    if era.get('schema')!=1 or era.get('foreign_era')!='PRESERVE_SOURCE_ERA_AND_CLUB_IDENTITIES' or era.get('automatic_current_uefa_cohort_import') is not False:raise ValueError('Explicit approved foreign source-era policy required')
    if any(r.get('profile_id')!=profile['profile_id'] or r.get('status')!='PASS_TYPED_READ_ONLY_AUDIT_CONVERSION_NOT_ADMITTED' for r in (source,reference)):raise ValueError('Matching typed audits required')
    if reference['source']!=profile['reference_ext'] or reference['missing_teams'] or reference['occupied_stage_conflicts']:raise ValueError('Incomplete or wrong EXT reference audit')
    if any(r['action']!='REUSE_EXACT' for r in reference['stage_label_actions']):raise ValueError('Reference presentation labels differ from exact target')
    if any(r['action']!='REUSE_EXACT' for l in reference['languages'] for r in l['competition_name_changes']):raise ValueError('Reference competition labels differ from target')
    rows=[];src={r['uid']:r for r in source['competitions']};ref={r['uid']:r for r in reference['competitions']}
    for uid in req['comp_uids']+[req['preserve_supercup_uid'],req['preserve_inactive_intertoto_uid']]:
        if uid not in src or uid not in ref or not ref[uid]['present']:raise ValueError('Incomplete COMP audit requirements')
        if uid==99000001:
            action='ADD_RESERVED_PROJECT_COMP' if not src[uid]['present'] else 'REUSE_EXACT_REFERENCE_COMP' if src[uid]['native_record_sha256']==ref[uid]['native_record_sha256'] and src[uid]['names']==ref[uid]['names'] else 'BLOCK_OCCUPIED_PROJECT_COMP_UID'
        else:action='PRESERVE_NATIVE_COMP_UID_AND_HISTORY' if src[uid]['present'] else 'BLOCK_MISSING_NATIVE_COMP_FOUNDATION'
        rows.append(dict(namespace='COMP',uid=uid,action=action,source=src[uid],reference=ref[uid],remapping='Requires a new reviewed native/managed/XML/input target; never allocate another UID silently'))
    for uid in sorted(set(src)-set(req['comp_uids'])-{req['preserve_supercup_uid'],req['preserve_inactive_intertoto_uid']}):
        rows.append(dict(namespace='DOMESTIC_COMP',uid=uid,action='PRESERVE_SOURCE_LOCAL_INDEX_RESOLVE_BY_UID' if src[uid]['present'] else 'BLOCK_MISSING_INPUT_DOMESTIC_COMP'))
    for uid in range(186,200):
        items=[r for r in source['stage_label_actions'] if r['uid']==uid]
        if len(items)!=20:raise ValueError('Incomplete presentation label audit')
        actions={r['action'] for r in items}
        action='ADD_RESERVED_PRESENTATION_UID' if actions=={'ADD_MISSING_TYPED_UID'} else 'REUSE_EXACT_PRESENTATION_UID' if actions=={'REUSE_EXACT'} else 'BLOCK_OCCUPIED_PRESENTATION_UID'
        rows.append(dict(namespace='STAGE_NAME',uid=uid,action=action,sporting_xml='KEEP_ORIGINAL_NATIVE_STAGE_NAME_UIDS'))
    reference_teams={r['uid']:r for r in reference['required_teams']}
    for team in source['required_teams']:
        expected=reference_teams[team['uid']]
        fields=('uid','family_uid','english_names','embedded_full_name','embedded_short_name')
        match=not team['status'].startswith('MISSING') and all(team.get(k)==expected.get(k) for k in fields)
        rows.append(dict(namespace='TEAM',uid=team['uid'],action='MATCH_REFERENCE_IDENTITY_CANDIDATE_REQUIRES_ERA_POLICY' if match else 'BLOCK_MISSING_OR_DIFFERENT_TEAM_IDENTITY',
                         source_identity=team,reference_identity=expected,source_indices_are_not_portable=True))
    for country in source['associations']:
        rows.append(dict(namespace='NATION',uid=country['uid'],action='NATIVE_RELATION_PROOF_PENDING' if country['present_in_language_table'] else 'BLOCK_MISSING_ASSOCIATION_LANGUAGE_UID'))
    blocked=[r for r in rows if r['action'].startswith('BLOCK')]
    return dict(schema=1,status='READ_ONLY_C03_REQUIREMENT_PLAN_NOT_APPLY_AUTHORIZATION',profile_id=profile['profile_id'],source=source['source'],reference=reference['source'],
                requirements=rows,blocking_collisions=len(blocked),conversion_ready=False,native_writes=0,
                foreign_era_policy=era,foreign_era_policy_sha256=wb.digest(era_policy_path),
                foreign_initial_inputs='REQUIRES_SOURCE_ERA_DATA_AND_NEW_REVIEWED_TARGET_INPUT_REVISION;CURRENT_X54_COHORT_IS_NOT_A_FOREIGN_DEFAULT',
                required_next_gates=['C04 explicit source era and two initial seasons; equal UID/name is not user-approved foreign club equivalence',
                                     'Typed native NATION and source-local domestic relation validation',
                                     'C05 copy-only COMP/LANG/STAGE transformations and inverse protected-field validation',
                                     'C06 SI save, rebuilt inventory/catalog/deployment and own portable runtime proof',
                                     'FM new-career/small-database/save/load/qualifying/next-season acceptance'],
                policy='Never rewrite an occupied conflicting UID or source-local index; preserve native histories and original sporting XML IDs')


def verified_audit(path,profile):
    expected=ext_profile.read_json(path)
    actual=audit.audit(expected['source'],expected['relation_export'],profile)
    actual['profile_sha256']=expected['profile_sha256']
    if actual!=expected:raise ValueError('Typed audit changed; create a new audit version')
    return actual


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source-audit',required=True);p.add_argument('--reference-audit',required=True);p.add_argument('--profile',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();profile=ext_profile.check(a.profile)
    for path in (a.source_audit,a.reference_audit):
        if ext_profile.read_json(path)['profile_sha256']!=wb.digest(Path(a.profile)):raise ValueError('Audit belongs to another target profile')
    source=verified_audit(a.source_audit,profile);reference=verified_audit(a.reference_audit,profile)
    output=Path(a.output).resolve()
    if any(output==Path(r['source']) or Path(r['source']) in output.parents for r in (source,reference)):raise ValueError('Plan must stay outside sources')
    result=compare(source,reference,profile);result['input_pins']={str(Path(path).resolve()):wb.digest(Path(path)) for path in (a.source_audit,a.reference_audit,a.profile)}
    result['planner_sha256']=wb.digest(Path(__file__));wb.dump_new(output,result)
    print(json.dumps(dict(status=result['status'],requirements=len(result['requirements']),blocking_collisions=result['blocking_collisions'],conversion_ready=False)))


if __name__=='__main__':main()
