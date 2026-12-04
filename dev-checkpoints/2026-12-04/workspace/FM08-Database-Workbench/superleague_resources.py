"""Prepare isolated host/league EFA resources; missing runtime handlers always block use."""
import argparse
from datetime import date,timedelta
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import competition_inventory
import conversion_audit as audit
import efa_override
import ext_profile
import superleague_pilot
import superleague_tv
import workbench as wb

LEAGUE_MEMBER='sco/workbench_superleague.xml'
MATCH_POLICY=wb.HERE/'config/superleague_match_policy_20261130.json'
TV_POLICY=wb.HERE/'config/superleague_tv_approved_20261130.json'
TV_FACTS=wb.HERE/'config/premierleague_tv_source_2025_26.json'


def value(parent,kind,key,val):
    return ET.SubElement(parent,kind,id=key,value=str(val).lower() if isinstance(val,bool) else str(val))


def rules_check(policy,tv):
    rules=policy.get('substitutions',{})
    if (policy.get('status')!='USER_APPROVED_REQUIREMENTS_NOT_RUNTIME_IMPLEMENTATION' or
            (rules.get('normal_time'),rules.get('bench'),rules.get('normal_time_stoppages'))!=(5,12,3) or
            rules.get('half_time_consumes_stoppage') is not False or rules.get('league_extra_time') is not False or
            policy.get('lineup_nationality_limit_enabled') is not False):
        raise ValueError('Approved5/12/3 free-half-time and no nationality limit required')
    if (policy['financial_requirements'].get('win_draw_per_match_bonus_gbp')!=0 or
            tv.get('status')!='USER_APPROVED_SUPERLEAGUE_TV_MODEL_V1_NOT_NATIVE_CREDIT_IMPLEMENTATION' or
            tv.get('total_tv_pool_gbp')!=2917700000 or tv.get('per_match_win_draw_bonus_gbp')!=0):
        raise ValueError('Exact approved TV policy and zero match bonuses required')


def serialize(root):
    ET.indent(root)
    return ET.tostring(root,encoding='utf-8',xml_declaration=True)


def country_xml(uid):
    root=ET.Element('properties',nation='793')
    value(root,'integer','version',1)
    ET.SubElement(root,'record',id='season_update_day',day_of_month='20',month='jun')
    value(root,'integer','weekend_default_fixture_time',1500)
    value(root,'integer','midweek_default_fixture_time',1930)
    ET.SubElement(ET.SubElement(root,'list',id='division_levels'),'record',competition=str(uid))
    value(root,'integer','default_division_level',0)
    ET.SubElement(ET.SubElement(root,'list',id='competitions'),'record',competition=str(uid))
    ET.SubElement(ET.SubElement(root,'list',id='required_teams'),'record',competition=str(uid),number_teams='20')
    # Default Scottish reserve settings are zero; do not copy original enable flags or reserve leagues.
    rule=ET.SubElement(ET.SubElement(root,'list',id='fixture_rules'),'record',index='0')
    ET.SubElement(rule,'list',id='squad_selection_rules')
    value(rule,'boolean','use_squad_numbers',True)
    value(rule,'boolean','trialists_can_play_in_competitive_fixtures',False)
    return serialize(root)


def league_xml(uid):
    stage=ET.fromstring(superleague_pilot.stage_fragment(uid))
    root=ET.Element('properties',competition=str(uid))
    for key,val in [('version',1),('type','division'),('level',0),('year',0),('year_interval',1),
                    ('base_year',2000),('discipline_index',0),('fixture_rules_index',0)]:
        value(root,'integer',key,val)
    ET.SubElement(root,'record',id='date_range',start_month='jul',start_year_offset='0',end_month='jun',end_year_offset='1')
    # Zero only disables stock fallback; approved real TV belongs to the required separate ledger.
    value(root,'integer','initial_tv_money',0)
    root.append(ET.Comment('NOT FOR GAME: requires scoped native5/12/3 and approved replacement TV handlers.'))
    ET.SubElement(root,'list',id='stages').append(stage)
    for key,val in [('points_for_win',3),('points_for_draw',1),('points_for_defeat',0)]:
        value(stage,'integer',key,val)
    # Stock parser carrier, not final limits. Package is never admitted without the native adapter.
    value(stage,'flags','subs_rules','three_from_seven')
    value(stage,'flags','priority','league_high')
    prizes=ET.SubElement(stage,'list',id='prize_money')
    for _ in range(20):ET.SubElement(prizes,'integer',value='0')
    schedule=ET.SubElement(ET.SubElement(stage,'list',id='schedule'),'record')
    ET.SubElement(schedule,'record',id='start_date',day_of_month='1',month='sep',year='2000',day_of_week='sat',time='1500')
    ET.SubElement(schedule,'record',id='end_date',day_of_month='31',month='may',year='2001',day_of_week='sat',time='1500')
    value(schedule,'integer','number_dates',38)
    value(schedule,'flags','check_clashes','all')
    days=ET.SubElement(schedule,'list',id='match_days')
    for day in ['sat','wed']:ET.SubElement(days,'record',day_of_week=day)
    return serialize(root)


