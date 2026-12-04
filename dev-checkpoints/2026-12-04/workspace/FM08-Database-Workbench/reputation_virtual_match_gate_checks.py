"""Run original nonvirtual roster count and quick-dispatch prefix on owned memory."""
import argparse,json,os,struct
from pathlib import Path
import capstone,pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    exe=wb.ROOT/'fm.exe';source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/VirtualMatchGateChecks.c'
    if wb.digest(exe)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Exact original required')
    roster=wb.HERE/'runs/reputation-virtual-rosters-sep04-20261202-a/RESULT.json';r=json.loads(roster.read_text())
    if r['Status']!='PASS_EXISTING_ROSTER_REPRESENTATIONS_AND_UID_MATCHED_CACHES_NOT_MATCH_LINEUPS':raise ValueError('Actual roster receipt required')
    if any(wb.digest(Path(p))!=h for p,h in r['InputPins'].items()):raise ValueError('Roster inputs changed')
    pins={str(p):wb.digest(p) for p in (exe,source,roster,Path(__file__))};rows=[];cases=[]
    for row in r['Rows']:
        flags=[{'PLAYER':0,'VIRTUAL_PLAYER':1}[p['Representation']] for p in row['Players']]
        if len(flags)>512 or sum(flags)>127 or sum(flags)!=row['VirtualPlayers'] or len(flags)-sum(flags)!=row['FullPlayers']:raise ValueError('Bounded exact roster counts required')
        rows.append('{'+str(len(flags))+',{'+','.join(map(str,flags or [0]))+'}}')
        cases.append(dict(Uid=row['Uid'],Name=row['Name'],Full=row['FullPlayers'],Virtual=row['VirtualPlayers'],CounterExpected=row['FullPlayers']))
    if len(cases)!=26:raise ValueError('All26 retained rosters required')
    original=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    for name in ('c9ebd0','433b70','ef3730','871040','870560','6d8d20','aef770','6d4e40','870720'):
        p=original/('ram_'+name+'.c');pins[str(p)]=wb.digest(p)
    pe=pefile.PE(str(exe));md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    ptr=lambda v:struct.unpack('<I',pe.get_data(v-0x400000,4))[0]
    if [ptr(0x15AB12C+0x1F4),ptr(0x15B0B7C+0x1F4),ptr(0x150F7C8+0x14)]!=[0x433B70,0xD052B0,0x6D4E40]:raise ValueError('Actual PERSON/GAME_MATCH vtable slots differ')
    header=['typedef struct {unsigned count;unsigned char virtual_flags[512];} roster_case;',
            'static const roster_case roster_cases[]={'+','.join(rows)+'};'];blocks=[]
    for name,start,end in [('counter',0xC9EBD0,0xC9EC3A),('false',0x433B70,0x433B73),('true',0xEF3730,0xEF3733),('virtual_thunk',0xD052B0,0xD052B8),('dispatch',0xAEF770,0xAEF7A8)]:
        raw=pe.get_data(start-0x400000,end-start);ins=list(md.disasm(raw,start))
        if sum(i.size for i in ins)!=len(raw):raise ValueError('Incomplete native block')
        for i in ins:
            if i.mnemonic.startswith('j') and not start<=i.operands[0].imm<=end and not(name=='virtual_thunk' and i.address==0xD052B3 and i.operands[0].imm==0xEF3730):raise ValueError('Unreviewed escaping branch')
            if i.mnemonic=='call' and (i.operands[0].type!=capstone.CS_OP_MEM or i.op_str not in ('dword ptr [eax + 0x2c]','dword ptr [eax + 0x1f4]','dword ptr [eax + 0x14]')):raise ValueError('Unreviewed native call')
            if any(o.type==capstone.CS_OP_MEM and not o.mem.base and not o.mem.index for o in i.operands):raise ValueError('Absolute original data access')
        header.append('static const unsigned char '+name+'_raw[]={'+','.join(map(str,raw))+'};')
        blocks.append(dict(Name=name,Start=start,End=end,RawHex=raw.hex(),Instructions=[dict(Address=i.address,Bytes=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in ins]))
    # Bind the real signed low-word counter comparison to the candidate quick branch.
    comparison=pe.get_data(0x8711AF-0x400000,15)
    if comparison!=bytes.fromhex('0fbfc003e883fd075d0f8c2f010000'):raise ValueError('Original two-counter threshold differs')
    quick_target=pe.get_data(0x8712ED-0x400000,10)
    if quick_target!=bytes.fromhex('c644240c01e967ffffff'):raise ValueError('Original quick branch flag differs')
    output.mkdir(parents=True,exist_ok=False);fixture=output/'VirtualMatchGateFixture.h';fixture.write_text('\n'.join(header),encoding='ascii')
    wb.dump_new(output/'RAW.json',dict(Blocks=blocks,ActualRosterCases=cases,CounterThresholdAddress=0x8711AF,CounterThresholdHex=comparison.hex(),QuickBranchTarget=0x8712ED,QuickBranchHex=quick_target.hex()))
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'VirtualMatchGateChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/I'+str(output),'/Fo'+str(output/'VirtualMatchGateChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    checks=json.loads(build.run([target],output/'checks.log'))
    if checks['failures'] or checks['actual_rosters']!=26 or checks['dispatch_cases']!=4096:raise ValueError('Owned original gate checks failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=checks['status'],Checks=checks,InputPins=pins,FixtureSha256=wb.digest(fixture),RawSha256=wb.digest(output/'RAW.json'),ExeSha256=wb.digest(target),GameCalls=0,GameWrites=0,Materializations=0,
        ActualRosterCountCases=cases,Limits=['Original counter executed on owned minimal PERSON/vbase objects in actual retained roster order;not actual live callbacks',
            'Quick prefix executes original flag/mask routing;worker and detailed branch are owned markers,not simulation or scores',
            '871040 sum<7 comparison and its quick-flag target are statically pinned,not whole-function execution;earlier gates can select another path',
            'Does not identify actual simulation mode of a specific completed fixture or reproduce full materialization'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.output)['Checks']))
