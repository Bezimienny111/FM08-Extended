"""Verify actual native eight-byte round-rank save/load/copy loops in owned x86."""
import argparse,json,os
from pathlib import Path
import xml.etree.ElementTree as ET
import capstone,pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(prototype,output):
    prototype=Path(prototype).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    path=prototype/'RESULT.json';report=json.loads(path.read_text());exe=wb.ROOT/'fm.exe'
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/RankArchiveChecks.c'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Pinned original required')
    pins={str(p):wb.digest(p) for p in (exe,path,source,Path(__file__))};cases=[]
    for f in report['files']:
        xml=Path(f['path'])
        if wb.digest(xml)!=f['sha256']:raise ValueError('Prototype changed')
        pins[str(xml)]=wb.digest(xml)
        for stage in ET.parse(xml).getroot().findall("list[@id='stages']/record"):
            if stage.get('type')!='cup':continue
            records=stage.findall("list[@id='rounds']/record/list[@id='ranking_levels']/record")
            roles={r.get('team'):r for r in records}
            if set(roles)!={'winner','loser'}:raise ValueError('Both actual rank roles required')
            cases.append([254,253,*[int(roles[role].get(k)) for k in ('current','high','low') for role in ('winner','loser')]])
    if len(cases)!=34:raise ValueError('All34 XML rounds required')
    header=['static const unsigned char archive_cases[][8]={'+','.join('{'+','.join(map(str,c))+'}' for c in cases)+'};']
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True;blocks=[]
    if pe.get_data(0xE17CEF-0x400000,2)!=bytes.fromhex('8bef'):raise ValueError('Original copy-loop EBP=EDI entry context differs')
    for name,start,end,target in [('save',0xE112E9,0xE11328,0xF451A0),('load',0xE11583,0xE115BD,0xF44CE0),('copy',0xE17CF4,0xE17D1C,None)]:
        raw=pe.get_data(start-0x400000,end-start);instructions=list(md.disasm(raw,start));patches=[]
        if sum(i.size for i in instructions)!=len(raw):raise ValueError('Original instruction boundary differs')
        for ins in instructions:
            if ins.mnemonic.startswith('j') and not start<=ins.operands[0].imm<end:raise ValueError('External branch refused')
            if ins.mnemonic=='call':
                if target is None or ins.operands[0].type!=capstone.CS_OP_IMM or ins.operands[0].imm!=target or ins.bytes[0]!=0xe8:raise ValueError('Unknown native call')
                patches.append(ins.address-start)
            for operand in ins.operands:
                if operand.type==capstone.CS_OP_MEM and not operand.mem.base and not operand.mem.index:raise ValueError('Absolute native data access refused')
        if len(patches)!=(4 if target else 0):raise ValueError('Exact original byte-call count required')
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(str(v) for v in raw)+'};')
        if target:header.append('static const unsigned '+name+'_calls[]={'+','.join(map(str,patches))+'};')
        blocks.append(dict(Name=name,Start=hex(start),End=hex(end),RawHex=raw.hex(),OwnedByteCallOffsets=patches,
            CopyEntryContext='EBP=EDI(source),established by original MOV atE17CEF' if name=='copy' else None))
    output.mkdir(parents=True,exist_ok=False);fixture=output/'RankArchiveFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    out=output/'RankArchiveChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(output),'/Fo'+str(output/'RankArchiveChecks.obj'),'/Fe'+str(out),source,'/link','kernel32.lib'],output/'build.log',env)
    checks=json.loads(build.run([out],output/'checks.log'))
    if checks['failures'] or checks['actual_xml_round_cases']!=34:raise ValueError('Native byte-loop checks failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=checks['status'],Checks=checks,InputPins=pins,NativeBlocks=blocks,ExeSha256=wb.digest(out),
        FixtureSha256=wb.digest(fixture),GameCalls=0,GameWrites=0,
        Limits=['Original small loops only,with owned byte stream;not full native archive/file parsing',
            'Fields51..58 save/load/copy preservation proven;does not implement old-save migration or undo old reputation bonuses'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--prototype',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.prototype,a.output)['Checks']))
