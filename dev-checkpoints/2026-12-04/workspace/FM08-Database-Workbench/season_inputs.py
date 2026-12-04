"""Source-era first-season input candidates; never installs or admits a deployment."""
import argparse
import copy
import csv
import json
from pathlib import Path
import re
import struct
from urllib.parse import urlparse
import club_overview as co
import conversion_audit as audit
import domestic_refs as dr
import ext_profile as ep
import nation_export as nx
import native_export as ne
import source_team_gate as team_gate
import team_identity as identity
import workbench as wb

POLICY='PRESERVE_SOURCE_ERA_V1'
YEARS={2006,2007}
CUPS={1301394,1301396,99000001}


def integer(value,low=1,high=2147483647):return type(value) is int and low<=value<=high

def encode_payload(value):
    encoded=json.dumps(value,ensure_ascii=False,separators=(',',':'),allow_nan=False).encode('utf-8')
    if not 0<len(encoded)<=4000000:raise ValueError('Candidate exceeds managed source size bound')
    return encoded


def bindings_check(bindings):
    if not isinstance(bindings,dict) or set(bindings)!={'2006','2007'}:raise ValueError('Both explicit native season bindings required')
    years=[]
    for native in ('2006','2007'):
        text=bindings[native]
        if not isinstance(text,str) or not re.fullmatch(r'[12][0-9]{3}/[0-9]{2}',text):raise ValueError('Canonical explicit source season required')
        year=int(text[:4])
        if not 1901<=year<=2200 or text[-2:]!=str((year+1)%100).zfill(2):raise ValueError('Invalid source season range')
        years.append(year)
    if years[1]!=years[0]+1:raise ValueError('Source season order must match consecutive native years')
    return dict(bindings)


def sources_check(sources,low,high):
    if not isinstance(sources,list) or not low<=len(sources)<=high:raise ValueError('Bounded source evidence list required')
    for row in sources:
        if not isinstance(row,dict) or not isinstance(row.get('Url'),str) or urlparse(row['Url']).scheme!='https' or not urlparse(row['Url']).netloc or not isinstance(row.get('Sha256'),str) or not re.fullmatch('[0-9a-fA-F]{64}',row['Sha256']):raise ValueError('Source URL/hash missing')


def source_indexes(values,sources):
    if not isinstance(values,list) or not values or any(not integer(i,0,len(sources)-1) for i in values):raise ValueError('Explicit valid source indexes required')


