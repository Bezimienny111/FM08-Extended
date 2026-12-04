"""Check actual constructor ABI/call binding and unpublished lifetime admission."""
import argparse,json,os,subprocess
from pathlib import Path
import pefile,capstone
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo';original=wb.ROOT/'fm.exe'
    assert wb.digest(original)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    pe=pefile.PE(str(original));raw=pe.get_data(0xD805B0-0x400000,0xD80960-0xD805B0)
    md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True;instructions=list(md.disasm(raw,0xD805B0))
    assert sum(i.size for i in instructions)==len(raw)
    clears=[i for i in instructions if i.mnemonic=='call' and i.operands[0].type==capstone.CS_OP_IMM and i.operands[0].imm==0xD77BA0]
    assert len(clears)==1 and clears[0].address==0xD80944 and clears[0].size==5
    assert [(i.address,i.op_str) for i in instructions if i.mnemonic=='ret']==[(0xD8095D,'0xc')]
    reset=list(md.disasm(pe.get_data(0xD648F0-0x400000,0xD64AED-0xD648F0),0xD648F0))
    assert [(i.address,i.op_str) for i in reset if i.mnemonic=='ret']==[(0xD64AEA,'0x10')]
    assert [(i.address,i.op_str) for i in reset if i.mnemonic=='call' and '0x354' in i.op_str]==[(0xD64992,'dword ptr [edx + 0x354]')]
    names=('ReputationRankInfoQuery','ReputationRankInfoBinding','ReputationRankInfoOwner','ReputationRankInfoCounts',
        'ReputationRankInfoBook','ReputationRankInfoGate','ReputationRankInfoCalls','ReputationRankInfoDispatch','ReputationRankInfoConstructor','RankInfoConstructorChecks')
    book=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/book.bin'
    assert book.read_bytes()[32:]==(wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin').read_bytes()
    files=[Path(__file__),original,book,*[src/(n+'.c') for n in names],*[src/(n+'.h') for n in names[:-1]],
        build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h']
    pins={str(p):wb.digest(p) for p in files};out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,OriginalConstructor=dict(Start=0xD805B0,End=0xD80960,
        ClearCall=0xD80944,ClearReturn=0xD80949,Ret12=0xD8095D,Hex=raw.hex())))
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in [src/(n+'.c') for n in names]+[build.NATIVE/'Fm08UefaQualifying.c']:
        obj=out/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(build.NATIVE),'/I'+str(build.REF),'/Fo'+str(obj),source],out/(source.stem+'.build.log'),env)
    exe=out/'RankInfoConstructorChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    cases=[];startup_refusals=[]
    for case in range(6):
        for attempt in range(16):
            run=subprocess.run([str(exe),str(book),str(case)],capture_output=True,text=True)
            log=out/('case-'+str(case)+'-attempt-'+str(attempt)+'.log');log.write_text(run.stdout+run.stderr,encoding='utf-8')
            if run.returncode==4 and not run.stdout and run.stderr.strip() in ('Owned D80000 address unavailable','Owned D60000 address unavailable'):
                # This owned EXE terminated BEFORE the checks: CRT heap ASLR can
                # reserve our exact caller-address pages before main. Retry ONLY
                # that explicit startup-address refusal,never a failing check.
                startup_refusals.append(dict(Case=case,Attempt=attempt,Reason=run.stderr.strip()));continue
            assert run.returncode==0,'Owned constructor check failed; retained '+str(log)
            result=json.loads(run.stdout);assert result['Failures']==0;cases.append(result);break
        else:raise ValueError('Owned fixed-address fixture unavailable after16 terminal startup refusals')
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_EXACT_UNPUBLISHED_CONSTRUCTOR_LIFETIME_ABI_AND_DRAIN',Cases=cases,InputPins=pins,OwnedAddressStartupRefusals=startup_refusals,
        ProcessAccess=False,HooksInstalled=False,PackageChanges=0,
        Limits=['Original constructor ABI/clear call statically pinned,constructor body is an owned fixture',
            'Owned call stubs at D80944/D6C971 exercise real entry caller capture,not FM process writes','Startup constructor hook still needs installer wiring']))
    print(json.dumps(dict(Status='PASS_EXACT_UNPUBLISHED_CONSTRUCTOR_LIFETIME_ABI_AND_DRAIN',Cases=cases)))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
