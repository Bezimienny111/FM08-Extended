"""Run original cup rank-field parser and rank-action writer in owned x86 memory."""
import argparse,json,os
from pathlib import Path
import xml.etree.ElementTree as ET
import capstone,pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(prototype,output):
    prototype=Path(prototype).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    report=prototype/'RESULT.json';r=json.loads(report.read_text(encoding='utf-8-sig'))
    if r['status']!='ALL34_KO_AND3_LEAGUE_RANKING_XML_PROTOTYPE_NOT_PACKAGED_NOT_FM_PROVEN':raise ValueError('Reviewed prototype required')
    exe=wb.ROOT/'fm.exe';source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/RankParserChecks.c'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Pinned original PE required')
    pins={str(p):wb.digest(p) for p in (exe,source,Path(__file__),report)};cases=[]
    for f in r['files']:
        path=Path(f['path'])
        if wb.digest(path)!=f['sha256']:raise ValueError('Prototype XML changed')
        pins[str(path)]=wb.digest(path)
        root=ET.parse(path).getroot()
        for stage in root.findall("list[@id='stages']/record"):
            league=stage.get('type')=='league'
            rows=stage.findall("list[@id='ranking_levels']/record") if league else stage.findall("list[@id='rounds']/record/list[@id='ranking_levels']/record")
            if len(rows)!=(36 if league else 2):raise ValueError('All rank records required')
            for record in rows:
                team=int(record.get('team')) if league else {'winner':0,'loser':1}[record.get('team')]
                values=[int(record.get(k)) for k in ('current','high','low')]
                if not all(0<=v<128 for v in values):raise ValueError('Explicit signed-byte ranks required')
                cases.append([int(league),team,*values])
    if len(cases)!=176:raise ValueError('68 KO and108 league records required')
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    blocks=[];calls=[]
    header=['typedef struct { unsigned league,team; unsigned char current,high,low; } rank_case;',
        'static const rank_case rank_cases[]={'+','.join('{'+','.join(map(str,row))+'}' for row in cases)+'};',
        'typedef struct { unsigned offset,target; } call_patch;']
    for name,start,end in [('parser',0xE10B60,0xE10C4D),('writer',0xE0BC50,0xE0BCCB)]:
        raw=pe.get_data(start-0x400000,end-start);instructions=list(md.disasm(raw,start))
        if sum(i.size for i in instructions)!=len(raw) or instructions[-1].mnemonic!='ret' or instructions[-1].op_str!='0x10':
            raise ValueError('Original whole-function boundary/RET16 differs')
        patches=[]
        for ins in instructions:
            if ins.mnemonic.startswith('j'):
                if len(ins.operands)!=1 or ins.operands[0].type!=capstone.CS_OP_IMM or not start<=ins.operands[0].imm<end:
                    raise ValueError('External original branch refused')
            if ins.mnemonic=='call':
                if ins.operands[0].type==capstone.CS_OP_IMM:
                    target=ins.operands[0].imm;allowed=(0xF4C2E0,0xF4C250,0xF5BD60,0xE0BC50) if name=='parser' else (0xF479E0,)
                    if target not in allowed or ins.size!=5 or ins.bytes[0]!=0xe8:raise ValueError('Unreviewed native call')
                    patches.append(dict(offset=ins.address-start,target=target))
                elif name!='writer' or ins.op_str!='dword ptr [eax]':raise ValueError('Unexpected indirect call')
            for operand in ins.operands:
                if operand.type==capstone.CS_OP_MEM and not operand.mem.base and not operand.mem.index:
                    raise ValueError('Absolute native data access refused')
        if name=='parser':
            if len(patches)!=10:raise ValueError('Original parser call count changed')
            calls=patches;header.append('static const call_patch parser_calls[]={'+','.join('{'+str(p['offset'])+','+str(p['target'])+'}' for p in patches)+'};')
        else:
            if len(patches)!=1:raise ValueError('Original writer allocator count changed')
            header.append('static const unsigned writer_allocator_call='+str(patches[0]['offset'])+';')
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(str(v) for v in raw)+'};')
        blocks.append(dict(name=name,start=hex(start),end=hex(end),raw_hex=raw.hex(),ret_bytes=16,owned_call_patches=patches))
    output.mkdir(parents=True,exist_ok=False);fixture=output/'RankParserFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'RankParserChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(output),'/Fo'+str(output/'RankParserChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    checks=json.loads(build.run([target],output/'checks.log'))
    if checks['failures'] or checks['xml_attribute_fixtures']!=176:raise ValueError('Actual native field checks failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=checks['status'],Checks=checks,InputPins=pins,NativeBlocks=blocks,FixtureSha256=wb.digest(fixture),
        ExeSha256=wb.digest(target),GameCalls=0,GameWrites=0,
        Limits=['Original E10B60 field parser only;attribute presence/select/byte extraction supplied by owned XML fixture stubs',
            'Original E0BC50 rank-action writer allocates/appends only to owned buffers/vtable;no FM memory or native allocator called',
            'Numeric108 league-attribute fixtures test writer argument order only;actual league parser DCDDC0 is NOT executed',
            'Does not execute full XML list parsing/round normalization/league completion;fresh FM test still required'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--prototype',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.prototype,a.output)['Checks']))
