"""Source-bound full-range type10 TEAM overview, not automatic club selection."""
import argparse
import csv
import json
from pathlib import Path
import subprocess
import conversion_audit as audit
import database_inspect
import ext_profile
import nation_export
import native_export
import workbench as wb


def join(rows,families,names,nations,competitions,comp_names):
    result=[];uids=set();indices=set()
    for row in rows:
        uid,index=row['TeamUID'],row['TeamIndex']
        if uid<=0 or uid in uids or index in indices:raise ValueError('Duplicate/invalid TEAM UID/index')
        uids.add(uid);indices.add(index);family_index=row['FamilyIndexCandidate']
        family=families[family_index] if 0<=family_index<len(families) else None
        status='UNRESOLVED_FAMILY_REFERENCE'
        if family:
            if family['index']!=family_index or family['uid'] not in names:raise ValueError('Typed FAMILY/LANG identity mismatch')
            status='TEAM_FAMILY_UID_MATCH_CANDIDATE' if family['uid']==uid else 'TEAM_DIFFERS_FROM_FAMILY_UID_REVIEW'
        nation=nations.get(family['country_index']) if family else None
        division=competitions.get(row['CurrentDivisionIndex'])
        result.append(dict(row,FamilyUID=family['uid'] if family else None,
                           NameEN=names[family['uid']]['names'][0] if family else None,
                           NationUID=nation['Uid'] if nation else None,CountryEN=nation['EnglishNames'][0] if nation else None,
                           DivisionUID=division['uid'] if division else None,
                           DivisionNameEN=comp_names[division['uid']]['names'][0] if division else None,
                           IdentityStatus=status,ReputationStatus='IN_NATIVE_SCALE' if 0<=row['ReputationRaw']<=10000 else 'REVIEW_OUTSIDE_NATIVE_SCALE'))
    return result


def export(source,output,nations_path):
    source,output=Path(source).resolve(),Path(output).resolve()
    if output.exists() or output==source or source in output.parents:raise ValueError('New overview outside source required')
    before=wb.inventory(source)
    for name in ('people_db.dat','server_db.dat','client_db.dat','lang_db.dat'):
        with (source/name).open('rb') as stream:
            if stream.read(9)!=database_inspect.HEADER_802:raise ValueError('Only observed FM08 8.0.2 DAT containers supported')
    nation=ext_profile.read_json(nations_path)
    if Path(nation['source']).resolve()!=source or nation['source_files']!=before or nation.get('native_writes')!=0:raise ValueError('NATION report is not bound to this source')
    if nation_export.verify_rows(nation['rows'],source)!=nation['rows']:raise ValueError('NATION independent readback differs')
    output.mkdir(parents=True,exist_ok=False);binary=native_export.build('ReadOnlyClubs')
    subprocess.run([str(binary),str(source),str(output/'native-clubs.json')],check=True)
    raw=ext_profile.read_json(output/'native-clubs.json')
    if raw['NativeWrites']!=0:raise ValueError('Unexpected native operation')
    reader=audit.load_pure(audit.READERS,'overview_names')
    tables,_=reader.language_tables(next(block for lang,block in audit.language_blocks((source/'lang_db.dat').read_bytes()) if lang==8))
    client=audit.native_body(source/'client_db.dat');families,_,_=reader.client_club_families(client,[r['uid'] for r in tables['club']])
    schema=audit.load_pure(audit.COMP_SCHEMA,'overview_comp');ct=schema.find_client_comp_table(client,len(tables['comp']))
    if [r['uid'] for r in ct['records']]!=[r['uid'] for r in tables['comp']]:raise ValueError('COMP/LANG identities differ')
    rows=join(raw['Rows'],families,{r['uid']:r for r in tables['club']},{r['Index']:r for r in nation['rows']},{r['index']:r for r in ct['records']},{r['uid']:r for r in tables['comp']})
    if len(rows)!=raw['FullType10Count'] or sum(r['LegacyIncluded'] for r in rows)!=raw['LegacyCount']:raise ValueError('Native count/subset differs')
    with (output/'clubs.csv').open('x',encoding='utf-8',newline='') as stream:
        writer=csv.DictWriter(stream,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
    if wb.inventory(source)!=before:raise ValueError('Source changed during club overview')
    result=dict(schema=1,status='PASS_FULL_RANGE_TYPE10_OVERVIEW_IDENTITY_CANDIDATES_NOT_SELECTION',source=str(source),source_files=before,
                legacy_count=raw['LegacyCount'],full_type10_count=len(rows),legacy_omitted=[r['TeamUID'] for r in rows if not r['LegacyIncluded']],
                rows_review=sum(r['IdentityStatus']!='TEAM_FAMILY_UID_MATCH_CANDIDATE' for r in rows),
                csv_sha256=wb.digest(output/'clubs.csv'),native_report_sha256=wb.digest(output/'native-clubs.json'),
                parser_sha256=wb.digest(binary),build_receipt=str(binary.parent/'build.json'),nations_sha256=wb.digest(Path(nations_path)),
                builder_sha256=wb.digest(Path(__file__)),native_writes=0,game_accessed=False,
                limits=['Full byte-range scan with existing type10 validator, not all TEAM types or semantic senior/active eligibility',
                        'Sequential full-tail FAMILY reference; reserve heuristic remains legacy diagnostic, never exclusion/selection evidence',
                        'Do not silently replace existing relation/writer exports with a new schema or promote club selection without decision'])
    wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--output',required=True);p.add_argument('--nations',required=True);a=p.parse_args()
    r=export(a.source,a.output,a.nations);print(json.dumps(dict(status=r['status'],legacy=r['legacy_count'],full_type10=r['full_type10_count'],omitted=len(r['legacy_omitted']),native_writes=0)))
