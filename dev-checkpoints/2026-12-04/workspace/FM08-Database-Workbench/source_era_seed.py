"""Rebuild a technical bootstrap from explicit source-era slots; never installs or starts FM."""
import argparse
import copy
from datetime import date
import json
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import ext_profile as ep
import season_inputs as si
import source_team_gate as team_gate
import workbench as wb

CUPS=(1301394,1301396,99000001)
SLOT_POLICY='EXPLICIT_TECHNICAL_BOOTSTRAP_SLOTS_V1'
STATUS='SOURCE_ERA_TECHNICAL_BOOTSTRAP_NOT_SPORTING_ALLOCATION'


def need(ok,why):
    if not ok:raise ValueError(why)


def wire(seed):
    """Existing native ABI: three cup headers,36 rows each,19 signed DWORDs per row."""
    values=[0x55534544,1,3]
    for cup in seed['Cups']:
        values.extend((cup['CompetitionUid'],cup['Games'],cup['PairDecisions']))
        for row in cup['RankingRows']:
            values.extend([row['TeamUid']]+[0]*7+[row['DisciplinePoints'],row['CoefficientX1000'],row['CoefficientTieOrder']]+row['OpponentUids']+[0]*(8-cup['Games']))
    need(len(values)==2064 and all(type(x) is int and -2147483648<=x<=2147483647 for x in values),'Native bootstrap bounds differ')
    return struct.pack('<2064i',*values)


