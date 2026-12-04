"""Bind retained native phase scores to club/date reputation publication counts."""
import argparse,base64,json
from collections import defaultdict,Counter
from datetime import date
from pathlib import Path
import workbench as wb
import reputation_observer_read as observer

def check(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    run=wb.HERE/'runs/reputation-diagnostic-finals-20261202-a';save=wb.HERE/'runs/reputation-diagnostic-save-d-20261202-a'
    observed=run/'observer/RESULT.json';raw=observed.with_name('observer.bin')
    saved_facts=save/'decoded/section-5.json';schedule=save/'decoded/section-2.json'
    final_report=run/'FINAL_REPUTATION_PASS.json';completed=run/'COMPLETED_KO.json'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    o=load(observed);decoded=observer.decode(raw.read_bytes())
    if decoded['events']!=o['events'] or o['overwritten'] or o['busy_drops'] or o['exhausted']:raise ValueError('Full accepted raw ring required')
    final=load(final_report);summary=load(save/'SUMMARY.json')
    if summary['CareerId']!='7a3c321b-6e62-40b7-8af2-b59fee327711' or final['Pid']!=o['pid'] or o['count']!=4072:raise ValueError('Actual corrected full-season chain required')
    captures=load(saved_facts)['Value']['NativeModernFinancialFactsV1']['Captures'];scores=[];facts=[]
    for ci,uid,total in ((0,1301394,144),(1,1301396,144),(2,99000001,108)):
        rows=[x for x in captures if x['Kind']==3 and x['Cup']==ci and x['Season']==2007]
        if len(rows)!=1:raise ValueError('One actual frozen ranking source required')
        cap=rows[0];binary=base64.b64decode(cap['Facts'],validate=True)
        import hashlib
        if hashlib.sha256(binary).hexdigest()!=cap['FactsSha256'].lower():raise ValueError('Frozen fact hash differs')
        f=json.loads(binary);part=f['Inputs']['PhaseScores'];canonical=f['Inputs']['Canonical']
        if f['Cup']!=ci or f['Kind']!=3 or f['Season']!=2007 or len(part)!=total or len(set(canonical))!=36:raise ValueError('Complete actual phase score set required')
        for s in part:
            if (s['CompetitionUid'],s['Season'],s['Stage'])!=(uid,2007,0) or s['HomeUid'] not in canonical or s['AwayUid'] not in canonical or s['HomeUid']==s['AwayUid']:raise ValueError('Foreign native score')
        facts.append(dict(Cup=uid,FactsSha256=cap['FactsSha256'],ScoreArchiveSha256=f['Inputs']['ScoreArchiveSha256'],Scores=total))
        scores.extend(part)
    fixtures=load(schedule)['Value']['Fixtures']
    key=lambda x:(x.get('CompetitionUid') or x['Key']['Stage']['CompetitionUid'],x['HomeUid'],x['AwayUid'])
    actual={key(s):s for s in scores};planned={key(s):s for s in fixtures}
    if len(actual)!=396 or len(planned)!=396 or set(actual)!=set(planned):raise ValueError('Actual oriented score/schedule coverage differs')
    events=defaultdict(list)
    for e in o['events']:
        if e['caller']==0x7E245B:events[(e['packed_date'],e['typed_team_uid'])].append(e)
    expected=[];rows=[];rescheduled=[]
    for identity,s in actual.items():
        dt=date.fromisoformat(planned[identity]['Date']);scheduled=dt.year<<16|(dt-date(dt.year,1,1)).days
        if s['NativeDate']!=scheduled:rescheduled.append(dict(Cup=s['CompetitionUid'],HomeUid=s['HomeUid'],AwayUid=s['AwayUid'],ScheduledDate=planned[identity]['Date'],ActualNativeDate=s['NativeDate']))
        sequences=[]
        for uid in (s['HomeUid'],s['AwayUid']):
            k=(s['NativeDate'],uid);expected.append(k);pub=events[k]
            if len(pub)!=1 or pub[0]['team_kind']!=0:raise ValueError('Club/date publication missing,duplicated or foreign')
            sequences.append(pub[0]['sequence'])
        rows.append(dict(**s,PublicationSequences=sequences))
    if len(set(expected))!=792 or len({v for r in rows for v in r['PublicationSequences']})!=792:raise ValueError('Ambiguous club/date or reused event')
    finals=[]
    for c in load(completed)['Rows']:
        if c['Stage']!=5:continue
        t=c['Ties'][0]
        for role in ('Winner','Loser'):
            uid=t[role+'Uid'];pub=events[(131596429,uid)]
            podium=[e for e in o['events'] if e['typed_team_uid']==uid and e['packed_date']==131596429 and e['caller'] in (0xC5EA7B,0xC5EA90) and e['raw_stack'][4] in (0x868A81,0x869A97)]
            if len(pub)!=1 or len(podium)!=(pub[0]['requested_word']<c['Prestige']*500):raise ValueError('Final publication/podium multiplicity differs')
            finals.append(dict(Cup=c['Cup'],Role=role,Uid=uid,PublicationSequence=pub[0]['sequence'],PodiumSequences=[p['sequence'] for p in podium]))
    if len(finals)!=6 or sum(len(x['PodiumSequences']) for x in finals)!=4:raise ValueError('All actual final roles required')
    files=(observed,raw,saved_facts,schedule,final_report,completed,save/'SUMMARY.json',Path(__file__),Path(observer.__file__))
    result=dict(Status='PASS_ALL396_PHASE_ACTUAL_DATE_UID_PUBLICATIONS_AND3_FINALS_MULTIPLICITY',CareerId=summary['CareerId'],Season=2007,PhaseFixtures=396,
        PhaseClubDates=792,DistinctPublicationEvents=792,CountHistogram=dict(Counter(len(events[k]) for k in expected)),Facts=facts,Rescheduled=rescheduled,Rows=rows,Finals=finals,
        InputPins={str(p):wb.digest(p) for p in files},GameCalls=0,GameWrites=0,
        Limits=['Date+TEAM UID binding,not an independent native match-identifier trace;does not enumerate all domestic fixtures',
            'Accepted club setter ring has no loss;excluded national-team attempts are outside this count',
            'Phase score facts are matched-save retained native facts;does not execute matches or prove simulation detail mode',
            'Qualifiers and nonfinal KO match-by-match multiplicity require actual dates;no dates guessed from XML or original schedule'])
    output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'RESULT.json',result)
    print(json.dumps({k:result[k] for k in ('Status','PhaseFixtures','PhaseClubDates','DistinctPublicationEvents','CountHistogram','Rescheduled')}))
    return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();check(a.output)
