"""Passive bounded readout of private AI diagnostics. Never changes FM.

Requires paused/stable authenticated loaded career. No observation is an offer
or renewal commit; incomplete attempt pairs and drops are reported explicitly.
"""
import argparse
from collections import Counter
from datetime import datetime,timezone
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'UefaModern'))
from private_readonly_process import PrivateReadOnly

CONTROL=44
HEADER=44
ATTEMPTS=128
EVENTS=4096
EVENT=52
EVENT_AT=HEADER+ATTEMPTS*40
BYTES=EVENT_AT+EVENTS*EVENT


def decode(control,raw):
    if len(control)!=CONTROL or len(raw)!=BYTES:raise ValueError('Invalid diagnostic byte length')
    abi,size,installed,gate,phase,generation,token,inflight,admission,transitions_bad,transitions=struct.unpack('<11I',control)
    if (abi,size,installed,gate,phase)!=(1,44,1,1,2) or not generation or not token or inflight:
        raise ValueError('Diagnostic not installed, generation not ready or call still in flight')
    a,size,enabled,gen,next_id,count,lock,busy,exhausted,invalid,overwritten=struct.unpack_from('<11I',raw)
    if (a,size,enabled,gen)!=(1,BYTES,1,generation) or lock or count>0x7fffffff:
        raise ValueError('Collector changed, busy or unconfigured')
    if overwritten!=max(0,count-EVENTS):raise ValueError('Invalid overwrite accounting')
    rows=[];groups={}
    for seq in range(max(1,count-EVENTS+1),count+1):
        x=struct.unpack_from('<13I',raw,EVENT_AT+((seq-1)%EVENTS)*EVENT)
        if x[0]!=seq or x[5]!=generation or x[2] not in (1,2) or x[3] not in (1,2) or x[12]!=1:
            raise ValueError('Invalid sequence, typed identity or generation')
        row=dict(Sequence=x[0],Attempt=x[1],Kind=x[2],Stage=x[3],RawEAX=x[4],AL=x[4]&255,
            Generation=x[5],Thread=x[6],Date=x[7],PersonUID=x[8],TeamUID=x[9],PersonPointer=x[10],ContextPointer=x[11])
        if not 0<x[8]<=0x7fffffff or not 0<x[9]<=0x7fffffff:raise ValueError('Invalid signed UID')
        rows.append(row);groups.setdefault(x[1],[]).append(row)
    attempts=[]
    for attempt,pair in groups.items():
        same=len({(r['Kind'],r['Thread'],r['PersonUID'],r['TeamUID'],r['ContextPointer']) for r in pair})==1
        complete=same and len(pair)==2 and [r['Stage'] for r in pair]==[1,2]
        result=next((r for r in reversed(pair) if r['Stage']==2),None)
        meaning='UNKNOWN'
        if result:
            if result['Kind']==1:
                meaning={252:'SCREEN_REJECTED_8EF1F0',253:'RAW_SCREEN_FD',254:'RAW_SCREEN_FE',255:'RAW_SCREEN_FF'}.get(result['AL'],'SCREEN_RESULT_NOT_OFFER')
            else:meaning={0:'PENDING_CANCELLED_NOT_PROOF_OF_RENEWAL_KIND',1:'PENDING_CONTINUED_NOT_COMMITTED'}.get(result['AL'],'RAW_PENDING_RESULT')
        attempts.append(dict(Attempt=attempt,CompletePair=complete,Meaning=meaning,Events=[r['Sequence'] for r in pair]))
    active=sum(struct.unpack_from('<I',raw,HEADER+i*40)[0]!=0 for i in range(ATTEMPTS))
    return dict(Status='PASSIVE_REAL_AI_DIAGNOSTIC_NOT_OFFER_OR_RENEWAL_COMMIT',Generation=generation,WorldToken=token,
        TotalEvents=count,Retained=len(rows),Overwritten=overwritten,BusyDrops=busy,Exhausted=exhausted,
        Invalid=invalid,AdmissionDrops=admission,InvalidTransitions=transitions_bad,Transitions=transitions,
        OutstandingAttempts=active,CompleteCoverage=(overwritten==busy==exhausted==invalid==admission==0),
        Summary=dict(Counter(r['Meaning'] for r in attempts)),Attempts=attempts,Events=rows)


def main():
    p=argparse.ArgumentParser();p.add_argument('--pid',required=True,type=int);p.add_argument('--build',required=True,type=Path);p.add_argument('--output',required=True,type=Path)
    args=p.parse_args();proof=json.loads((args.build/'RESULT.json').read_text(encoding='utf-8-sig'))
    if not proof.get('AiObservation'):raise ValueError('Not an AI-observer build')
    if args.output.exists():raise ValueError('Use a new output directory')
    r=PrivateReadOnly(args.pid,args.build/'Fm08UefaDraw.dll',proof['DllSha256'])
    try:
        ca,ea=r.exports['fm08_ai_control'],r.exports['fm08_ai_events']
        control=r.read(ca,CONTROL);raw=r.large(ea,BYTES)
        if control!=r.read(ca,CONTROL) or raw[:HEADER]!=r.read(ea,HEADER):raise ValueError('Diagnostic changed; pause and retry')
        result=decode(control,raw)
        if proof.get('DomesticPermitTrial'):
            installed=struct.unpack('<i',r.read(r.exports['fm08_private_domestic_permit_install_result'],4))[0]
            address=r.exports['fm08_domestic_permit_diagnostics']
            sample=r.read(address,44)
            if sample!=r.read(address,44):raise ValueError('Permit diagnostic changed during capture')
            x=struct.unpack('<11I',sample)
            if x[3]!=0:raise ValueError('Permit diagnostic sample busy')
            result['DomesticPermit']=dict(Installed=installed,ApprovedDecisions=x[0],NativeDeferred=x[1],Unresolved=x[2],
                LastSampleSerial=x[4],LastGeneration=x[5],LastDate=x[6],LastPersonUID=x[7],LastOwnerTeamUID=x[8],
                LastBuyerTeamUID=x[9],LastPolicyDecision=struct.unpack_from('<i',sample,40)[0],
                CurrentGenerationSample=(x[5]==result['Generation'] and x[4]>0),
                NativePermitGrantVerified=False,TransferCompletionVerified=False)
    finally:r.close()
    result.update(PID=args.pid,ModuleSHA256=proof['DllSha256'],UTC=datetime.now(timezone.utc).isoformat(),RemoteWrites=0,RemoteCalls=0)
    args.output.mkdir(parents=True)
    (args.output/'control.bin').write_bytes(control);(args.output/'events.bin').write_bytes(raw)
    (args.output/'RESULT.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k not in ('Attempts','Events')}))


if __name__=='__main__':main()