def compile_inputs(domestic,draw,bindings,clubs,roles,source_server_sha256,source_teams=None):
    """Pure compilation. Raw country is checked separately from senior eligibility."""
    bindings=bindings_check(bindings)
    if not isinstance(source_server_sha256,str) or not re.fullmatch('[0-9a-fA-F]{64}',source_server_sha256):raise ValueError('Source database hash required')
    if set(domestic)!={'Schema','Sources','Seasons'} or set(draw)!={'Schema','Seasons'} or domestic.get('Schema')!=1 or draw.get('Schema')!=2:raise ValueError('Explicit domestic schema1 and draw schema2 inputs required')
    sources_check(domestic.get('Sources'),1,256)
    if not isinstance(domestic.get('Seasons'),list) or not isinstance(draw.get('Seasons'),list) or len(domestic['Seasons'])!=2 or len(draw['Seasons'])!=2:raise ValueError('Two complete initial seasons required')
    if {s.get('NativeSeason') for s in domestic['Seasons']}!=YEARS or {s.get('NativeSeason') for s in draw['Seasons']}!=YEARS or any(type(s.get('NativeSeason')) is not int for s in domestic['Seasons']+draw['Seasons']):raise ValueError('Missing/duplicate native season')
    if len(roles)!=53 or any(not integer(n) or not integer(l,0) for n,l in roles.items()):raise ValueError('Exactly53 source-bound association league roles required')
    new_dom=copy.deepcopy(domestic);new_draw=copy.deepcopy(draw);reports=[];retained=set()
    def known_team(uid,role):
        if uid not in clubs:raise ValueError(role+' TEAM missing from source: '+str(uid))
        if source_teams is None:
            if clubs[uid]['identity_status']!='TEAM_FAMILY_UID_MATCH_CANDIDATE':raise ValueError(role+' source TEAM/FAMILY identity needs review: '+str(uid))
            return None
        team=source_teams.get(uid)
        if not team or team['TeamUid']!=uid or team['ClubUid']!=clubs[uid].get('family_uid') or not team.get('SourceStructure'):
            raise ValueError(role+' source TEAM/CLUB relation unresolved: '+str(uid))
        structure=team['SourceStructure']
        verdict=team_gate.assess(source_teams,[uid])['rows'][0]
        if verdict['Status'].startswith('REVIEW_'):raise ValueError(role+' source TEAM structure needs review: '+str(uid))
        return structure
    for year in sorted(YEARS):
        country_season=next(s for s in new_dom['Seasons'] if s['NativeSeason']==year)
        seed_season=next(s for s in new_draw['Seasons'] if s['NativeSeason']==year);data=seed_season.get('Data')
        if country_season.get('CompetitionSeason')!=bindings[str(year)] or not isinstance(data,dict) or data.get('Schema')!=1 or data.get('SourceSeason')!=bindings[str(year)]:raise ValueError('Domestic/draw/declared source season mismatch')
        sources_check(data.get('Sources'),2,32)
        countries=country_season.get('Countries');fallbacks=country_season.get('ExplicitFallbacks')
        if not isinstance(countries,list) or len(countries)!=53 or fallbacks!=[]:raise ValueError('Complete53 country results required; fallback selection policy is a separate decision')
        if {c.get('NationUid') for c in countries}!=set(roles) or any(not integer(c.get('NationUid')) for c in countries):raise ValueError('Country coverage/duplicates differ from native source roles')
        required=set();country_teams={};nonfirst=[]
        for country in countries:
            nation=country['NationUid'];league=country.get('LeagueUid');table=country.get('LeagueTable')
            if not integer(league,0) or league!=roles[nation]:raise ValueError('Source domestic league role differs')
            if not isinstance(table,list) or len(table)>128 or any(not integer(uid) for uid in table) or len(set(table))!=len(table):raise ValueError('Invalid/duplicate domestic table team')
            if country.get('CupFactsVerified') is not True or not isinstance(country.get('SourceSeason'),str) or not country['SourceSeason'].strip():raise ValueError('Explicit domestic season and verified cup facts required')
            source_indexes(country.get('SourceIndexes'),domestic['Sources'])
            for position,uid in enumerate(table):
                structure=known_team(uid,'Domestic table')
                if structure and structure['Relationship']=='NON_FIRST_TEAM':
                    nonfirst.append(dict(NationUid=nation,Position=position,TeamUid=uid,ClubUid=source_teams[uid]['ClubUid'],
                        SerializedNativeTypeSigned=structure['SerializedNativeTypeSigned']))
            uids=list(table)
            for field in ('MainCupWinner','LeagueCupWinner'):
                uid=country.get(field)
                if uid is not None:
                    if not integer(uid):raise ValueError('Invalid domestic cup winner UID')
                    uids.append(uid)
            for uid in uids:
                known_team(uid,'Domestic fact')
                if clubs[uid]['nation_uid']!=nation:raise ValueError('TEAM association/country exception needs explicit review: '+str(uid))
                if uid in country_teams and country_teams[uid]!=nation:raise ValueError('TEAM present under multiple countries')
                country_teams[uid]=nation;required.add(uid)
        holders=country_season.get('Titleholders')
        if not isinstance(holders,list) or len(holders)!=3 or {h.get('CompetitionUid') for h in holders}!=CUPS or len({h.get('TeamUid') for h in holders})!=3:raise ValueError('Three distinct explicitly sourced initial titleholders required')
        for holder in holders:
            uid=holder.get('TeamUid');source_indexes(holder.get('SourceIndexes'),domestic['Sources'])
            if not integer(uid):raise ValueError('Invalid titleholder TEAM UID')
            known_team(uid,'Titleholder')
            if clubs[uid]['nation_uid'] not in roles:raise ValueError('Titleholder country unresolved')
            if source_teams is not None and team_gate.assess(source_teams,[uid])['status']!='PASS_SOURCE_CANDIDATES_NOT_RUNTIME_ADMISSION':
                raise ValueError('Titleholder source first-TEAM eligibility requires review: '+str(uid))
            country_teams[uid]=clubs[uid]['nation_uid'];required.add(uid)
        nations=data.get('Nations');rows=data.get('Rows')
        if not isinstance(nations,list) or len(nations)!=53 or {n.get('NationUid') for n in nations}!=set(roles) or any(not integer(n.get('NationUid')) for n in nations):raise ValueError('Draw association coverage differs from source')
        by_nation={n['NationUid']:n for n in nations}
        for nation in nations:
            if not integer(nation.get('TotalMilli'),0) or not integer(nation.get('FloorMilli'),0) or nation['FloorMilli']!=nation['TotalMilli']//5:raise ValueError('Invalid exact draw country total/floor')
        if not isinstance(rows,list) or not 0<len(rows)<=8192 or any(not integer(r.get('TeamUid')) for r in rows) or len({r['TeamUid'] for r in rows})!=len(rows):raise ValueError('Invalid/duplicate first-draw TEAM rows')
        by_uid={r['TeamUid']:r for r in rows}
        for row in rows:
            uid=row['TeamUid']
            known_team(uid,'Draw')
            if clubs[uid]['nation_uid']!=row.get('NationUid'):raise ValueError('Draw TEAM association/country exception needs review: '+str(uid))
            recent=row.get('OwnRecentNewest5Milli');nation=by_nation.get(row.get('NationUid'))
            if not integer(row.get('NationUid')) or nation is None or not isinstance(recent,list) or len(recent)!=5 or any(not integer(v,0) for v in recent) or not integer(row.get('EffectiveTotalMilli'),0) or row['EffectiveTotalMilli']!=max(sum(recent),nation['FloorMilli']):raise ValueError('Exact first-draw coefficient equation differs')
            if row.get('Status') not in ('RANK_ROW_EXACT_ANNUAL','VERIFIED_UNRANKED_COUNTRY_FLOOR') or not isinstance(row.get('Proof'),dict) or row['Status']=='VERIFIED_UNRANKED_COUNTRY_FLOOR' and any(recent):raise ValueError('Unverified first-draw annual values')
        for uid in required:
            if uid not in by_uid or by_uid[uid]['NationUid']!=country_teams[uid]:raise ValueError('Required first-draw TEAM missing or wrong country: '+str(uid))
        # Broader initial cohort coverage can be intentional; never prune source seeding evidence.
        supplemental=sorted(set(by_uid)-required)
        retained.update(required);reports.append(dict(native_season=year,source_season=bindings[str(year)],required_teams=len(required),draw_team_rows=len(rows),supplemental_draw_team_uids_preserved=supplemental,source_countries=53,
            source_team_model_bound=source_teams is not None,domestic_nonfirst_rows_preserved=nonfirst,
            domestic_table_filtering=False,table_membership_is_uefa_eligibility=False))
    era=dict(Schema=1,Policy=POLICY,SourceDatabaseSha256=source_server_sha256.lower(),NativeSeasonMappings=bindings)
    # New explicit versions prevent historic labels from being interpreted as the old modern bundle.
    new_dom.update(Schema=2,SourceEra=copy.deepcopy(era));new_draw.update(Schema=3,SourceEra=copy.deepcopy(era))
    encode_payload(new_dom);encode_payload(new_draw)
    text=''.join('"RETAIN_PLAYERS" "'+str(uid)+'"\n' for uid in sorted(retained))
    return dict(domestic=new_dom,first_draw=new_draw,retention=text),dict(seasons=reports,retained_team_uids=sorted(retained),native_history_writes=0,
        country_check='SOURCE_RAW_COUNTRY_NOT_SENIOR_OR_ASSOCIATION_EXCEPTION_PROOF',all_source_draw_rows_preserved=True,runtime_admission=False,
        pending=['Source era and sporting facts approval; no relabeling of unrelated historic facts',
                 'Numeric retention candidate only; named retention exceptions and actual small-database persistence remain separate gates','Canonical senior/association eligibility including reserve and country exceptions','Versioned managed readers,source-paired seed JSON/binary and target matrix revision','SI/final source inventory/catalog/portable runtime proof/FM acceptance'])


