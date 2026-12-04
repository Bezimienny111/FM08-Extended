"""Decode a bounded setter-entry ring; optional hash-pinned process reads only."""
import argparse
from collections import Counter
from datetime import datetime,timezone
import json
from pathlib import Path
import struct
import sys

CAPACITY=8192
HEADER=36
EVENT_BYTES=92
STATE_BYTES=HEADER+CAPACITY*EVENT_BYTES

def decode(raw):
    if len(raw)!=STATE_BYTES:raise ValueError('Observer size differs')
    abi,size,enabled,generation,lock,count,busy,refused,exhausted=struct.unpack_from('<9I',raw)
    if (abi,size,enabled,lock)!=(1,STATE_BYTES,1,0) or not generation or max(count,busy,refused,exhausted)>0x7fffffff:
        raise ValueError('Observer header invalid, disabled, busy or counters exhausted')
    events=[]
    for serial in range(max(1,count-CAPACITY+1),count+1):
        at=HEADER+((serial-1)%CAPACITY)*EVENT_BYTES
        v=struct.unpack_from('<23I',raw,at)
        if v[0]!=serial or v[1]!=generation or not 1<=v[6]<=0x7fffffff or v[14]>8 or v[12]>0xffff:
            raise ValueError('Torn, foreign-generation or malformed event')
        if v[12]!=(v[13]&0xffff) or v[11]>0xffff:raise ValueError('Native word argument differs')
        signed60=struct.unpack_from('<i',raw,at+40)[0]
        if not -128<=signed60<=127:raise ValueError('Invalid signed byte')
        events.append(dict(sequence=serial,generation=v[1],packed_date=v[2],thread=v[3],caller=v[4],
                           team_pointer=v[5],typed_team_uid=v[6],team_kind=v[7],raw54=v[8],raw5c=v[9],signed60=signed60,
                           old_reputation=v[11],requested_word=v[12],raw_argument=v[13],
                           raw_stack=list(v[15:15+v[14]]),delta=v[12]-v[11]))
    return dict(status='DECODED_SETTER_ENTRY_ATTEMPTS_NOT_COMMITTED_WRITES',generation=generation,count=count,
                retained=len(events),overwritten=max(0,count-CAPACITY),busy_drops=busy,refused=refused,exhausted=exhausted,
                complete_capture=max(0,count-CAPACITY)==busy==refused==exhausted==0,
                callers=dict(Counter(f'{e["caller"]:08X}' for e in events)),events=events)

def capture(pid,build,module,output):
    # Import platform-specific process access only for an explicitly requested capture.
    import workbench as wb
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    report=json.loads((build/'BUILD.json').read_text(encoding='utf-8-sig'))
    if report['Status']!='PRIVATE_REPUTATION_OBSERVER_COMPILED_NOT_DEPLOYED_NOT_FM_PROVEN':raise ValueError('Wrong observer build')
    for p,h in report['Inputs'].items():
        if wb.digest(Path(p))!=h:raise ValueError('Observer build inputs changed')
    reader=PrivateReadOnly(pid,module,report['CandidateNativeSha256'])
    try:
        if reader.u32(reader.exports['fm08_reputation_install_result'])!=1:raise ValueError('Observer not installed')
        address=reader.exports['fm08_reputation_events'];date=reader.u32(DATE)
        before=reader.read(address,HEADER);raw=reader.large(address,STATE_BYTES)
        if before!=raw[:HEADER] or before!=reader.read(address,HEADER):raise ValueError('Observer changing;pause and retry')
        decoded=decode(raw)
        if date!=reader.u32(DATE):raise ValueError('Date changed during capture')
        # Authenticate the actual 5-byte entry branch and untouched store/RET4.
        entry=reader.read(0xc9cfa0,12)
        if entry[0]!=0xe9 or entry[5:]!=bytes.fromhex('66894170c20400'):raise ValueError('Unexpected setter patch')
        destination=(0xc9cfa5+struct.unpack_from('<i',entry,1)[0])&0xffffffff
        pe_size=reader.u32(reader.base+reader.u32(reader.base+0x3c)+0x50)
        if not reader.base<=destination<reader.base+pe_size:raise ValueError('Entry does not target pinned module')
        decoded.update(pid=pid,utc=datetime.now(timezone.utc).isoformat(),packed_date=date,module_sha256=report['CandidateNativeSha256'],
                       setter_branch_destination=destination,remote_reads=reader.reads,remote_bytes=reader.bytes_read,
                       remote_writes=0,remote_calls=0)
    finally:reader.close()
    output=output.resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run capture directory required')
    output.mkdir(parents=True,exist_ok=False);(output/'observer.bin').write_bytes(raw)
    wb.dump_new(output/'RESULT.json',decoded)
    return {k:v for k,v in decoded.items() if k!='events'}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pid',type=int,required=True)
    p.add_argument('--build',type=Path,required=True);p.add_argument('--module',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    print(json.dumps(capture(a.pid,a.build,a.module,a.output)))
