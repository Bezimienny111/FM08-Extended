"""Exercise original x86 podium predicates against actual prototype XML ranks."""
import argparse
import json
import os
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import capstone
import pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(prototype,output):
    prototype=Path(prototype).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    report_path=prototype/'RESULT.json';report=json.loads(report_path.read_text(encoding='utf-8-sig'))
    if report['status']!='ALL34_KO_AND3_LEAGUE_RANKING_XML_PROTOTYPE_NOT_PACKAGED_NOT_FM_PROVEN':raise ValueError('Wrong prototype')
    exe=wb.ROOT/'fm.exe'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Wrong EXE')
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/RankGateChecks.c'
    pins={str(p):wb.digest(p) for p in (exe,report_path,source,Path(__file__))};rows=[]
    for f in report['files']:
        p=Path(f['path'])
        if wb.digest(p)!=f['sha256']:raise ValueError('Prototype XML changed')
        pins[str(p)]=wb.digest(p);root=ET.parse(p).getroot()
        for stage in root.findall("list[@id='stages']/record"):
            index=int(stage.get('index'))
            if not index:continue
            rounds=stage.findall("list[@id='rounds']/record")
            if len(rounds)!=1:raise ValueError('One native round expected')
            records=rounds[0].findall("list[@id='ranking_levels']/record")
            roles={r.get('team'):r for r in records}
            if set(roles)!={'winner','loser'}:raise ValueError('Both rank roles required')
            matches=int(rounds[0].find("integer[@id='number_matches']").get('value'))
            for role in ('winner','loser'):
                r=roles[role];rows.append([int(r.get(k)) for k in ('current','high','low')]+[matches,index,int(roles['winner'].get('low'))])
    if len(rows)!=68:raise ValueError('Every actual prototype rank record required')
    header=['typedef struct { unsigned char current,high,low; unsigned matches,stage,winner_low; } rank_case;',
            'static const rank_case rank_cases[]={'+','.join('{'+','.join(map(str,row))+'}' for row in rows)+'};']
    raw_proofs=[]
    for name,start,end,width in [('common',0xe15470,0xe1549d,4),('third',0xe156bd,0xe156cc,1)]:
        raw=pe.get_data(start-0x400000,end-start);instructions=list(md.disasm(raw,start))
        if sum(i.size for i in instructions)!=len(raw):raise ValueError('Incomplete original boundary')
        branches=[]
        for ins in instructions:
            if ins.mnemonic.startswith('j'):
                if ins.op_str!='0xe15701':raise ValueError('Unexpected original branch target')
                branches.append(ins.address-start+(2 if width==4 else 1))
            elif ins.mnemonic not in ('mov','test','cmp'):raise ValueError('Non-predicate original instruction')
        if len(branches)!=(4 if name=='common' else 3):raise ValueError('Original branch count differs')
        header.append(f'static const unsigned char {name}_raw[]={{'+','.join(str(b) for b in raw)+'};')
        header.append(f'static const unsigned {name}_branches[]={{'+','.join(map(str,branches))+'};')
        raw_proofs.append(dict(name=name,start=hex(start),end=hex(end),bytes=raw.hex(),branch_immediate_offsets=branches,
                               changes='Only branch displacements retargeted to owned boolean return stubs'))
    output.mkdir(parents=True,exist_ok=False);fixture=output/'RankGateFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'RankGateChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
               '/I'+str(output),'/Fo'+str(output/'RankGateChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    checks=json.loads(build.run([target],output/'checks.log'))
    if checks['nonfinal_rank_records_without_podium']!=62 or checks['real_final_rank_records_eligible']!=6:raise ValueError('Original predicates differ')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(status=checks['status'],input_pins=pins,checks=checks,raw_predicates=raw_proofs,
                executable_sha256=wb.digest(target),fixture_sha256=wb.digest(fixture),game_calls=0,game_writes=0,
                limits=['Original predicate blocks only;not full E14FB0 or native XML parser execution',
                        'SF loser is refused by original two-match third-place precondition;true third-place award needs further native conditions',
                        'League-stage completion and source XML loading require FM tests;not shown by this predicate fixture'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--prototype',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.prototype,a.output)['checks']))
