"""Pure GBP obligations by season; no native credits, receipts or invented final table."""
import argparse
from datetime import date
import hashlib
import json
from pathlib import Path
import ext_profile
import superleague_tv
import workbench as wb

MODEL=wb.HERE/'config/superleague_tv_approved_20261130.json'
SCHEDULE=wb.HERE/'config/superleague_tv_schedule_20261130.json'


def fingerprint(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,separators=(',',':'),ensure_ascii=True).encode('ascii')).hexdigest()


def validate(model,schedule):
    if (model.get('status')!='USER_APPROVED_SUPERLEAGUE_TV_MODEL_V1_NOT_NATIVE_CREDIT_IMPLEMENTATION' or
            model.get('currency')!='GBP' or model.get('clubs')!=20 or
            model.get('total_tv_pool_gbp')!=2917700000 or model.get('per_match_win_draw_bonus_gbp')!=0):
        raise ValueError('Approved one20club GBP model required')
    rows=model.get('rows',[])
    expected=[dict(position=i,equal_tv_gbp=88400000,facility_pool_equal_share_gbp=18005000,
        final_position_tv_gbp=(21-i)*3760000,annual_tv_gbp=106405000+(21-i)*3760000,win_draw_bonus_gbp=0) for i in range(1,21)]
    if rows!=expected:raise ValueError('Approved annual quotes differ')
    if (schedule.get('status')!='USER_APPROVED_12_EQUAL_INSTALLMENTS_AND_FINAL_MERIT_NOT_NATIVE_CREDITS' or
            (schedule.get('equal_installments'),schedule.get('season_start_month'),schedule.get('installment_day'))!=(12,7,1)):
        raise ValueError('Approved twelve monthly installments required')


def plan(world,season,competition,team_uids,model,schedule,final=None):
    validate(model,schedule)
    if (not isinstance(world,str) or not world.strip() or len(world)>256 or
            type(season) is not int or not 1<=season<=9998 or type(competition) is not int or not 0<competition<2147483647 or
            len(team_uids)!=20 or len(set(team_uids))!=20 or any(type(uid) is not int or not 0<uid<2147483647 for uid in team_uids)):
        raise ValueError('Explicit world/season/COMP and20 unique TEAM UIDs required')
    teams=sorted(team_uids)
    binding=dict(world=world,season=season,competition_uid=competition,team_uids=teams,
                 model=fingerprint(model),schedule=fingerprint(schedule))
    season_key=fingerprint(binding)
    installments=superleague_tv.allocate(106405000,[1]*12)
    events=[]
    def event(uid,kind,ordinal,due,amount):
        key=fingerprint(dict(season_key=season_key,team_uid=uid,kind=kind,ordinal=ordinal))
        return dict(event_id=key,team_uid=uid,kind=kind,ordinal=ordinal,due=due,amount_gbp=amount)
    for index,amount in enumerate(installments):
        month=(6+index)%12+1
        due=date(season+int(index>=6),month,1).isoformat()
        for uid in teams:events.append(event(uid,'EQUAL_TV',index+1,due,amount))
    final_binding=None
    if final is not None:
        if (final.get('completed') is not True or final.get('season')!=season or final.get('competition_uid')!=competition or
                len(final.get('ordered_team_uids',[]))!=20 or set(final['ordered_team_uids'])!=set(teams) or
                any(type(uid) is not int for uid in final['ordered_team_uids'])):
            raise ValueError('Completed matching full final standings required')
        ended=date.fromisoformat(final['completed_on'])
        if not date(season,7,1)<=ended<=date(season+1,6,30):raise ValueError('Completion outside season')
        final_binding=fingerprint(final)
        for index,uid in enumerate(final['ordered_team_uids']):
            events.append(event(uid,'FINAL_MERIT_TV',1,ended.isoformat(),model['rows'][index]['final_position_tv_gbp']))
    events.sort(key=lambda row:(row['due'],row['kind'],row['team_uid']))
    if sum(e['amount_gbp'] for e in events)!=(2917700000 if final else 2128100000):
        raise ValueError('Scheduled pool not conserved')
    return dict(schema=1,status='PASS_PURE_GBP_OBLIGATION_PLAN_NOT_NATIVE_CREDITS',binding=binding,season_key=season_key,
        final_standings_fingerprint=final_binding,final_standings_runtime_verified=False,events=events,
        total_obligations_gbp=sum(e['amount_gbp'] for e in events),merit_pending=final is None,
        runtime_ready=False,native_credits=0,receipts_implemented=False,
        prerequisite='Native bootstrap and paid-receipt proof required before any earlier obligation can be credited')


def prepare(native_run,season,output):
    native_run,output=Path(native_run).resolve(),Path(output).resolve()
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():raise ValueError('New Workbench/runs output required')
    source=native_run/'RESULT.json';native=ext_profile.read_json(source)
    if native.get('status')!='PASS_TECHNICAL_SUPERLEAGUE_COPY_NATIVE_READBACK_NOT_SI_OR_FM':raise ValueError('Native copy proof required')
    model,schedule=ext_profile.read_json(MODEL),ext_profile.read_json(SCHEDULE)
    if schedule['approved_annual_model_sha256']!=wb.digest(MODEL):raise ValueError('Approved annual model changed')
    result=plan('TECHNICAL_OFFLINE_FIXTURE_NOT_A_CAREER',season,native['new_comp_uid'],native['changed_team_uids'],model,schedule)
    result['file_pins']={str(p):wb.digest(p) for p in [source,MODEL,SCHEDULE,Path(__file__),Path(superleague_tv.__file__)]}
    if ext_profile.read_json(source)!=native or ext_profile.read_json(MODEL)!=model or ext_profile.read_json(SCHEDULE)!=schedule:
        raise ValueError('Planning inputs changed during read')
    output.mkdir(parents=True,exist_ok=False)
    wb.dump_new(output/'PLAN.json',result)
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--native-run',required=True);p.add_argument('--season',type=int,required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=prepare(a.native_run,a.season,a.output)
    print(json.dumps(dict(status=r['status'],obligations=len(r['events']),total_gbp=r['total_obligations_gbp'],merit_pending=r['merit_pending'],native_credits=0)))
