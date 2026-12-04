"""Read bounded refusal receipts;rejected receivers remain untrusted diagnostic values."""
import argparse,json,struct,sys
from pathlib import Path
CAPACITY=128;HEADER=48;EVENT=80;BYTES=HEADER+CAPACITY*EVENT

def decode(raw,sites):
    if len(raw)!=BYTES or len(sites)!=5 or len(set(sites))!=5:raise ValueError('Refusal layout/sites differ')
    v=struct.unpack_from('<12I',raw)
    abi,size,generation,count,overwritten,exhausted,*counts=v
    if (abi,size)!=(1,BYTES) or not generation or max(count,overwritten,exhausted,*counts)>0x7fffffff:raise ValueError('Invalid refusal header')
    if overwritten!=max(0,count-CAPACITY) or sum(counts)!=count+exhausted:raise ValueError('Refusal accounting differs')
    rows=[]
    for serial in range(max(1,count-CAPACITY+1),count+1):
        x=struct.unpack_from('<20I',raw,HEADER+((serial-1)%CAPACITY)*EVENT)
        seq,reason,line,gen,day,thread,caller,team,vtable,uid,fields,words,*stack=x
        if seq!=serial or reason>5 or fields>7 or words>8 or (reason and line!=sites[reason-1]):raise ValueError('Torn or foreign refusal receipt')
        rows.append(dict(Sequence=seq,Reason=reason,SourceLine=line,Generation=gen,PackedDate=day,Thread=thread,
            Caller=caller,Receiver=team,RawVtable=vtable,RawUid=uid,RawUidSigned=struct.unpack('<i',struct.pack('<I',uid))[0],
            ReadableFields=fields,RawStack=stack[:words]))
    return dict(Status='DECODED_REFUSAL_DIAGNOSTICS_NOT_CANONICAL_TEAM_ADMISSION',Generation=generation,Count=count,
        Overwritten=overwritten,Exhausted=exhausted,ReasonCounts=counts,Rows=rows,CompleteRefusalRetention=not overwritten and not exhausted)

def capture(pid,build,module,output):
    import workbench as wb
    build=Path(build).resolve();module=Path(module).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    report=json.loads((build/'BUILD.json').read_text())
    if report.get('RefusalExtension',{}).get('Bytes')!=BYTES or any(wb.digest(Path(p))!=h for p,h in report['Inputs'].items()):raise ValueError('Current refusal build required')
    sites=[int(x) for x in (build/'RefusalReasonSites.h').read_text().split('{')[1].split('}')[0].split(',')]
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE,native_class_bases
    reader=PrivateReadOnly(pid,module,report['CandidateNativeSha256'])
    try:
        main_address=reader.exports['fm08_reputation_events'];before=reader.read(main_address,36);main=struct.unpack('<9I',before)
        if main[:5]!=(1,753700,1,1,0):raise ValueError('Stable accepted observer required')
        address=reader.exports['fm08_reputation_refusals'];head=reader.read(address,HEADER);raw=reader.read(address,BYTES)
        result=decode(raw,sites);date=reader.u32(DATE)
        if raw[:HEADER]!=head or reader.read(address,HEADER)!=head or reader.read(main_address,36)!=before:raise ValueError('Observer changed;pause and retry')
        if result['Count']+result['Exhausted']!=main[7] or result['Generation']!=main[3]:raise ValueError('Accepted/refusal counters differ')
        for row in result['Rows']:
            vt=row['RawVtable'];row['StaticRtti']=None
            if row['ReadableFields']&2 and 0x400000<=vt<0x1c04000:
                try:row['StaticRtti']=native_class_bases(reader,vt)
                except ValueError as exc:row['StaticRttiError']=str(exc)
        if reader.u32(DATE)!=date or reader.read(main_address,36)!=before:raise ValueError('World changed')
        result.update(Pid=pid,PackedDate=date,AcceptedHeader=list(main),ModuleSha256=report['CandidateNativeSha256'],
            GameWrites=0,EngineCalls=0,Limits=['No receiver object dereferenced after event;only pinned-image RTTI for captured vtable may be read',
                'Refusals are explicit excluded attempts;not canonical TEAM records or proof of a game error',
                'Does not recover events rejected by the earlier installed observer'])
    finally:reader.close()
    output.mkdir(parents=True,exist_ok=False);(output/'refusals.bin').write_bytes(raw);wb.dump_new(output/'RESULT.json',result)
    return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pid',type=int,required=True);p.add_argument('--build',required=True);p.add_argument('--module',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=capture(a.pid,a.build,a.module,a.output);print(json.dumps({k:v for k,v in r.items() if k not in ('Rows','Limits')}))
