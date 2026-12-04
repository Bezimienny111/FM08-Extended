"""Decode bounded rank-query context samples;these are not canonical COMP facts."""
import argparse
import json
import struct
from pathlib import Path
import workbench as wb

CAPACITY=4096
BYTES=80+CAPACITY*96
KEYS=('generation','load_phase','load_active','load_thread','load_epoch','native_token','thread','caller',
      'receiver','raw_competition_uid','raw_year','raw_type','raw_vtable','native_index','argument_pattern','cache_flags')
def signed(value):return value if value<0x80000000 else value-0x100000000

def decode(raw):
    if len(raw)!=BYTES:raise ValueError('Trace length differs')
    h=struct.unpack_from('<20I',raw)
    if h[:2]!=(1,BYTES) or h[2] not in (0,1) or h[3:5]!=(CAPACITY,32768) or h[5]:raise ValueError('Trace header/lock differs')
    counters=dict(zip(('remaining','probes','selected','records','busy_drops','refused','faults','changed','limited','capacity_drops','counter_exhausted'),h[9:]))
    if any(v>0x7FFFFFFF for v in counters.values()) or counters['remaining']>32768 or counters['counter_exhausted'] not in (0,1):raise ValueError('Trace counter range differs')
    if counters['records']>CAPACITY or counters['selected']>counters['probes'] or counters['limited']>counters['probes']//32768:raise ValueError('Impossible trace totals')
    rows=[];seen=set()
    for slot in range(CAPACITY):
        value=struct.unpack_from('<24I',raw,80+slot*96)
        if not value[0]:
            if any(value):raise ValueError('Uncommitted nonempty sample')
            continue
        version,hits=value[:2];key=value[2:18]
        if version>0x7FFFFFFF or version!=hits*2 or key in seen:raise ValueError('Sample version/hits/key differs')
        seen.add(key)
        hashed=2166136261
        for word in key:hashed=((hashed^word)*16777619)&0xFFFFFFFF
        if ((slot-(hashed&(CAPACITY-1)))&(CAPACITY-1))>=64:raise ValueError('Sample outside bounded probe chain')
        if key[9] not in (1301394,1301396,99000001) or key[10]>65535 or key[11]>255 or key[14]>3 or key[15]>3:raise ValueError('Raw sample bounds differ')
        first,last,cache_rows,cache_max,row_argument,max_argument=value[18:]
        cache_rows=signed(cache_rows);cache_max=signed(cache_max)
        if not(-128<=cache_rows<=127 and -128<=cache_max<=127):raise ValueError('Cached signed bytes differ')
        if key[14]!=(bool(row_argument)|bool(max_argument)<<1) or key[15]!=(bool(cache_rows)|int(cache_max>=0)<<1):raise ValueError('Argument/cache shape differs')
        fields=dict(zip(KEYS,key))
        for name in ('load_phase','load_active','native_index'):fields[name]=signed(fields[name])
        rows.append(dict(Slot=slot,Version=version,Hits=hits,Raw=fields,FirstDate=first,LastDate=last,
            CachedRows=cache_rows,CachedMaximum=cache_max,RowArgument=row_argument,MaximumArgument=max_argument))
    hits=sum(row['Hits'] for row in rows)
    if len(rows)!=counters['records'] or hits>counters['selected']:raise ValueError('Sample totals differ')
    missing=counters['selected']-hits-counters['changed']-counters['capacity_drops']
    if missing<0 or missing>counters['faults']+counters['refused']+counters['counter_exhausted']:raise ValueError('Unexplained selected sample loss')
    clean=not any(counters[k] for k in ('busy_drops','refused','faults','changed','limited','capacity_drops','counter_exhausted'))
    return dict(Status='DECODED_BOUNDED_RAW_QUERY_CONTEXTS_NOT_CANONICAL_ADMISSION',Enabled=bool(h[2]),LastGeneration=h[6],LastPhase=signed(h[7]),
        LastActive=signed(h[8]),Counters=counters,TotalSampleHits=hits,NoReportedDropsInMeasuredWindows=clean,Rows=rows,
        Limits=['Raw receiver/UID/vtable/year observations,not validated canonical objects or a generic stack unwind',
            'No chronology assumption between first/last dates: native load can restore an older clock',
            'Budget exhaustion omits subsequent calls until scalar generation/phase/active changes;reported counters qualify coverage',
            'These entry samples do not prove original getter success,XML parsing or committed sporting changes'])

def check_fixture(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    root=wb.HERE/'runs/reputation-rankinfo-trace-owned-20261202-b'
    report=json.loads((root/'RESULT.json').read_text(encoding='utf-8-sig'))
    if any(wb.digest(Path(p))!=h for p,h in report['InputPins'].items()):raise ValueError('Owned trace checks stale')
    fixture=root/'trace-fixture.bin'
    if wb.digest(fixture)!=report['FixtureSha256']:raise ValueError('Fixture hash differs')
    raw=fixture.read_bytes();r=decode(raw)
    assert r['TotalSampleHits']==report['Checks']['StressSelected'] and r['Counters']['busy_drops']==report['Checks']['StressBusyDrops']
    assert r['Counters']['faults']==1 and not r['NoReportedDropsInMeasuredWindows']
    used=next(row['Slot'] for row in r['Rows']);refusals=[]
    def reject(name,mutated):
        try:decode(mutated)
        except ValueError as exc:refusals.append(dict(Case=name,Reason=str(exc)))
        else:raise AssertionError('Accepted malformed '+name)
    reject('truncated',raw[:-1]);reject('extra-byte',raw+b'!')
    for name,offset,value in (('abi',0,2),('length',4,0),('held-lock',20,1),('capacity',12,4095),
        ('odd-record',80+used*96,1),('hits-version',80+used*96+4,0),('record-total',48,4097),
        ('shape',80+used*96+8+14*4,4)):
        mutated=bytearray(raw);struct.pack_into('<I',mutated,offset,value);reject(name,mutated)
    output.mkdir(exist_ok=False)
    wb.dump_new(output/'DECODED.json',r)
    result=dict(Status='PASS_TRACE_FIXTURE_DECODE_AND10_MALFORMED_REFUSALS',Rows=len(r['Rows']),Hits=r['TotalSampleHits'],Refusals=refusals,
        InputPins={str(p):wb.digest(p) for p in (fixture,root/'RESULT.json',Path(__file__))},ProcessAccess=False,GameWrites=0,
        Limits=['Owned fixture only;live export reader/build identity and actual FM entry installation remain pending'])
    wb.dump_new(output/'RESULT.json',result)
    return dict(Status=result['Status'],Rows=result['Rows'],Hits=result['Hits'],Refusals=len(refusals))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--check-fixture',type=Path,required=True);a=p.parse_args()
    print(json.dumps(check_fixture(a.check_fixture)))