def graph(seed,xmls):
    need(type(seed.get('Schema')) is int and seed['Schema']==1 and [c['CompetitionUid'] for c in seed['Cups']]==list(CUPS),'Exact ordered three-cup seed required')
    seen=set();years=[];fixtures=0
    for cup in seed['Cups']:
        uid=cup['CompetitionUid'];games=cup['Games'];slots=cup['SlotTeamUids'];rows=cup['RankingRows'];matrix=cup['PairTable']
        need(type(games) is int and games==(6 if uid==99000001 else 8),'Invalid bootstrap games')
        need(len(slots)==len(rows)==36 and all(si.integer(u) for u in slots) and not seen.intersection(slots) and len(set(slots))==36,'Invalid or duplicate bootstrap clubs')
        seen.update(slots)
        need(si.integer(cup['PairDecisions'],0) and len(matrix)==36*games and all(type(x) is int and 1<=abs(x)<=36 for x in matrix),'Invalid bootstrap pair matrix')
        need([r['TeamUid'] for r in rows]==slots,'Ranking slots differ')
        need(sorted(r['CoefficientTieOrder'] for r in rows)==list(range(1,37)) and all(si.integer(r['CoefficientX1000'],0) for r in rows),'Invalid coefficient rank')
        need(all(not (a['CoefficientX1000']>b['CoefficientX1000'] and a['CoefficientTieOrder']>b['CoefficientTieOrder']) for a in rows for b in rows),'Coefficient rank contradicts values')
        for i,row in enumerate(rows):
            need(type(row['CoefficientTieOrder']) is int and row['DisciplinePoints']==-1 and type(row['DisciplinePoints']) is int,'Bootstrap must contain unplayed discipline state')
            opponents=[]
            for day in range(games):
                value=matrix[day*36+i];j=abs(value)-1
                need(j!=i and matrix[day*36+j]==(-(i+1) if value>0 else i+1),'Asymmetric or self bootstrap fixture')
                opponents.append(slots[j])
            need(len(set(opponents))==games and opponents==row['OpponentUids'],'Repeated or mismatched bootstrap opponents')
            need(sum(matrix[d*36+i]>0 for d in range(games))==games//2,'Bootstrap home/away imbalance')
        xml=ET.fromstring(xmls[uid]);need(xml.get('competition')==str(uid),'XML competition identity differs')
        base=xml.findall("./integer[@id='year']");need(len(base)==1,'Single XML base year required');years.append(int(base[0].get('value')))
        schedule=xml.findall("./list[@id='league_fixtures']/record/list[@id='league_fixtures']/record")
        need(len(schedule)==games*18,'XML fixture count differs')
        # Numeric month order keeps this independent of locale and chronological across New Year.
        months=dict(zip(('jan','feb','mar','apr','may','jun','jul','aug','sep','oct','nov','dec'),range(1,13)))
        dated={}
        for row in schedule:
            month=(row.get('month') or '').lower();need(month in months,'Unknown XML month')
            key=date(int(row.get('year')),months[month],int(row.get('day_of_month')))
            dated.setdefault(key,[]).append(row)
        need(len(dated)==games,'XML matchday count differs')
        need(min(dated).year in (2000,years[-1]),'Unexpected native XML fixture epoch')
        for day,(_,matches) in enumerate(sorted(dated.items())):
            expected={(i,abs(matrix[day*36+i])-1) for i in range(36) if matrix[day*36+i]>0}
            actual=[(int(x.get('home_team')),int(x.get('away_team'))) for x in matches]
            need(len(actual)==18 and len(set(actual))==18 and set(actual)==expected,'XML fixtures differ from seed pair matrix')
        fixtures+=len(schedule)
    need(len(set(years))==1 and 1900<=years[0]<=2200,'XML base years differ')
    return dict(clubs=len(seen),fixtures=fixtures,base_year=years[0])


def compile_seed(template,native_template,xmls,draw,domestic,slot_input,retained):
    before=graph(template,xmls);need(wire(template)==native_template,'Original native/JSON bootstrap mismatch')
    era=draw.get('SourceEra');need(draw.get('Schema')==3 and domestic.get('Schema')==2 and isinstance(era,dict) and domestic.get('SourceEra')==era,'Source-paired new input formats required')
    need(set(era)=={'Schema','Policy','SourceDatabaseSha256','NativeSeasonMappings'} and type(era['Schema']) is int and era['Schema']==1 and era['Policy']==si.POLICY,'Unknown source-era policy')
    si.bindings_check(era['NativeSeasonMappings'])
    need(isinstance(era['SourceDatabaseSha256'],str) and len(era['SourceDatabaseSha256'])==64 and all(x in '0123456789abcdef' for x in era['SourceDatabaseSha256']),'Canonical source hash required')
    need(set(slot_input)=={'Schema','Policy','SourceEra','NativeSeason','Cups'} and type(slot_input['Schema']) is int and slot_input['Schema']==1 and slot_input['Policy']==SLOT_POLICY and slot_input['SourceEra']==era,'Explicit matching technical slot declaration required')
    year=slot_input['NativeSeason'];need(type(year) is int and year in (2006,2007),'Declared native coefficient season required')
    seasons=[s for s in draw['Seasons'] if s['NativeSeason']==year];need(len(seasons)==1,'Draw season missing/duplicate')
    data=seasons[0]['Data'];need(data['SourceSeason']==era['NativeSeasonMappings'][str(year)],'Draw season differs from binding')
    rows=data['Rows'];coefs={r['TeamUid']:r['EffectiveTotalMilli'] for r in rows};need(len(coefs)==len(rows),'Duplicate coefficient UID')
    declared=slot_input['Cups'];need(isinstance(declared,list) and len(declared)==3 and [c['CompetitionUid'] for c in declared]==list(CUPS),'Exact ordered declared cups required')
    output=dict(Schema=1,Status=STATUS,SourceEra=copy.deepcopy(era),TechnicalBootstrap=dict(NativeSeason=year,SourceSeason=data['SourceSeason'],SportingSelection=False),Cups=[])
    seen=set()
    for old,chosen in zip(template['Cups'],declared):
        need(set(chosen)=={'CompetitionUid','TeamUids'},'Unknown technical slot fields')
        slots=chosen['TeamUids'];need(isinstance(slots,list) and len(slots)==36 and len(set(slots))==36 and all(si.integer(u) for u in slots) and not seen.intersection(slots),'Exactly108 distinct source clubs required')
        need(set(slots).issubset(retained),'Technical slot outside source retention cohort')
        need(set(slots).issubset(coefs),'Technical slot lacks explicit source-season coefficient')
        seen.update(slots);orders={uid:i+1 for i,uid in enumerate(sorted(slots,key=lambda u:(-coefs[u],u)))}
        cup=dict(CompetitionUid=old['CompetitionUid'],Games=old['Games'],SlotTeamUids=list(slots),PairDecisions=old['PairDecisions'],PairTable=list(old['PairTable']),RankingRows=[])
        for i,uid in enumerate(slots):
            need(si.integer(coefs[uid],0),'Coefficient outside native signed bounds')
            opponents=[slots[abs(cup['PairTable'][d*36+i])-1] for d in range(cup['Games'])]
            cup['RankingRows'].append(dict(TeamUid=uid,CoefficientX1000=coefs[uid],CoefficientTieOrder=orders[uid],OpponentUids=opponents,DisciplinePoints=-1))
        output['Cups'].append(cup)
    need(graph(output,xmls)==before,'Technical dimensions/calendar changed')
    return output,wire(output)


def verify_candidate(path):
    path=Path(path).resolve();r=ep.read_json(path)
    need(r.get('schema')==2 and r.get('status')=='PASS_SOURCE_BOUND_INITIAL_SEASON_CANDIDATE_NOT_DEPLOYABLE' and r['builder_sha256']==wb.digest(Path(si.__file__)),'Current schema2 source-era compiler candidate required')
    roles=('overview','nations','registry','domestic','draw','bindings','teams')
    need(set(r.get('input_roles',{}))==set(roles),'Exact named compiler roles required')
    inputs=[Path(r['input_roles'][role])for role in roles]
    need(len(r['input_pins'])==7 and len(set(inputs))==7 and set(map(str,inputs))==set(r['input_pins']),'Exact compiler input set required')
    for p in inputs:need(wb.digest(p)==r['input_pins'][str(p)],'Compiler source input changed')
    source,files,clubs,roles,teams=si.bind_context(*inputs[:3],inputs[6]);need(str(source)==r['source'] and files==r['source_files'],'Candidate source differs')
    payloads,proof=si.compile_inputs(ep.read_json(inputs[3]),ep.read_json(inputs[4]),ep.read_json(inputs[5]),clubs,roles,files['server_db.dat']['sha256'],teams)
    need(proof==r['proof'],'Candidate source facts/retention differ')
    for name,key in (('FirstDraw.json','first_draw'),('InitialDomesticResults.json','domestic')):
        p=path.parent/name;need(wb.digest(p)==r['output_pins'][name] and p.read_bytes()==si.encode_payload(payloads[key]),'Candidate JSON not reproduced')
    p=path.parent/'uefa_initial_candidates.ddt';need(wb.digest(p)==r['output_pins'][p.name] and p.read_text(encoding='utf-8')==payloads['retention'],'Candidate retention differs')
    return r,payloads


def prepare(candidate,profile,slots,output):
    candidate,profile,slots,output=map(lambda p:Path(p).resolve(),(candidate,profile,slots,output))
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New Workbench/runs output required')
    pins={str(p):wb.digest(p) for p in (candidate,profile,slots)}
    report,payloads=verify_candidate(candidate);target=ep.check(profile);art=target['active_artifacts']
    template=ep.read_json(art['SeedJson']['source_path']);native=Path(art['Seed']['source_path']).read_bytes()
    xmls={uid:Path(art['Cup:'+str(uid)]['source_path']).read_bytes() for uid in CUPS}
    slot_data=ep.read_json(slots)
    result,binary=compile_seed(template,native,xmls,payloads['first_draw'],payloads['domestic'],slot_data,set(report['proof']['retained_team_uids']))
    source_gate,_=team_gate.checked(report['input_roles']['teams'],report['source_files'],[uid for cup in slot_data['Cups']for uid in cup['TeamUids']])
    need(all(wb.digest(Path(p))==h for p,h in pins.items()) and wb.inventory(Path(report['source']))==report['source_files'],'Inputs changed during bootstrap preparation')
    output.mkdir(parents=True,exist_ok=False)
    with (output/'runtime-seed.json').open('xb') as stream:stream.write(si.encode_payload(result))
    with (output/'runtime-seed.bin').open('xb') as stream:stream.write(binary)
    need(wire(ep.read_json(output/'runtime-seed.json'))==(output/'runtime-seed.bin').read_bytes(),'Written seed readback differs')
    evidence=dict(schema=1,status='PASS_SOURCE_ERA_TECHNICAL_SEED_JSON_BINARY_XML_NOT_DEPLOYED_OR_FM',source=report['source'],source_files=report['source_files'],source_era=result['SourceEra'],native_coefficient_season=result['TechnicalBootstrap']['NativeSeason'],input_pins=pins,source_team_gate=source_gate,template_profile_id=target['profile_id'],template_artifacts={key:art[key] for key in ('Seed','SeedJson',*('Cup:'+str(uid) for uid in CUPS))},output_pins={p.name:wb.digest(p) for p in output.iterdir()},builder_sha256=wb.digest(Path(__file__)),dimensions=graph(result,xmls),native_bytes=len(binary),sporting_selection=False,game_started=False,deployed=False,source_writes=0,conversion_ready=False,pending=['Source-era seed binding in final controller/deployment','C06 final source identity and exact runtime/native policy pair','TEAM01 eligibility and actual source-era foreign dataset','SI/catalog/package/FM acceptance'])
    wb.dump_new(output/'RESULT.json',evidence);return evidence


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('candidate','profile','slots','output'):p.add_argument('--'+name,required=True)
    a=p.parse_args();result=prepare(a.candidate,a.profile,a.slots,a.output)
    print(json.dumps(dict(status=result['status'],native_bytes=result['native_bytes'],dimensions=result['dimensions'],deployed=False)))