def bind_context(overview_path,nation_path,registry_path,teams_path=None):
    overview_path,nation_path,registry_path=map(Path,(overview_path,nation_path,registry_path))
    report=ep.read_json(overview_path);source=Path(report['source']).resolve();files=wb.inventory(source)
    if report.get('status')!='PASS_FULL_RANGE_TYPE10_OVERVIEW_IDENTITY_CANDIDATES_NOT_SELECTION' or report['source_files']!=files or report['builder_sha256']!=wb.digest(Path(co.__file__)):raise ValueError('Source-bound current club overview required')
    binary=ne.build('ReadOnlyClubs')
    if report['parser_sha256']!=wb.digest(binary) or report['native_report_sha256']!=wb.digest(overview_path.parent/'native-clubs.json') or report['csv_sha256']!=wb.digest(overview_path.parent/'clubs.csv') or report['nations_sha256']!=wb.digest(nation_path):raise ValueError('Club overview producer/data/nations changed')
    nation=ep.read_json(nation_path)
    if Path(nation['source']).resolve()!=source or nation['source_files']!=files or nx.verify_rows(nation['rows'],source)!=nation['rows']:raise ValueError('Native NATION source differs')
    natives={r['Index']:r for r in nation['rows']};reader=audit.load_pure(audit.READERS,'season_input_names')
    tables,_=reader.language_tables(next(b for lang,b in audit.language_blocks((source/'lang_db.dat').read_bytes()) if lang==8))
    client=audit.native_body(source/'client_db.dat');families,_,_=reader.client_club_families(client,[r['uid'] for r in tables['club']])
    comp=audit.load_pure(audit.COMP_SCHEMA,'season_input_comp');ct=comp.find_client_comp_table(client,len(tables['comp']))
    if [r['uid'] for r in ct['records']]!=[r['uid'] for r in tables['comp']]:raise ValueError('Source COMP/LANG UID order differs')
    server=audit.native_body(source/'server_db.dat');comp.find_server_comp_table(server,ct)
    raw=ep.read_json(overview_path.parent/'native-clubs.json')
    for row in raw['Rows']:
        at,end=row['RecordStart'],row['RecordFooter']
        if not integer(at,0,len(server)-65) or not integer(end,at+60,len(server)-8) or server[at]!=10 or struct.unpack_from('<2i',server,end)!=(row['TeamIndex'],row['TeamUID']):raise ValueError('Overview native TEAM type/index/UID footer differs')
        if struct.unpack_from('<h',server,at+3)[0]!=row['ReputationRaw'] or any(struct.unpack_from('<i',server,at+offset)[0]!=row[field] for offset,field in ((7,'CurrentDivisionIndex'),(11,'PreviousDivisionIndex'),(15,'SecondaryDivisionIndex'),(33,'EuropeanCompetitionIndex'),(47,'RegionalDivisionIndex'))):raise ValueError('Overview native TEAM fields differ')
    expected=co.join(raw['Rows'],families,{r['uid']:r for r in tables['club']},natives,{r['index']:r for r in ct['records']},{r['uid']:r for r in tables['comp']})
    with (overview_path.parent/'clubs.csv').open(encoding='utf-8',newline='') as stream:actual=list(csv.DictReader(stream))
    if len(actual)!=len(expected) or any(a!={k:str(v) if v is not None else '' for k,v in e.items()} for a,e in zip(actual,expected)):raise ValueError('Club overview CSV not independently reproduced')
    registry=ep.read_json(registry_path);roles={};comps={r['uid']:r for r in ct['records']}
    if not isinstance(registry.get('Rows'),list) or len(registry['Rows'])!=53:raise ValueError('Reviewed53-association registry required')
    for row in registry['Rows']:
        uid=row['NationUid'];league=row.get('LeagueUid') or 0
        if not integer(uid) or uid in roles or uid not in {n['Uid'] for n in natives.values()}:raise ValueError('Association missing/duplicated in native NATION')
        if league and (league not in comps or dr.comp_country(comps[league]['raw'],natives)!=uid):raise ValueError('Domestic league source country/role differs')
        roles[uid]=league
    if wb.inventory(source)!=files:raise ValueError('Source changed while binding initial input context')
    clubs={r['TeamUID']:dict(nation_uid=r['NationUID'],identity_status=r['IdentityStatus'],family_uid=r['FamilyUID']) for r in expected}
    if not teams_path:raise ValueError('Explicit current source TEAM model required for source-era conversion')
    model=ep.read_json(teams_path)
    if Path(model['binding']['source']).resolve()!=source:raise ValueError('Source TEAM model belongs to another database path')
    source_teams=identity.load(teams_path,files)
    if set(source_teams)!=set(clubs) or any(t['ClubUid']!=clubs[uid]['family_uid'] for uid,t in source_teams.items()):
        raise ValueError('Full TEAM model and native overview CLUB relations differ')
    return source,files,clubs,roles,source_teams