def calendar_slots(year):
    start,end=date(year,9,1),date(year+1,5,31)
    slots=[];current=start
    while current<=end:
        if current.weekday() in (2,5):slots.append(current.isoformat())
        current+=timedelta(days=1)
    if len(slots)<38:raise ValueError('Insufficient candidate match dates')
    return dict(year=year,candidate_slots=len(slots),first=slots[0],last=slots[-1],required=38,
                native_calendar_tested=False,meaning='Eligible weekday count only,not a native fixture draw')


def archive_bytes(raw,expected,country,league,parser):
    original=parser.parse(raw)
    if LEAGUE_MEMBER.casefold() in {p.casefold() for p in original['members']}:
        raise ValueError('Superleague resource already present; do not duplicate or overwrite')
    old=original['members']['sco/sco.xml']
    changed,_=efa_override.override_bytes(raw,{'sco/sco.xml':dict(content=country,
        expected_old_sha256=efa_override.digest_bytes(old))},expected,parser)
    result=parser.add_member(parser.parse(changed),LEAGUE_MEMBER,league)
    output=parser.repack(result);actual=parser.parse(output)
    if set(actual['members'])!=set(original['members'])|{LEAGUE_MEMBER}:
        raise ValueError('Resource member set differs')
    if actual['members']['sco/sco.xml']!=country or actual['members'][LEAGUE_MEMBER]!=league:
        raise ValueError('Effective host/league resource readback differs')
    if any(actual['members'][p]!=data for p,data in original['members'].items() if p!='sco/sco.xml'):
        raise ValueError('Unrelated original XML changed')
    if actual['data'][4:len(original['data'])]!=original['data'][4:]:
        raise ValueError('Original payload bytes changed')
    return output,dict(original_members=len(original['members']),resulting_members=len(actual['members']),
                       original_payload_preserved=True,unchanged_members_exact=len(original['members'])-1,
                       effective_host_sha256=efa_override.digest_bytes(country),new_league_sha256=efa_override.digest_bytes(league))


