"""Check every retained accepted receiver chain against the raw ring;not all writes."""
import argparse,collections,json
from pathlib import Path
from reputation_observer_read import decode
import workbench as wb

def chains(events):
    groups=collections.defaultdict(list)
    for event in events:
        groups[(event['team_pointer'],event['typed_team_uid'])].append(event)
    rows=[]
    for (pointer,uid),values in sorted(groups.items()):
        for before,after in zip(values,values[1:]):
            if before['sequence']>=after['sequence'] or before['requested_word']!=after['old_reputation']:
                raise ValueError('Accepted chain discontinuity: '+str((uid,before['sequence'],after['sequence'])))
        rows.append(dict(Uid=uid,ReceiverPointer=pointer,Attempts=len(values),Kinds=sorted({v['team_kind'] for v in values}),
            FirstSequence=values[0]['sequence'],LastSequence=values[-1]['sequence'],
            FirstOld=values[0]['old_reputation'],LastRequested=values[-1]['requested_word']))
    return rows

def check(capture,output):
    capture=Path(capture).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    report=capture/'RESULT.json';raw=capture/'observer.bin'
    observed=json.loads(report.read_text());decoded=decode(raw.read_bytes())
    if any(observed[k]!=v for k,v in decoded.items()):raise ValueError('JSON differs from raw accepted ring')
    rows=chains(decoded['events'])
    output.mkdir(parents=True,exist_ok=False)
    result=dict(Status='PASS_RETAINED_ACCEPTED_CHAINS_CONTINUOUS_NOT_COMPLETE_WRITE_PROOF',
        Pid=observed['pid'],PackedDate=observed['packed_date'],AcceptedAttempts=len(decoded['events']),
        ReceiverChains=len(rows),UniqueUids=len({r['Uid'] for r in rows}),
        RefusedAttempts=decoded['refused'],Overwritten=decoded['overwritten'],BusyDrops=decoded['busy_drops'],
        MaximumAbsoluteDelta=max((abs(e['delta']) for e in decoded['events']),default=0),Rows=rows,
        InputPins={str(p):wb.digest(p) for p in (report,raw,Path(__file__),Path(__file__).with_name('reputation_observer_read.py'))},
        GameCalls=0,GameWrites=0,Limits=['Setter-entry continuity,not independent committed-store or terminal live-memory proof',
            'No claim of complete write capture where refusals,drops,overwrites or uninstrumented writers exist'])
    wb.dump_new(output/'RESULT.json',result)
    return {k:v for k,v in result.items() if k not in ('Rows','InputPins','Limits')}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--capture',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(check(a.capture,a.output)))
