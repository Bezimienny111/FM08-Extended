"""Execute original load-time cache warmer and bind it to captured query sites."""
import argparse,json,os
from pathlib import Path
import pefile,capstone
import workbench as wb
import runtime_pair_checks as build

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    exe=wb.ROOT/'fm.exe';assert wb.digest(exe)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo/RankInfoWarmChecks.c'
    r5=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions/ram_d6c930.c'
    trace=wb.HERE/'runs/reputation-query-context-classification-20261202-a/RESULT.json';observed=json.loads(trace.read_text())
    assert len(observed['LoadWindows'])==6 and all(w['Rows']==11 and w['MaxOnly']==1 for w in observed['LoadWindows'])
    raw=pefile.PE(str(exe)).get_data(0xD6C930-0x400000,0x5A);md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    ins=list(md.disasm(raw,0xD6C930));assert sum(i.size for i in ins)==len(raw) and ins[-1].mnemonic=='ret'
    calls=[i for i in ins if i.mnemonic=='call'];assert len(calls)==2
    assert [(i.address+i.size,i.op_str) for i in calls]==[(0xD6C94F,'dword ptr [eax + 0x284]'),(0xD6C976,'dword ptr [edx + 0x284]')]
    for i in ins:
        if i.mnemonic.startswith('j'):assert i.operands[0].type==capstone.CS_OP_IMM and 0xD6C930<=i.operands[0].imm<0xD6C98A
        for op in i.operands:
            if op.type==capstone.CS_OP_MEM:assert op.mem.base or op.mem.index
    pins={str(p):wb.digest(p) for p in (exe,source,r5,trace,Path(__file__))};output.mkdir(exist_ok=False)
    fixture=output/'RankInfoWarmFixture.h';fixture.write_text('static const unsigned char warm_raw[]={'+','.join(map(str,raw))+'};',encoding='ascii')
    wb.dump_new(output/'RAW.json',dict(Start=0xD6C930,End=0xD6C98A,Hex=raw.hex(),Instructions=[dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    env=dict(os.environ,VSLANG='1033');env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')));env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'RankInfoWarmChecks.exe';build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/I'+str(output),'/Fo'+str(output/'RankInfoWarmChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    checked=json.loads(build.run([target],output/'checks.log'));assert checked['Cases']==4096 and checked['Failures']==0
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status=checked['Status'],Checks=checked,WholeOriginalFunction=True,ActualObservedLoadWindows=6,InputPins=pins,GameWrites=0,EngineCalls=0,
        Finding='Observed D6C94F/D6C976 sites only warm the getter cache;row counts/labels and getter return AL are not consumed by the warmer',
        Limits=['Owned callback writes caller-local buffers;original XML parsing/cache allocation is not executed',
                'This permits considering a narrowly scoped stock warmer during held load;not generic phase4 passthrough or native lifecycle integration',
                'Original row index contains uninitialized upper24bits;virtual BYTE array getter semantics must be preserved',
                'No proof that other load/annual consumers ignore counts;D6C8C0 and D6B900 do use row counts'])
    wb.dump_new(output/'RESULT.json',result);print(json.dumps(dict(Status=result['Status'],Checks=checked)))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();prepare(a.output)
