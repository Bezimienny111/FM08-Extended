"""Read-only source-local country/competition references; no sporting changes."""
import argparse
import json
from pathlib import Path
import struct
import conversion_audit
import conversion_plan
import ext_profile
import nation_export
import workbench as wb


def comp_country(raw,nations):
    if len(raw)!=54:raise ValueError('Typed CLIENT COMP54 record required')
    index=struct.unpack_from('<i',raw,24)[0]
    if index==-1:return None
    if index not in nations:raise ValueError('COMP country index is not a typed NATION reference')
    return nations[index]['Uid']


def inspect(audit_path,nation_path,profile):
    typed=conversion_plan.verified_audit(audit_path,profile);nation=ext_profile.read_json(nation_path)
    source=Path(typed['source'])
    if nation['source']!=typed['source'] or nation['source_files']!=typed['source_files'] or nation.get('native_writes')!=0:raise ValueError('NATION report belongs to another source')
    if nation_export.verify_rows(nation['rows'],source)!=nation['rows']:raise ValueError('NATION readback differs')
    nations={r['Index']:r for r in nation['rows']};nation_uids={r['Uid'] for r in nation['rows']}
    registry_path=Path(profile['active_artifacts']['Annual:CountryRegistry']['source_path'])
    if wb.digest(registry_path)!=profile['active_artifacts']['Annual:CountryRegistry']['sha256']:raise ValueError('Country registry changed')
    registry=ext_profile.read_json(registry_path)
    schema=conversion_audit.load_pure(conversion_audit.COMP_SCHEMA,'domestic_comp_reader')
    client=conversion_audit.native_body(source/'client_db.dat')
    comps={r['uid']:r for r in schema.find_client_comp_table(client,typed['native_comp']['count'])['records']}
    roles=[]
    for country in registry['Rows']:
        uid=country['NationUid']
        if uid not in nation_uids:raise ValueError('Reviewed association missing native NATION UID')
        for role in ('LeagueUid','MainCupUid','LeagueCupUid'):
            comp_uid=country.get(role)
            if not comp_uid:continue
            actual=comp_country(comps[comp_uid]['raw'],nations) if comp_uid in comps else None
            roles.append(dict(nation_uid=uid,role=role,comp_uid=comp_uid,present=comp_uid in comps,
                              actual_nation_uid=actual,status='MATCH_REVIEWED_SOURCE_ROLE' if actual==uid else 'BLOCK_MISSING_OR_DIFFERENT_DOMESTIC_RELATION'))
    clubs=[]
    for row in typed['required_teams']:
        if row['status'].startswith('MISSING'):clubs.append(dict(team_uid=row['uid'],status='MISSING_TEAM'));continue
        if row['country_index'] not in nations:raise ValueError('Required TEAM FAMILY country is not a native NATION index')
        clubs.append(dict(team_uid=row['uid'],family_uid=row['family_uid'],nation_uid=nations[row['country_index']]['Uid'],
                          nation_index=row['country_index'],status='TYPED_FAMILY_COUNTRY_REFERENCE_ONLY_NOT_UEFA_ELIGIBILITY'))
    if wb.inventory(source)!=typed['source_files']:raise ValueError('Source changed during domestic inspection')
    return dict(schema=1,status='PASS_READ_ONLY_NATIVE_NATION_AND_DOMESTIC_REF_REPORT_NOT_CONVERSION',source=str(source),
                source_files=typed['source_files'],nation_count=len(nations),association_count=len(registry['Rows']),roles=roles,teams=clubs,
                role_blockers=[r for r in roles if r['status'].startswith('BLOCK')],
                field_evidence='CLIENT COMP+24 INT32 local NATION index; unique candidate matching all71 reviewed roles on X54 pair, SERVER mirror exact. Not an FM runtime or arbitrary format proof.',
                field_candidate_proof='runs/COMP_COUNTRY_OFFSET_CANDIDATES_20261130.json',
                inputs={str(Path(p).resolve()):wb.digest(Path(p)) for p in (audit_path,nation_path,registry_path)},
                native_writes=0,game_accessed=False,conversion_ready=False,
                pending=['Foreign era/identity and imported-club senior/association eligibility; raw country does not decide Welsh/Monaco/Liechtenstein exceptions',
                         'Registry country roles outside these primary71, native group activation and startup/rollover dependency completeness',
                         'Copy-only transformation, SI, new catalog/package and FM acceptance'])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--audit',required=True);p.add_argument('--nations',required=True);p.add_argument('--profile',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    profile=ext_profile.check(a.profile);r=inspect(a.audit,a.nations,profile);output=Path(a.output).resolve();source=Path(r['source'])
    if output==source or source in output.parents:raise ValueError('Report must stay outside database source')
    r['builder_sha256']=wb.digest(Path(__file__));wb.dump_new(output,r)
    print(json.dumps(dict(status=r['status'],nations=r['nation_count'],roles=len(r['roles']),role_blockers=len(r['role_blockers']),teams=len(r['teams']),conversion_ready=False)))
