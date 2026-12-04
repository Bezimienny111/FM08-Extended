"""Compile an isolated leased rank-info projection around original x86 getter.

This does not provide/install the native lifecycle lease or hook transport.
"""
import json
import os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b';out.mkdir(exist_ok=False)
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    old=wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    history=wb.HERE/'runs/reputation-historical-counts-20261202-b/RESULT.json'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    r=load(history);cache=load(old/'RESULT.json')
    assert r['Graphs']==5 and r['CountRows']==165
    assert wb.digest(old/'RankInfoCacheFixture.h')==cache['FixtureSha256']
    for report in (r,cache):
        assert all(wb.digest(Path(p))==h for p,h in report['InputPins'].items())
    counts=[next(row['Counts'] for row in r['Rows'] if row['Checkpoint']=='f' and row['QualifyingSeason']==year) for year in (2007,2008)]
    fixture=out/'HistoricalCountsFixture.h'
    fixture.write_text('static const short historical_counts[2][3][11]='+json.dumps(counts).replace('[','{').replace(']','}')+';',encoding='ascii')
    paths=[Path(__file__),history,old/'RESULT.json',old/'RankInfoCacheFixture.h',
        src/'ReputationRankInfoQuery.h',src/'ReputationRankInfoQuery.c',src/'RankInfoQueryChecks.c']
    pins={str(p):wb.digest(p) for p in paths}
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for p in (src/'ReputationRankInfoQuery.c',src/'RankInfoQueryChecks.c'):
        obj=out/(p.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(old),'/I'+str(out),'/Fo'+str(obj),p],out/(p.stem+'.build.log'),env)
    exe=out/'RankInfoQueryChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    checked=json.loads(build.run([exe],out/'checks.log'))
    assert checked['Failures']==0 and checked['Rows']==66 and checked['ChangedCounts']==5 and checked['NegativeCases']==33
    assert checked['HeldLeases']==checked['LeaseReleases']
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status=checked['Status'],Checks=checked,InputPins=pins,FixtureSha256=wb.digest(fixture),OwnedExeSha256=wb.digest(exe),
        GameCalls=0,ProcessAccess=False,GameWrites=0,PackageChanges=0,Installed=False,
        Limits=['Original D73AE0 cached prefix and DA5BA0 row writer execute in owned memory;XML miss path is an explicit AL0 stub',
                'The lifecycle owner/real lease/current-and-loaded-archive admission/hook/hold transport are NOT implemented by this candidate',
                'Caller MUST handle decision-1 by holding or aborting,not falling through to stale native metadata',
                'Native exceptions propagate after finally releasing the supplied lease;does not swallow native faults or claim universal invalid-pointer safety',
                'Outputs remain unchanged on tested validation failures;no atomic memory-write guarantee for arbitrary invalid/racing output pointers',
                'Query copies only two count bytes and leaves labels/type/padding/native cache intact;count-only max remains11'])
    wb.dump_new(out/'RESULT.json',result)
    print(json.dumps(checked))

if __name__=='__main__':prepare()
