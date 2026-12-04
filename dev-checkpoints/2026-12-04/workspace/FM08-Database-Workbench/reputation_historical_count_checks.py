"""Rebuild each historical annual graph with the actual matched controller.

No source/save/package edits, process access or new web data. Current and old
seasons must each retain their own count table across the rollover split.
"""
import json
import os
import struct
from pathlib import Path
import era_consumer
import runtime_pair_checks as build
import workbench as wb

def prepare():
    out = wb.HERE/'runs/reputation-historical-counts-20261202-b'
    out.mkdir(exist_ok=False)
    source = wb.HERE/'runtime/Reputation/ReadHistoricalRankGraphs.cs'
    native = wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    package = wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-Diagnostics'
    deployment = package/'uefa-deployment.json'
    load = lambda p: json.loads(p.read_text(encoding='utf-8-sig'))
    d = load(deployment)
    controller = package/d['Helper']['Path']
    assert wb.digest(controller) == d['Helper']['Sha256'] == era_consumer.BASE_SHA
    pins = {str(p):wb.digest(p) for p in (Path(__file__), source, deployment, controller,
        native/'ReputationRankInfoCounts.h', native/'ReputationRankInfoCounts.c',
        native/'ReadHistoricalRankCounts.c', build.NATIVE/'Fm08UefaQualifying.h', build.NATIVE/'Fm08UefaQualifying.c')}
    checker = era_consumer.build_check(source, out/'reader', controller)
    env = dict(os.environ, VSLANG='1033')
    env['INCLUDE'] = ';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB'] = ';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for path in (native/'ReputationRankInfoCounts.c',native/'ReadHistoricalRankCounts.c',build.NATIVE/'Fm08UefaQualifying.c'):
        obj=out/(path.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(native),'/I'+str(build.NATIVE),'/Fo'+str(obj),path],out/(path.stem+'.build.log'),env)
    exe=out/'ReadHistoricalRankCounts.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects],out/'link.log',env)
    expected={
        ('d',2007):wb.HERE/'runs/reputation-diagnostic-finals-20261202-a/native/qualifying.bin',
        ('e',2007):wb.HERE/'runs/reputation-diagnostic-finals-20261202-a/native/qualifying.bin',
        ('e',2008):wb.HERE/'runs/reputation-diagnostic-rollover-2008-20261202-a/native/qualifying.bin',
        ('f',2007):wb.HERE/'runs/reputation-diagnostic-finals-20261202-a/native/qualifying.bin',
        ('f',2008):wb.HERE/'runs/reputation-diagnostic-second-qualifiers-20261202-a/native/qualifying.bin'}
    results=[];managed_checks=0
    for letter in ('d','e','f'):
        checkpoint=wb.HERE/('runs/reputation-diagnostic-save-'+letter+'-20261202-a')
        saved=load(checkpoint/'PRESERVED.json');summary=load(checkpoint/'SUMMARY.json')
        save=Path(saved['PreservedSave'])
        companion=save.parent/'.fm08-uefa'/(saved['SaveSha256']+'.uefa')
        if 'PreservedCompanion' in saved:
            assert Path(saved['PreservedCompanion']).resolve()==companion.resolve()
        assert wb.digest(save)==saved['SaveSha256']==summary.get('SaveSha256',saved['SaveSha256'])
        assert wb.digest(companion)==saved['CompanionSha256']
        pins.update({str(p):wb.digest(p) for p in (checkpoint/'PRESERVED.json', checkpoint/'SUMMARY.json',save,companion)})
        target=out/letter
        build.run([era_consumer.DOTNET,checker,save,deployment,target],out/(letter+'-managed.log'))
        r=load(target/'RESULT.json');managed_checks+=r['Checks']
        assert r['CareerId']=='7a3c321b-6e62-40b7-8af2-b59fee327711'
        assert r['Season']==(2008 if letter=='f' else 2007)
        assert len(r['Rows'])==(1 if letter=='d' else 2)
        for row in r['Rows']:
            graph=target/('qualifying-'+str(row['Season'])+'.bin')
            retained=expected[(letter,row['Season'])]
            pins[str(retained)]=wb.digest(retained)
            assert wb.digest(graph)==row['Sha256'] and graph.read_bytes()==retained.read_bytes()
            actual=json.loads(build.run([exe,graph],out/(letter+'-'+str(row['Season'])+'-native.log')))
            assert actual['Season']==row['Season'] and actual['Counts']==row['Counts']
            results.append(dict(Checkpoint=letter,PhaseSeason=r['Season'],QualifyingSeason=row['Season'],
                GraphSha256=row['Sha256'],Counts=row['Counts'],ExactRetainedGraph=True))
    assert len(results)==5 and managed_checks>0
    # Direct native CLI refusals are not dependent on the managed caller.
    import subprocess
    bad=[]
    first=(out/'f/qualifying-2008.bin').read_bytes()
    for name,data in (('truncated',first[:-1]),('extra',first+b'!'),('bad-season',first[:8]+struct.pack('<i',0)+first[12:])):
        p=out/(name+'.bin');p.write_bytes(data)
        proc=subprocess.run([str(exe),str(p)],capture_output=True)
        assert proc.returncode!=0 and not proc.stdout
        bad.append(dict(Case=name,Exit=proc.returncode))
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    report=dict(Status='PASS_AUTHENTICATED_D_E_F_HISTORICAL_COUNTS_FROM_ACTUAL_CONTROLLER_AND_NATIVE_BUILDER',
        Graphs=5,CountRows=165,ManagedChecks=managed_checks,DirectNativeRefusals=bad,Rows=results,
        ELastPhase2007AndNextQualifying2008BothPreserved=True,Installed=False,ProcessAccess=False,
        SaveWrites=0,SourceDatabaseWrites=0,PackageChanges=0,InputPins=pins,
        Limits=['Offline historical reconstruction from complete matched annual books,not a live getter/year binding or lifecycle adapter',
                'Existing COMP cache still uses fixed XML counts;runtime integration and old serialized-stage migration remain open'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins','Rows','Limits')}))

if __name__=='__main__':prepare()
