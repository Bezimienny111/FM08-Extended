"""Build candidate count arithmetic;no native hook,world binding or FM access."""
import argparse,json,os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb
from reputation_ranking_prototype import CUPS,QUAL_ROUNDS

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    records=[(wb.HERE/'runs/reputation-diagnostic-replay-start-20261202-a/native/graph.json',wb.HERE/'runs/reputation-diagnostic-replay-start-20261202-a/native/qualifying.bin'),
             (wb.HERE/'runs/reputation-diagnostic-rollover-2008-20261202-a/native/graph.json',wb.HERE/'runs/reputation-diagnostic-rollover-2008-20261202-a/native/qualifying.bin'),
             (wb.HERE/'runs/reputation-annual-rankinfo-audit-20261202-a/actual-2010-graph.json',wb.HERE/'runs/reputation-annual-rankinfo-audit-20261202-a/actual-2010-qualifying.bin')]
    pins={str(p):wb.digest(p) for p in (src/'ReputationRankInfoCounts.c',src/'ReputationRankInfoCounts.h',src/'RankInfoCountsChecks.c',build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h',wb.HERE/'reputation_ranking_prototype.py',Path(__file__))};counts=[]
    oracle=wb.HERE/'runs/reputation-ranking-prototype-20261202-a/QualifyingGraphReadback.exe';pins[str(oracle)]=wb.digest(oracle)
    output.mkdir(parents=True,exist_ok=False)
    for i,(jp,bp) in enumerate(records):
        pins.update({str(p):wb.digest(p) for p in (jp,bp)});g=json.loads(jp.read_text(encoding='utf-8-sig'))
        actual=json.loads(build.run([oracle,bp],output/('graph-'+str(i)+'.log')))
        if g!=actual or g['status']!='PASS_OWNED_GRAPH_READBACK_NOT_ENGINE_CALL':raise ValueError('Actual binary graph differs from expected node report')
        rows=[]
        for ci,uid in enumerate(CUPS):
            row=[1,1,2,4,8,8,12]
            for level in range(7,11):
                nodes=[n for n in g['nodes'] if n['cup']==ci and QUAL_ROUNDS[uid].get(n['stage'])==11-level]
                if not nodes or any(n['teams']<0 or n['teams']%2 for n in nodes):raise ValueError('Whole graph field required')
                row.append(sum(n['teams']//2 for n in nodes))
            rows.append(row)
        counts.append(rows)
    fixture=output/'RankInfoCountsFixture.h';fixture.write_text('static const short expected_counts[3][3][11]='+json.dumps(counts).replace('[','{').replace(']','}')+';',encoding='ascii')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for p in (src/'ReputationRankInfoCounts.c',src/'RankInfoCountsChecks.c',build.NATIVE/'Fm08UefaQualifying.c'):
        obj=output/(p.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/I'+str(output),'/I'+str(src),'/I'+str(build.NATIVE),'/Fo'+str(obj),p],output/(p.stem+'.build.log'),env)
    exe=output/'RankInfoCountsChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects],output/'link.log',env)
    result=json.loads(build.run([exe,*[p for _,p in records]],output/'checks.log'))
    if result['failures'] or result['actual_graphs']!=3 or not result['zero_round_fixture']:raise ValueError('Candidate arithmetic failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    report=dict(Status=result['status'],Checks=result,InputPins=pins,Counts=counts,FixtureSha256=wb.digest(fixture),OwnedExeSha256=wb.digest(exe),GameCalls=0,GameWrites=0,Installed=False,
        Limits=['Candidate count arithmetic only;no production Runtime/getter/installer/manifest changed',
                'Uses existing production graph validator per node;intended cold annual preparation,not per-frame/UI polling',
                'Future adapter must authenticate current qualifying season/canonical COMP/world epoch and exclude load/reset races',
                'Historical-season metadata binding and safe getter/cache delivery still require implementation/acceptance'])
    wb.dump_new(output/'RESULT.json',report)
    print(json.dumps(result));return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();prepare(a.output)
