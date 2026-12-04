"""Exercise initial/annual rank-info book transitions with authentic J graphs."""
import argparse,json,os
from pathlib import Path
import workbench as wb
import runtime_pair_checks as build

def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    book=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/book.bin'
    assert book.read_bytes()[32:]==(wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin').read_bytes()
    names=('ReputationRankInfoRuntime','ReputationRankInfoBook','ReputationRankInfoOwner','ReputationRankInfoCounts','RankInfoPlanChecks')
    files=[Path(__file__),book,*[src/(n+'.c') for n in names],*[src/(n+'.h') for n in names[:-1]],
        build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h']
    pins={str(p):wb.digest(p) for p in files};out.mkdir(exist_ok=False);wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins))
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in [src/(n+'.c') for n in names]+[build.NATIVE/'Fm08UefaQualifying.c']:
        obj=out/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(build.NATIVE),'/Fo'+str(obj),source],out/(source.stem+'.build.log'),env)
    exe=out/'RankInfoPlanChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    cases=[]
    for case in range(3):
        result=json.loads(build.run([exe,book,case],out/('case-'+str(case)+'.log')));assert result['Failures']==0;cases.append(result)
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_INITIAL_ANNUAL_NATIVE_COUNT_PUBLICATION',Cases=cases,InputPins=pins,
        ProcessAccess=False,HooksInstalled=False,PackageChanges=0,
        Limits=['Real count runtime/owner with authentic graphs,not complete native sporting annual reset execution',
            'Managed annual staging,constructor admission and paired package still pending']))
    print(json.dumps(dict(Status='PASS_INITIAL_ANNUAL_NATIVE_COUNT_PUBLICATION',Cases=cases)))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
