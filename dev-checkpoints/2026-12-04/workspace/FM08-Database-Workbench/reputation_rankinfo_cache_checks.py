"""Exercise original cached rank-info paths and annual-clear slices in owned x86."""
import argparse,json,os,struct
from pathlib import Path
import capstone,pefile
import runtime_pair_checks as build
import workbench as wb
from reputation_ranking_prototype import CUPS,QUAL_ROUNDS

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    exe=wb.ROOT/'fm.exe';source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/RankInfoCacheChecks.c'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Pinned original required')
    paths=[wb.HERE/'runs/reputation-ranking-prototype-20261202-a/graph.json',wb.HERE/'runs/reputation-annual-rankinfo-audit-20261202-a/actual-2010-graph.json']
    audit=paths[1].with_name('RESULT.json');a=json.loads(audit.read_text())
    if a['Status']!='CONFIRMED_REAL_OTHER_SEASON_GRAPH_CHANGES_ROOT_RANKINFO_COUNTS_NO_ADAPTER_YET':raise ValueError('Actual annual audit required')
    if any(wb.digest(Path(p))!=h for p,h in a['InputPins'].items()):raise ValueError('Prior annual audit inputs changed')
    pins={str(p):wb.digest(p) for p in (exe,source,Path(__file__),audit,*paths,wb.HERE/'reputation_ranking_prototype.py')}
    original=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    for name in ('d73ae0','d77ba0','d648f0','da5ba0','d805b0'):
        p=original/('ram_'+name+'.c');pins[str(p)]=wb.digest(p)
    all_counts=[]
    for p in paths:
        graph=json.loads(p.read_text())
        if graph['status']!='PASS_OWNED_GRAPH_READBACK_NOT_ENGINE_CALL' or len(graph['nodes'])!=22:raise ValueError('Validated 22-node graph required')
        cups=[]
        for ci,uid in enumerate(CUPS):
            counts=[1,1,2,4,8,8,12]
            for level in range(7,11):
                nodes=[n for n in graph['nodes'] if n['cup']==ci and QUAL_ROUNDS[uid].get(n['stage'])==11-level]
                if not nodes or any(n['teams']<2 or n['teams']%2 for n in nodes):raise ValueError('Whole valid qualifying ties required')
                counts.append(sum(n['teams']//2 for n in nodes))
            cups.append(counts)
        all_counts.append(cups)
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    slots={o:struct.unpack('<I',pe.get_data(0x15F6D4C+o-0x400000,4))[0] for o in (0x284,0x354)}
    if slots!={0x284:0xD73AE0,0x354:0xD77BA0}:raise ValueError('Original ACTUAL_COMP vtable differs')
    header=['static const short counts[2][3][11]='+json.dumps(all_counts).replace('[','{').replace(']','}')+';'];blocks=[]
    for name,start,end in [('query',0xD73AE0,0xD73B78),('writer',0xDA5BA0,0xDA5BC7),('clear',0xD77C05,0xD77C2C),('annual',0xD64990,0xD64998)]:
        raw=pe.get_data(start-0x400000,end-start);ins=list(md.disasm(raw,start))
        if sum(i.size for i in ins)!=len(raw):raise ValueError('Instruction boundary differs')
        for i in ins:
            if i.mnemonic.startswith('j') and not start<=i.operands[0].imm<=end:raise ValueError('Escaping branch')
            if i.mnemonic=='call' and (i.operands[0].type!=capstone.CS_OP_MEM or i.op_str not in ('dword ptr [eax + 0x2c]','dword ptr [edx + 0x2c]','dword ptr [edx + 0x18]','dword ptr [edx + 0x354]')):raise ValueError('Unreviewed native call')
            if any(o.type==capstone.CS_OP_MEM and not o.mem.base and not o.mem.index for o in i.operands):raise ValueError('Absolute original data read')
        if name=='query' and [(i.mnemonic,i.op_str) for i in ins if i.mnemonic=='ret']!=[('ret','0xc'),('ret','0xc')]:raise ValueError('Query RET12 boundary differs')
        if name=='writer' and (ins[-1].mnemonic,ins[-1].op_str)!=('ret','0x14'):raise ValueError('Writer RET20 differs')
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(map(str,raw))+'};')
        blocks.append(dict(Name=name,Start=start,End=end,RawHex=raw.hex(),Instructions=[dict(Address=i.address,Bytes=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    output.mkdir(parents=True,exist_ok=False);fixture=output/'RankInfoCacheFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    wb.dump_new(output/'RAW.json',dict(Blocks=blocks,ActualCompVtable=slots,Counts=all_counts,Seasons=[2007,2010]))
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'RankInfoCacheChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/I'+str(output),'/Fo'+str(output/'RankInfoCacheChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    checks=json.loads(build.run([target],output/'checks.log'))
    if checks['failures'] or checks['cached_rows']!=66 or checks['annual_clear_calls']!=6:raise ValueError('Owned original cache checks failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=checks['status'],Checks=checks,InputPins=pins,FixtureSha256=wb.digest(fixture),RawSha256=wb.digest(output/'RAW.json'),ExeSha256=wb.digest(target),GameCalls=0,GameWrites=0,
        Limits=['Original cached prefix only;XML miss path replaced by owned AL=0 epilogue,not original parser',
            'Original annual virtual-dispatch/cache-clear slices only;owned list callbacks,not whole D648F0/D77BA0 lifecycle',
            'Query success is AL only/RET12;writer is RET20;no production wrapper installed',
            'Two independent saved-career graphs,not future corrected-career forecast or old-save migration',
            'Does not automatically update XML/cache counts;annual count adapter remains pending'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.output)['Checks']))
