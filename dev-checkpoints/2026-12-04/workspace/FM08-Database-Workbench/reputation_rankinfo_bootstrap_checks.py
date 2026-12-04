"""Compile isolated startup fix and replay existing plus new owned regressions."""
import argparse, json, os, shutil, subprocess
from pathlib import Path
import workbench as wb
import runtime_pair_checks as build


def prepare(source, output):
    src, out = Path(source).resolve(), Path(output).resolve()
    assert not out.exists() and (wb.HERE / 'runs').resolve() in out.parents
    out.mkdir()
    names = ('ReputationRankInfoQuery','ReputationRankInfoOwner','ReputationRankInfoCounts','ReputationRankInfoBinding',
             'ReputationRankInfoBook','ReputationRankInfoGate','ReputationRankInfoCalls','ReputationRankInfoDispatch',
             'ReputationRankInfoRuntime','ReputationRankInfoInstall','ReputationRankInfoNative','ReputationRankInfoConstructor')
    original = wb.ROOT / 'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    fixtures = [wb.HERE / ('runs/' + n) for n in ('reputation-rankinfo-dispatch-20261203-c',
                'reputation-rankinfo-query-candidate-20261202-b','reputation-rankinfo-cache-20261202-b')]
    sources = [src / (n+'.c') for n in names] + [build.NATIVE / 'Fm08UefaQualifying.c',
                wb.HERE / 'runtime/Reputation/RankInfoForeignStartupChecks.c',
                src / 'RankInfoNativeChecks.c',src / 'RankInfoConstructorChecks.c']
    pins = {str(p): wb.digest(p) for p in [Path(__file__),*sources,*src.glob('*.h'),
            *[p for f in fixtures for p in f.glob('*.h')]]}
    env = dict(os.environ,VSLANG='1033')
    env['INCLUDE'] = ';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB'] = ';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    for p in sources:
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                   *['/I'+str(x) for x in (src,build.NATIVE,build.REF,*fixtures)],'/Fo'+str(out/(p.stem+'.obj')),p],out/(p.stem+'.build.log'),env)
    book = wb.HERE/'runs/reputation-rankinfo-load-20261203-c/book.bin'
    results=[]
    for harness in ('RankInfoForeignStartupChecks','RankInfoNativeChecks','RankInfoConstructorChecks'):
        selected = [n for n in names if harness!='RankInfoConstructorChecks' or n not in ('ReputationRankInfoRuntime','ReputationRankInfoInstall','ReputationRankInfoNative')]
        exe=out/(harness+'.exe')
        build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),
                   *[out/(n+'.obj') for n in selected],out/'Fm08UefaQualifying.obj',out/(harness+'.obj'),'kernel32.lib'],out/(harness+'.link.log'),env)
        for case in range(6) if harness=='RankInfoConstructorChecks' else [None]:
            args=[str(exe)]+([] if harness=='RankInfoForeignStartupChecks' else [str(book)])+([] if case is None else [str(case)])
            for attempt in range(16):
                r=subprocess.run(args,capture_output=True,text=True)
                log=out/(harness+'-'+str(case)+'-'+str(attempt)+'.log');log.write_text(r.stdout+r.stderr,encoding='utf-8')
                if r.returncode==4 and not r.stdout and r.stderr.strip() in ('Owned D80000 address unavailable','Owned D60000 address unavailable'):continue
                assert r.returncode==0, str(log)
                value=json.loads(r.stdout.splitlines()[-1]);assert value['Failures']==0;results.append(value);break
            else:raise ValueError('Owned fixed-address startup unavailable')
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status='PASS_ISOLATED_FOREIGN_STARTUP_AND_RETAINED_REGRESSIONS',Results=results,InputPins=pins,
                Source=str(src),ProcessAccess=False,HooksInstalled=False,PackageChanges=0)
    wb.dump_new(out/'RESULT.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins',)}))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();prepare(a.source,a.output)
