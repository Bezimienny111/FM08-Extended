"""Bind every actual first-season UEFA match to one club/date publication per side."""
import argparse,json,struct
from collections import Counter,defaultdict
from pathlib import Path
import era_consumer
import runtime_pair_checks as build
import reputation_observer_read as observer
import workbench as wb

def check(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-Diagnostics'
    dp=package/'uefa-deployment.json';deployment=load(dp);controller=package/deployment['Helper']['Path']
    if wb.digest(controller)!=era_consumer.BASE_SHA or deployment['Helper']['Sha256']!=era_consumer.BASE_SHA:raise ValueError('Actual controller required')
    prior=wb.HERE/'runs/reputation-diagnostic-save-f-20261202-a';preserved=load(prior/'PRESERVED.json');summary=load(prior/'SUMMARY.json')
    save=Path(preserved['PreservedSave']);companion=save.parent/'.fm08-uefa'/(preserved['SaveSha256']+'.uefa')
    if wb.digest(save)!=preserved['SaveSha256'] or wb.digest(companion)!=preserved['CompanionSha256']:raise ValueError('Protected matched F changed')
    observed=wb.HERE/'runs/reputation-diagnostic-finals-20261202-a/observer/RESULT.json';raw=observed.with_name('observer.bin');o=load(observed)
    if observer.decode(raw.read_bytes())['events']!=o['events'] or o['count']!=4072 or any(o[k] for k in ('overwritten','busy_drops','exhausted')):raise ValueError('Complete actual accepted first-season ring required')
    if summary['CareerId']!='7a3c321b-6e62-40b7-8af2-b59fee327711':raise ValueError('Wrong career')
    source=wb.HERE/'runtime/Reputation/ReadClosedScoreArchive.cs'
    files=(Path(__file__),Path(observer.__file__),source,dp,controller,save,companion,prior/'PRESERVED.json',prior/'SUMMARY.json',observed,raw)
    pins={str(p):wb.digest(p) for p in files};output.mkdir(exist_ok=False)
    checker=era_consumer.build_check(source,output/'reader',controller)
    build.run([era_consumer.DOTNET,checker,save,dp,output/'closed'],output/'managed.log')
    closed=load(output/'closed/RESULT.json');archive=(output/'closed/archive.bin').read_bytes()
    if closed['CareerId']!=summary['CareerId'] or closed['WireRefusals']!=15 or closed['ArchiveSha256']!=wb.digest(output/'closed/archive.bin'):raise ValueError('Actual closure consumer differs')
    if struct.unpack_from('<4i',archive)!=(1,50416,2007,951):raise ValueError('Complete first-season packet required')
    events=defaultdict(list)
    for e in o['events']:
        if e['caller']==0x7E245B:events[(e['packed_date'],e['typed_team_uid'])].append(e)
    expected=[];rows=[];counts=Counter();violations=[]
    for s in closed['Rows']:
        category='phase' if s['Stage']==0 else 'main_knockout' if s['Stage']<6 else 'qualification';counts[category]+=1
        seq=[]
        for uid in (s['HomeUid'],s['AwayUid']):
            k=(s['NativeDate'],uid);expected.append(k);pub=events[k]
            if len(pub)!=1 or any(e['team_kind']!=0 for e in pub):violations.append(dict(Match=s,Uid=uid,PublicationSequences=[e['sequence'] for e in pub]))
            seq.extend(e['sequence'] for e in pub)
        rows.append(dict(**s,Category=category,PublicationSequences=seq))
    if dict(counts)!={'qualification':420,'phase':396,'main_knockout':135}:raise ValueError('Actual phase coverage differs')
    details=dict(Matches=951,ClubDates=len(expected),DistinctClubDates=len(set(expected)),CountHistogram=dict(Counter(len(events[k]) for k in expected)),Violations=violations)
    wb.dump_new(output/'MULTIPLICITY.json',details)
    if violations or len(set(expected))!=1902 or len({v for r in rows for v in r['PublicationSequences']})!=1902:raise ValueError('Missing/duplicate/ambiguous native publication;exact facts preserved')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status='PASS_ALL951_ACTUAL_UEFA_MATCHES1902_DISTINCT_CLUB_DATE_PUBLICATIONS',CareerId=closed['CareerId'],Season=2007,
        MatchCounts=dict(counts),DistinctPublicationEvents=1902,CountHistogram=details['CountHistogram'],WireRefusals=15,
        ArchiveSha256=closed['ArchiveSha256'],SourceFullSha256=closed['SourceFullSha256'],Rows=rows,InputPins=pins,
        ActualControllerProofSha256=wb.digest(output/'closed/RESULT.json'),ProcessAccess=False,GameWrites=0,
        Limits=['Date+TEAM UID binding,not an independent native match identifier trace or all domestic fixtures',
                'Actual closure validation rebuilds complete expected coverage from frozen Full/annual plan and verifies the ledger;not a replay of match scores/RNG',
                'Accepted club ring has no loss;excluded national-team attempts remain outside the scope',
                'This extends first corrected-season publication coverage;does not replace the second-season final or cold-load checks'])
    wb.dump_new(output/'RESULT.json',result)
    print(json.dumps({k:result[k] for k in ('Status','MatchCounts','DistinctPublicationEvents','CountHistogram','WireRefusals')}));return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();check(a.output)
