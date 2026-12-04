"""Pin and execute selected original virtual-player reputation arithmetic."""
import argparse,json,os,struct
from fractions import Fraction
from pathlib import Path
import capstone,pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    exe=wb.ROOT/'fm.exe'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Exact original FM required')
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/VirtualStrengthChecks.c'
    old=wb.ROOT/'FmLauncher/data/research/NEW_PLAYER_GENERATION_20261112/evidence'
    original=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions/ram_90d7a0.c'
    pins={str(p):wb.digest(p) for p in (exe,source,original,old/'ram_90d7a0.bin',old/'ram_90d7a0.asm',Path(__file__))}
    if pe.get_data(0x90d7a0-0x400000,2944)!=(old/'ram_90d7a0.bin').read_bytes():raise ValueError('Earlier native function bytes differ')
    header=[];proofs=[];combined=[]
    for name,start,end in [('base',0x90de1c,0x90de32),('combined',0x90de54,0x90de9e),('clamp',0x90e0f4,0x90e134),('trunc',0x112f26c,0x112f2e1)]:
        raw=pe.get_data(start-0x400000,end-start);ins=list(md.disasm(raw,start))
        if sum(i.size for i in ins)!=len(raw):raise ValueError('Incomplete original instruction boundary')
        for i in ins:
            if i.mnemonic.startswith('j') and not start<=int(i.op_str,16)<=end:raise ValueError('Escaping branch')
            if i.mnemonic=='call' and (name!='combined' or i.address!=0x90de6b or i.op_str!='0x112f26c'):raise ValueError('Unreviewed native call')
        if name=='combined':combined=ins
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(map(str,raw))+'};')
        proofs.append(dict(Name=name,Start=start,End=end,BytesHex=raw.hex(),Instructions=[dict(Address=i.address,Bytes=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    # Only the two original absolute constant operands and conversion CALL move.
    if [(i.address,i.op_str) for i in combined if i.mnemonic in ('fmul','fadd')]!=[(0x90de5f,'qword ptr [0x154f4c0]'),(0x90de65,'qword ptr [0x1528608]')]:raise ValueError('Expected native constants differ')
    scale=pe.get_data(0x154f4c0-0x400000,8);offset=pe.get_data(0x1528608-0x400000,8)
    scale_value=struct.unpack('<d',scale)[0];offset_value=struct.unpack('<d',offset)[0]
    if scale_value!=0.014 or offset_value!=30:raise ValueError('Unexpected original constants')
    for name,raw in [('scale',scale),('offset',offset)]:header.append('static const unsigned char '+name+'_raw[]={'+','.join(map(str,raw))+'};')
    header.extend(['enum { scale_operand=13,offset_operand=19,trunc_operand=24 };',
        'static const short expected_trunc[]={'+','.join(str(int(Fraction.from_float(scale_value)*r+Fraction.from_float(offset_value))) for r in range(10001))+'};',
        'static const unsigned example_reps[]={1500,2000,2500,3500,4000,4500,5500,8205,9899,9908,9979,10000};'])
    output.mkdir(parents=True,exist_ok=False);fixture=output/'VirtualStrengthFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    wb.dump_new(output/'RAW.json',proofs)
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'VirtualStrengthChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(output),'/Fo'+str(output/'VirtualStrengthChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    reports=[json.loads(line) for line in build.run([target],output/'checks.log').splitlines() if line.startswith('{')]
    if len(reports)!=2 or reports[1]['reputation_inputs']!=10001:raise ValueError('Owned evidence absent')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=reports[1]['status'],Checks=reports[1],Examples=reports[0]['examples'],InputPins=pins,
        RawProofSha256=wb.digest(output/'RAW.json'),FixtureSha256=wb.digest(fixture),OwnedExeSha256=wb.digest(target),
        GameCalls=0,GameWrites=0,Limits=['Exact original arithmetic and x87 truncation helper only;not whole90D7A0 or actual context selection',
            'Noise values enumerated0..39;native RNG was not invoked',
            'Examples omit optional competition blending,role/age reductions and donor-template paths',
            'Does not prove virtual players appeared in a specific match or explain simplified simulation by itself'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.output);print(json.dumps({k:v for k,v in r.items() if k not in ('InputPins',)}))
