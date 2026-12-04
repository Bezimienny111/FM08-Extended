"""Bind original match-side reputation writers and execute them on owned data."""
import argparse,json,os
from pathlib import Path
import capstone,pefile
import workbench as wb
import runtime_pair_checks as build

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    exe=wb.ROOT/'fm.exe'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Exact original required')
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/MatchReputationInputChecks.c'
    r5=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    pins={str(p):wb.digest(p) for p in (exe,source,Path(__file__),*(r5/('ram_'+n+'.c') for n in ('6d8d20','d8fe80','402e90','6d4e40','b54570')))}
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    header=['typedef struct {unsigned offset,kind;} relocation;'];blocks=[]
    for name,start,end in [('home',0x6D90E7,0x6D9155),('away',0x6D91BD,0x6D9237),('team',0xD8FE80,0xD8FE8F),('club',0x402E90,0x402EAA)]:
        raw=pe.get_data(start-0x400000,end-start);ins=list(md.disasm(raw,start));calls=[]
        if sum(i.size for i in ins)!=len(raw):raise ValueError('Incomplete block')
        for i in ins:
            if i.mnemonic=='call':
                if i.operands[0].type!=capstone.CS_OP_IMM or i.operands[0].imm not in (0xD8FE80,0x402E90):raise ValueError('Unknown dependency')
                calls.append((i.address-start+1,int(i.operands[0].imm==0x402E90)))
            if i.mnemonic.startswith('j') and i.operands[0].type==capstone.CS_OP_IMM and not start<=i.operands[0].imm<=end:raise ValueError('Escaping branch')
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(map(str,raw))+'};')
        if calls:header.append('static const relocation '+name+'_calls[]={'+','.join('{%d,%d}'%c for c in calls)+'};')
        blocks.append(dict(Name=name,Start=start,End=end,Hex=raw.hex(),Calls=calls,Instructions=[dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    # These are original operand reads,not a replay of the complete quick simulator.
    consumers=[]
    for start,end in [(0x6D4E99,0x6D4EA9),(0xB54609,0xB5461D)]:
        raw=pe.get_data(start-0x400000,end-start);ins=list(md.disasm(raw,start))
        if sum(i.size for i in ins)!=len(raw):raise ValueError('Consumer instruction boundary differs')
        consumers.append(dict(Start=start,End=end,Hex=raw.hex(),Instructions=[dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    output.mkdir(parents=True,exist_ok=False);fixture=output/'MatchReputationInputFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    wb.dump_new(output/'RAW.json',dict(Blocks=blocks,StaticConsumerSlices=consumers))
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'MatchReputationInputChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/I'+str(output),'/Fo'+str(output/'MatchReputationInputChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    checks=json.loads(build.run([target],output/'checks.log'))
    if checks['failures'] or checks['cases']!=20902:raise ValueError('Owned original writer checks failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=checks['status'],Checks=checks,InputPins=pins,FixtureSha256=wb.digest(fixture),RawSha256=wb.digest(output/'RAW.json'),OwnedExeSha256=wb.digest(target),GameCalls=0,GameWrites=0,
        Finding='Match-side+28 is initialized from TEAM+70 reputation;nonfirst types have a minimum of trunc(parent-first-team reputation/4)',
        Limits=['Original writer slices and two getters run on owned objects;club list callback is an owned first-team lookup',
                'Does not identify actual simulation mode or materialized lineup of any completed match',
                'Quick simulator consumes this reputation field but its complete score/RNG logic is not executed',
                'No change to reputation,quick simulator,databases,packages or the running game'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();print(json.dumps(prepare(a.output)['Checks']))
