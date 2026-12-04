"""Replay original annual reputation arithmetic for actual16 observed requests."""
import argparse,json,struct,os
from collections import Counter
from fractions import Fraction
from pathlib import Path
import pefile,capstone
import workbench as wb
import runtime_pair_checks as build
import reputation_observer_read as observer

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    prior=wb.HERE/'runs/reputation-diagnostic-finals-20261202-a/observer/RESULT.json';current=wb.HERE/'runs/reputation-diagnostic-rollover-2008-20261202-a/observer/RESULT.json'
    before=load(prior);roll=load(current)
    for p,o in ((prior,before),(current,roll)):
        assert observer.decode(p.with_name('observer.bin').read_bytes())['events']==o['events'] and not any(o[k] for k in ('overwritten','busy_drops','exhausted'))
    events=[e for e in roll['events'] if e['caller'] in (0xD7370F,0xD7373A)]
    assert len(events)==16 and [e['sequence'] for e in events]==list(range(50,66)) and len({(e['thread'],e['packed_date']) for e in events})==1
    assert all(e['raw54']==e['raw5c'] and e['signed60']!=1 for e in events)
    source_book=wb.HERE/'runs/reputation-diagnostic-save-f-20261202-a/decoded/section-4.json'
    tables=load(source_book)['Value']['CompletedDomesticTablesV1'];assert tables['CareerId']=='7a3c321b-6e62-40b7-8af2-b59fee327711'
    table=next(t for t in tables['Tables'] if (t['CompetitionUid'],t['Season'])==(11,2007));assert len(table['Rows'])==20
    ranks={r['TeamUid']:r['QualificationKey']+1 for r in table['Rows']};values={}
    for uid in ranks:
        chain=[e for e in before['events']+roll['events'][:49] if e['typed_team_uid']==uid]
        assert chain
        for a,b in zip(chain,chain[1:]):assert a['requested_word']==b['old_reputation']
        values[uid]=chain[-1]['requested_word']
    low,high=min(values.values()),max(values.values());assert (low,high)==(4842,9161)
    exe=wb.ROOT/'fm.exe';assert wb.digest(exe)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    addresses=[0x12A8F30,0x152DBD8,0x1230A14,0x15EDF50,0x12E0E7C];constants=[pe.get_data(v-0x400000,4) for v in addresses]
    assert [struct.unpack('<f',b)[0] for b in constants[:4]]==[100.0,15.0,10.0,90.0]
    scale=Fraction.from_float(struct.unpack('<f',constants[4])[0])
    def target(n,rank,minimum,span):return int(minimum+span*min(Fraction(90),max(Fraction(10),Fraction((n-rank+1)*100,n)-15))*scale)
    cases=[]
    for n in range(1,37):
        for rank in range(1,n+3):
            for minimum,span in ((0,0),(1000,9000),(2000,2500),(4842,4319),(8000,2000)):cases.append((n,rank,minimum,span,target(n,rank,minimum,span)))
    actual=[]
    for e in events:
        uid=e['typed_team_uid'];assert e['signed60']==ranks[uid] and e['old_reputation']==values[uid]
        wanted=target(20,ranks[uid],low,high-low);old=values[uid]
        requested=old+(wanted-old)//3 if wanted>old else old-(old-wanted)//4
        assert requested==e['requested_word'] and e['caller']==(0xD7370F if wanted>old else 0xD7373A)
        actual.append(dict(Uid=uid,Rank=ranks[uid],Old=old,Target=wanted,Requested=requested,Sequence=e['sequence']))
    header=['typedef struct {int count,rank,minimum,span,target;} target_case;','typedef struct {int rank,old,target,requested;} actual_case;',
        'static const target_case target_cases[]={'+','.join('{'+','.join(map(str,c))+'}' for c in cases)+'};',
        'static const actual_case actual_cases[]={'+','.join('{%d,%d,%d,%d}'%(c['Rank'],c['Old'],c['Target'],c['Requested']) for c in actual)+'};',
        'static const unsigned char constant_raw[5][4]={'+','.join('{'+','.join(map(str,b))+'}' for b in constants)+'};']
    blocks=[];operands=[];trunc_operand=None
    for name,start,end in [('target',0xD73664,0xD736E1),('trunc',0x112F26C,0x112F2E1),('up',0xD736EC,0xD73707),('down',0xD7371B,0xD73732)]:
        raw=pe.get_data(start-0x400000,end-start);ins=list(md.disasm(raw,start));assert sum(i.size for i in ins)==len(raw)
        for i in ins:
            if i.mnemonic.startswith('j'):assert i.operands[0].type==capstone.CS_OP_IMM and start<=i.operands[0].imm<=end
            if i.mnemonic=='call':assert name=='target' and i.operands[0].imm==0x112F26C;trunc_operand=i.address-start+1
            for op in i.operands:
                if op.type==capstone.CS_OP_MEM and not op.mem.base and not op.mem.index:
                    assert name=='target' and op.mem.disp in addresses and i.disp_size==4
                    operands.append((i.address-start+i.disp_offset,addresses.index(op.mem.disp)))
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(map(str,raw))+'};')
        blocks.append(dict(Name=name,Start=start,End=end,Hex=raw.hex(),Instructions=[dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    assert trunc_operand is not None and Counter(index for _,index in operands)=={0:1,1:1,2:2,3:2,4:1}
    header.extend(['enum {trunc_operand='+str(trunc_operand)+'};','static const struct {unsigned offset,index;} constant_operands[]={'+','.join('{%d,%d}'%x for x in operands)+'};'])
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualReputationTargetChecks.c'
    r5=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions/ram_d734c0.c'
    pins={str(p):wb.digest(p) for p in (Path(__file__),source,exe,r5,prior,prior.with_name('observer.bin'),current,current.with_name('observer.bin'),source_book)}
    output.mkdir(exist_ok=False);fixture=output/'AnnualReputationTargetFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    wb.dump_new(output/'RAW.json',dict(Blocks=blocks,ConstantAddresses=addresses,ConstantHex=[b.hex() for b in constants],Relocations=operands))
    env=dict(os.environ,VSLANG='1033');env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')));env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target_exe=output/'AnnualReputationTargetChecks.exe';build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/I'+str(output),'/Fo'+str(output/'AnnualReputationTargetChecks.obj'),'/Fe'+str(target_exe),source,'/link','kernel32.lib'],output/'build.log',env)
    checked=json.loads(build.run([target_exe],output/'checks.log'));assert not checked['failures'] and checked['actual_annual_requests']==16
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status=checked['status'],Checks=checked,CareerId=tables['CareerId'],Season=2007,CompetitionUid=11,TableTeams=20,Minimum=low,Maximum=high,
        ActualRequests=actual,Directions=dict(Counter('increase' if e['caller']==0xD7370F else 'decrease' for e in events)),InputPins=pins,
        GameCalls=0,GameWrites=0,Limits=['Original target and update arithmetic only;not whole D734C0 list traversal or eligibility callbacks','Sixteen actual captured setters are one same-thread consecutive run;four absent setters have no inferred reason here','Preserves legitimate annual changes,including Liverpool9161->8891;no clamp or suppression introduced'])
    wb.dump_new(output/'RESULT.json',result);print(json.dumps({k:result[k] for k in ('Status','Checks','Directions','Minimum','Maximum')}))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();prepare(a.output)
