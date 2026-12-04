"""Read-only typed UID audit for an exact EXT target; never admits conversion."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import sys
import zlib
import database_inspect as intake
import ext_profile
import relation_snapshot as relations
import workbench as wb

READERS=wb.ROOT/'FM08-Database-Tools/native_data_readers.py'
COMP_SCHEMA=wb.ROOT/'FM08-Database-Tools/scratch/pol3_comp_schema_r8_20261107.py'


def load_pure(path,name):
    spec=importlib.util.spec_from_file_location(name,path)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    return module


def expand(data,limit):
    d=zlib.decompressobj();body=d.decompress(data,limit+1)
    if len(body)>limit or not d.eof or d.unused_data or d.unconsumed_tail:raise ValueError('Compression boundary or expanded size differs')
    return body


def native_body(path):
    raw=Path(path).read_bytes()
    if raw[:9]!=intake.HEADER_802:raise ValueError('FM08 8.0.2 native header required')
    return expand(raw[9:],512*1024*1024)


def language_blocks(raw):
    if raw[:9]!=intake.HEADER_802 or len(raw)<170 or raw[9]!=20:raise ValueError('Reviewed twenty-language archive required')
    entries=[struct.unpack_from('<II',raw,10+i*8) for i in range(20)]
    offsets=[r[1] for r in entries]
    if len({r[0] for r in entries})!=20 or offsets[0]!=161 or offsets!=sorted(set(offsets)) or offsets[-1]+9>=len(raw):raise ValueError('Language archive index differs')
    for i,(language,offset) in enumerate(entries):
        end=9+entries[i+1][1] if i+1<len(entries) else len(raw)
        yield language,expand(raw[9+offset:end],64*1024*1024)


def stage_table(data,uids):
    if not uids or len(uids)!=len(set(uids)) or any(type(uid)!=int or uid<=0 for uid in uids):raise ValueError('Invalid typed STAGE_NAME identities')
    needle=struct.pack('<i',len(uids));at=-1;matches=[]
    while True:
        at=data.find(needle,at+1)
        if at<0:break
        end=at+4+len(uids)*9
        if end<=len(data) and all(struct.unpack_from('<Bii',data,at+4+i*9)==(0,i,uid) for i,uid in enumerate(uids)):matches.append(at)
    if len(matches)!=1:raise ValueError('Missing/ambiguous typed STAGE_NAME table')
    at=matches[0];end=at+4+len(uids)*9
    return dict(count=len(uids),count_offset=at,end=end,records_sha256=hashlib.sha256(data[at+4:end]).hexdigest())


def label_action(uid,actual,expected):
    if actual is None:return dict(uid=uid,action='ADD_MISSING_TYPED_UID',expected=expected)
    return dict(uid=uid,action='REUSE_EXACT' if actual==expected else 'BLOCK_OCCUPIED_UID_DIFFERENT_LABEL',actual=actual,expected=expected)


def team_records(rows,families,names,required):
    by_uid={};indices=set()
    for row in rows:
        uid,index=int(row['TeamUID']),int(row['TeamIndex'])
        if uid in by_uid or index in indices:raise ValueError('Duplicate TEAM UID/index in bound export')
        indices.add(index);by_uid[uid]=row
    result=[]
    for uid in sorted(required):
        row=by_uid.get(uid)
        if row is None:result.append(dict(uid=uid,status='MISSING_TEAM_REQUIRES_IDENTITY_DECISION'));continue
        family_index=int(row['FamilyReference'])
        if not 0<=family_index<len(families):raise ValueError('Required TEAM has unresolved FAMILY reference')
        family=families[family_index];name=names[family['uid']]
        result.append(dict(uid=uid,status='PRESENT_TYPED_TEAM_FAMILY_IDENTITY_CANDIDATE',team_index=int(row['TeamIndex']),
                           family_uid=family['uid'],family_index=family_index,country_index=family['country_index'],
                           english_names=name['names'],embedded_full_name=family['embedded_full_name'],
                           embedded_short_name=family['embedded_short_name'],
                           current_division_index=int(row['CurrentDivisionIndex'])))
    return result


def audit(source,relation_export,profile):
    source,relation_export=Path(source).resolve(),Path(relation_export).resolve()
    before=wb.inventory(source);proof,_=relations.verify(relation_export)
    if Path(proof['source']).resolve()!=source or proof['files']!=before:raise ValueError('Relation export is not bound to this exact source snapshot')
    readers=load_pure(READERS,'workbench_native_names');comp=load_pure(COMP_SCHEMA,'workbench_comp_schema')
    req=profile['data_requirements'];raw=(source/'lang_db.dat').read_bytes()
    language_reports=[];english=None;canonical=None;labels=[]
    for language,data in language_blocks(raw):
        tables,tail=readers.language_tables(data)
        identity={key:[r['uid'] for r in tables[key]] for key in ('club','comp','stage_name','nation')}
        if canonical is None:canonical=identity
        elif identity!=canonical:raise ValueError('Typed identities/order differ between language blocks')
        stage_names={r['uid']:r['names'] for r in tables['stage_name']}
        expected_language='NAMES_PL' if language==18 else 'NAMES_EN'
        comp_names={r['uid']:r['names'] for r in tables['comp']}
        target_comp={int(uid):values for uid,values in req['competition_names'][expected_language].items()}
        for row in req['stage_names']:
            full,short=row['polish' if language==18 else 'english']
            labels.append(dict(language=language,**label_action(row['uid'],stage_names.get(row['uid']),[full,short,full])))
        language_reports.append(dict(language=language,table_counts={k:len(v) for k,v in tables.items()},
                                     unparsed_tail_bytes=tail,unparsed_tail_sha256=hashlib.sha256(data[len(data)-tail:] if tail else b'').hexdigest(),
                                     competition_name_changes=[dict(uid=uid,actual=comp_names.get(uid),expected=names,
                                          action='ADD_MISSING_TYPED_UID' if uid not in comp_names else 'REUSE_EXACT' if comp_names[uid]==names else 'RENAME_EXISTING_KNOWN_COMP_UID_REVIEW') for uid,names in target_comp.items()]))
        if language==8:english=tables
    if english is None or not any(r['language']==18 for r in language_reports):raise ValueError('English/Polish language block missing')
    client=native_body(source/'client_db.dat');ct=comp.find_client_comp_table(client,len(english['comp']))
    if [r['uid'] for r in ct['records']]!=canonical['comp']:raise ValueError('CLIENT/LANG COMP order or identities differ')
    families,family_start,family_end=readers.client_club_families(client,canonical['club'])
    client_stage=stage_table(client,canonical['stage_name'])
    del client
    server=native_body(source/'server_db.dat');st=comp.find_server_comp_table(server,ct);server_stage=stage_table(server,canonical['stage_name'])
    comp_uids={r['uid']:r for r in st['records']};comp_names={r['uid']:r['names'] for r in english['comp']}
    requested=set(req['comp_uids'])|{req['preserve_supercup_uid'],req['preserve_inactive_intertoto_uid']}
    requested.update(uid for s in req['seasons'] for uid in s['domestic_league_uids'])
    competitions=[dict(uid=uid,present=uid in comp_uids,names=comp_names.get(uid),
                       native_index=comp_uids[uid]['index'] if uid in comp_uids else None,
                       native_record_sha256=hashlib.sha256(comp_uids[uid]['raw']).hexdigest() if uid in comp_uids else None,
                       action='PRESERVE_EXISTING_TYPED_RECORD' if uid in comp_uids else 'MISSING_REQUIRES_EXPLICIT_CREATION_PLAN') for uid in sorted(requested)]
    teams=team_records(relations.records(relation_export,'clubs.csv'),families,{r['uid']:r for r in english['club']},req['required_initial_team_uids'])
    aliases=set(range(186,200));baseline=canonical['stage_name']
    if baseline[:185]!=list(range(1,186)) or set(baseline)-set(range(1,186))-aliases:raise ValueError('Unsupported stage namespace; explicit mapping review required')
    # Country index is a source-local index; never equate it to a NATION UID.
    countries=[dict(uid=uid,present_in_language_table=uid in set(canonical['nation'])) for uid in sorted({uid for s in req['seasons'] for uid in s['association_uids']})]
    after=wb.inventory(source)
    if after!=before:raise ValueError('Source changed during typed audit')
    return dict(schema=1,status='PASS_TYPED_READ_ONLY_AUDIT_CONVERSION_NOT_ADMITTED',source=str(source),relation_export=str(relation_export),source_files=before,
                profile_id=profile['profile_id'],relation_provenance_sha256=wb.digest(relation_export/'provenance.json'),
                parser_pins={str(p.relative_to(wb.ROOT)):wb.digest(p) for p in (READERS,COMP_SCHEMA,Path(__file__))},
                native_comp=dict(count=ct['count'],client_count_offset=ct['count_offset'],server_count_offset=st['count_offset'],all_server_client_mirrors_exact=True),
                stage_tables=dict(client=client_stage,server=server_stage),family_table=dict(count=len(families),client_count_offset=family_start,end=family_end),
                languages=language_reports,stage_label_actions=labels,competitions=competitions,required_teams=teams,associations=countries,
                missing_teams=[r['uid'] for r in teams if r['status'].startswith('MISSING')],
                occupied_stage_conflicts=[r for r in labels if r['action'].startswith('BLOCK')],
                native_writes=0,conversion_ready=False,game_accessed=False,
                pending=['Foreign TEAM identity/era decisions and source-local NATION/COMP relations are not proved by equal UID or label',
                         'Occupied Conference identity must be compared with reviewed reference; no automatic overwrite',
                         'LANG tail preserved/hash recorded, not structurally decoded',
                         'Creation/apply/inverse readback, SI save, new catalog and FM runtime tests remain separate gates'])


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--relations',required=True);p.add_argument('--profile',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();source,output=Path(a.source).resolve(),Path(a.output).resolve()
    if output==source or source in output.parents:raise ValueError('Report must stay outside database source')
    profile=ext_profile.check(a.profile);result=audit(source,a.relations,profile);result['profile_sha256']=wb.digest(Path(a.profile))
    wb.dump_new(output,result)
    print(json.dumps(dict(status=result['status'],competitions=result['native_comp']['count'],stage_names=result['stage_tables']['client']['count'],required_teams=len(result['required_teams']),missing_teams=len(result['missing_teams']),occupied_stage_conflicts=len(result['occupied_stage_conflicts']),conversion_ready=False)))


if __name__=='__main__':main()