def prepare(native_run,output):
    native_run,output=Path(native_run).resolve(),Path(output).resolve()
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():
        raise ValueError('New resources folder under Workbench/runs required')
    result=ext_profile.read_json(native_run/'RESULT.json');copy=ext_profile.read_json(native_run/'COPY_PROOF.json')
    if result.get('status')!='PASS_TECHNICAL_SUPERLEAGUE_COPY_NATIVE_READBACK_NOT_SI_OR_FM':
        raise ValueError('Independently verified native copy required')
    if result['evidence_pins']['COPY_PROOF.json']!=wb.digest(native_run/'COPY_PROOF.json'):
        raise ValueError('Native copy proof changed')
    if wb.inventory(Path(copy['destination']))!=copy['output_files'] or wb.inventory(Path(copy['source']))!=copy['source_files']:
        raise ValueError('Native copy/source changed')
    policy=ext_profile.read_json(MATCH_POLICY);tv=ext_profile.read_json(TV_POLICY);facts=ext_profile.read_json(TV_FACTS)
    rules_check(policy,tv)
    if policy['financial_requirements']['approved_model_sha256']!=wb.digest(TV_POLICY):
        raise ValueError('Approved financial model changed')
    if wb.digest(wb.HERE/facts['retained_source_image'])!=facts['source_image_sha256']:
        raise ValueError('Official TV source changed')
    fresh=superleague_tv.propose(facts)
    if fresh['rows']!=tv['rows'] or fresh['total_tv_pool_gbp']!=tv['total_tv_pool_gbp']:
        raise ValueError('Approved TV quotes do not reproduce')
    uid=result['new_comp_uid'];country,league=country_xml(uid),league_xml(uid)
    if len(result['changed_team_uids'])!=20:raise ValueError('Exactly20 verified clubs required')
    retention=''.join('"RETAIN_PLAYERS" "'+str(uid)+'"\n' for uid in sorted(result['changed_team_uids'])).encode('ascii')
    parser=audit.load_pure(competition_inventory.EFA_READER,'superleague_resource_efa')
    archives=[]
    for rel in parser.SOURCE_PATHS:
        source=wb.ROOT/rel;pin=parser.EXPECTED_SOURCE_SHA256[rel]
        if wb.digest(source)!=pin:raise ValueError('Original archive differs; never use an active modern replacement')
        payload,proof=archive_bytes(source.read_bytes(),pin,country,league,parser)
        archives.append((rel,payload,dict(source=str(source),source_sha256=pin,**proof)))
    slots=[calendar_slots(year) for year in range(2006,2031)]
    bindings={str(p):wb.digest(p) for p in [MATCH_POLICY,TV_POLICY,TV_FACTS,native_run/'RESULT.json',native_run/'COPY_PROOF.json',
        Path(__file__),Path(superleague_pilot.__file__),Path(superleague_tv.__file__),Path(efa_override.__file__),
        Path(audit.__file__),Path(ext_profile.__file__),Path(wb.__file__),competition_inventory.EFA_READER]}
    output.mkdir(parents=True,exist_ok=False)
    for rel,data in [('xml/sco/sco.xml',country),('xml/'+LEAGUE_MEMBER,league),('database-additions/edt/superleague_pilot.ddt',retention),
                     *[(rel,payload) for rel,payload,_ in archives]]:
        target=output/rel;target.parent.mkdir(parents=True,exist_ok=True)
        with target.open('xb') as stream:stream.write(data)
        if target.read_bytes()!=data:raise ValueError('Written resource readback differs')
    if any(wb.digest(Path(p))!=pin for p,pin in bindings.items()) or any(wb.digest(Path(row['source']))!=row['source_sha256'] for _,_,row in archives):
        raise ValueError('Source changed during resource staging')
    if wb.inventory(Path(copy['destination']))!=copy['output_files'] or wb.inventory(Path(copy['source']))!=copy['source_files']:
        raise ValueError('Native database/source changed during resource staging')
    report=dict(schema=1,status='PASS_HOST_RESOURCE_PACKAGE_READBACK_RUNTIME_BLOCKED',
                native_database=str(Path(copy['destination'])),native_database_files=copy['output_files'],
                native_copy_result_sha256=wb.digest(native_run/'RESULT.json'),competition_uid=uid,host_nation_uid=793,
                bindings=bindings,archives=[dict(output=rel,output_sha256=efa_override.digest_bytes(data),**proof) for rel,data,proof in archives],
                required_limits=dict(substitutions=5,bench=12,windows=3,half_time_free=True),
                xml_subs_flag_scope='PARSER_CARRIER_ONLY_NOT_APPROVED_LIMITS;requires scoped native override',
                stock_tv_and_prize_zero_scope='DUPLICATE_FALLBACK_GUARD_ONLY;real approved TV model is mandatory',
                approved_tv_pool_gbp=2917700000,retained_team_uids=sorted(result['changed_team_uids']),calendar=slots,
                runtime_ready=False,installation_approved=False,game_accessed=False,
                blocking_runtime_gates=['Verified scoped5/12numeric getter adapter','Verified human/AI3window adapter and native series boundaries',
                    'Approved TV native unit conversion,schedule,credits and reload-safe receipts','Host init/reset and new COMP calendar actual FM proof',
                    'Other domestic/continental/world/reserve/international activity suppression','New career/SI/save/load/season acceptance'],
                outputs=wb.inventory(output))
    wb.dump_new(output/'RESULT.json',report)
    return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--native-run',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=prepare(a.native_run,a.output)
    print(json.dumps(dict(status=r['status'],archives=len(r['archives']),retained_clubs=len(r['retained_team_uids']),runtime_ready=False)))