def prepare(overview,nations,registry,domestic,draw,bindings,output,teams=None):
    paths=list(map(lambda p:Path(p).resolve(),(overview,nations,registry,domestic,draw,bindings)))
    if not teams:raise ValueError('Explicit source TEAM model required; regenerate old compiler candidate')
    paths.append(Path(teams).resolve())
    pins={str(p):wb.digest(p) for p in paths};source,files,clubs,roles,source_teams=bind_context(*paths[:3],paths[6])
    payloads,proof=compile_inputs(ep.read_json(paths[3]),ep.read_json(paths[4]),ep.read_json(paths[5]),clubs,roles,files['server_db.dat']['sha256'],source_teams)
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents or source in output.parents:raise ValueError('New candidate under Workbench/runs required')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()) or wb.inventory(source)!=files:raise ValueError('Input/source changed during candidate build')
    output.mkdir(parents=True,exist_ok=False)
    for name,value in (('InitialDomesticResults.json',payloads['domestic']),('FirstDraw.json',payloads['first_draw'])):
        data=encode_payload(value)
        with (output/name).open('xb') as stream:stream.write(data)
        if (output/name).read_bytes()!=data:raise ValueError('Candidate JSON write/readback differs')
    (output/'uefa_initial_candidates.ddt').open('x',encoding='utf-8').write(payloads['retention'])
    result=dict(schema=2,status='PASS_SOURCE_BOUND_INITIAL_SEASON_CANDIDATE_NOT_DEPLOYABLE',source=str(source),source_files=files,input_pins=pins,
        input_roles={role:str(path)for role,path in zip(('overview','nations','registry','domestic','draw','bindings','teams'),paths,strict=True)},
        policy=POLICY,proof=proof,output_pins={p.name:wb.digest(p) for p in output.iterdir()},builder_sha256=wb.digest(Path(__file__)),
        source_mutations=0,game_access=False,conversion_ready=False,runtime_ready=False)
    wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('overview','nations','registry','domestic','draw','bindings','teams','output'):p.add_argument('--'+key,required=True)
    a=p.parse_args();r=prepare(a.overview,a.nations,a.registry,a.domestic,a.draw,a.bindings,a.output,a.teams)
    print(json.dumps(dict(status=r['status'],retained_teams=len(r['proof']['retained_team_uids']),runtime_ready=False)))
