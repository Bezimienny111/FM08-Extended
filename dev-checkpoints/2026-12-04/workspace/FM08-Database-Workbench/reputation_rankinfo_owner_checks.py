"""Exercise the real count owner and original getter in an isolated x86 process."""
import json
import os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-owner-20261202-a';out.mkdir(exist_ok=False)
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    query=wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b'
    history=wb.HERE/'runs/reputation-historical-counts-20261202-b'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    for report in (load(query/'RESULT.json'),load(history/'RESULT.json')):
        assert all(wb.digest(Path(p))==h for p,h in report['InputPins'].items())
    old=wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    assert wb.digest(old/'RankInfoCacheFixture.h')==load(old/'RESULT.json')['FixtureSha256']
    graphs=[history/'f/qualifying-2007.bin',history/'f/qualifying-2008.bin']
    for p,year in zip(graphs,(2007,2008)):
        expected=next(r for r in load(history/'RESULT.json')['Rows'] if r['Checkpoint']=='f' and r['QualifyingSeason']==year)
        assert wb.digest(p)==expected['GraphSha256']
    files=[Path(__file__),query/'RESULT.json',query/'HistoricalCountsFixture.h',history/'RESULT.json',old/'RankInfoCacheFixture.h',*graphs,
        *[src/n for n in ('ReputationRankInfoOwner.h','ReputationRankInfoOwner.c','RankInfoOwnerChecks.c','ReputationRankInfoQuery.h','ReputationRankInfoQuery.c','RankInfoQueryChecks.c','ReputationRankInfoCounts.h','ReputationRankInfoCounts.c')],
        build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h']
    pins={str(p):wb.digest(p) for p in files}
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for p in (src/'ReputationRankInfoCounts.c',src/'ReputationRankInfoQuery.c',src/'RankInfoOwnerChecks.c',build.NATIVE/'Fm08UefaQualifying.c'):
        obj=out/(p.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(build.NATIVE),'/I'+str(query),'/I'+str(old),'/Fo'+str(obj),p],out/(p.stem+'.build.log'),env)
    exe=out/'RankInfoOwnerChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    log=build.run([exe,*graphs],out/'checks.log')
    rows=[json.loads(line) for line in log.splitlines() if line.startswith('{')]
    assert len(rows)==2 and all(r['Failures']==0 for r in rows)
    assert rows[0]['Checks']==966 and rows[1]['OriginalQueryChecks']==966
    assert rows[1]['StressLeases']==16000 and rows[1]['WorkerChecks']==48004 and rows[1]['RealOwnerQueryRows']==66 and rows[1]['ChangedCounts']==5
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status=rows[1]['Status'],Checks=rows[1],RetainedOriginalQueryChecks=rows[0],InputPins=pins,
        OwnedExeSha256=wb.digest(exe),ProcessAccess=False,GameWrites=0,SourceDatabaseWrites=0,PackageChanges=0,Installed=False,
        Limits=['Real owner/lifetime mechanism in owned memory,not native load/reset/annual hook integration',
            'Canonical current/archive COMP resolver remains an owned binding in this harness,not a live FM admission proof',
            'Every actual native reset/free/year transition must honor READY before mutating game objects;DRAINING retries after readers finish and REENTRANT aborts/unwinds',
            'No Runtime state lock held across native getter;owner lock is held only for short bookkeeping/copy operations',
            'HotAllocations means instrumented owner C allocations only,not a guarantee about Win32 internals or the whole game',
            'Trusted caller must hold authenticated graph inputs immutable while publishing;managed transport and early native load windows remain pending',
            'Owner destruction requires external unpublication/joined callers;production can retain small singleton through process lifetime',
            'Serial/publication overflow are injected in owned test storage only;production never resets these counters'])
    wb.dump_new(out/'RESULT.json',result)
    print(json.dumps(rows[1]))

if __name__=='__main__':prepare()
