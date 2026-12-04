"""Check existing owner and observer against the corrected BYTE-index adapter."""
import argparse
import json
import os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    out = Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:
        raise ValueError('New run required')
    src = wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    prior = wb.HERE/'runs/reputation-rankinfo-byte-20261203-b/RESULT.json'
    load = lambda p: json.loads(p.read_text(encoding='utf-8-sig'))
    byte_result = load(prior)
    assert byte_result['Fixed']['Failures'] == 0
    assert all(wb.digest(Path(p)) == digest for p, digest in byte_result['InputPins'].items())
    query = wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b'
    cache = wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    history = wb.HERE/'runs/reputation-historical-counts-20261202-b'
    graphs = [history/'f/qualifying-2007.bin', history/'f/qualifying-2008.bin']
    for graph, year in zip(graphs, (2007, 2008)):
        expected = next(r for r in load(history/'RESULT.json')['Rows'] if r['Checkpoint']=='f' and r['QualifyingSeason']==year)
        assert wb.digest(graph) == expected['GraphSha256']
    files = [Path(__file__), prior, *graphs, query/'HistoricalCountsFixture.h', cache/'RankInfoCacheFixture.h',
             *[src/n for n in ('ReputationRankInfoQuery.c','ReputationRankInfoQuery.h','RankInfoQueryChecks.c',
                               'ReputationRankInfoOwner.c','ReputationRankInfoOwner.h','RankInfoOwnerChecks.c',
                               'ReputationRankInfoCounts.c','ReputationRankInfoCounts.h',
                               'RankInfoQueryTrace.c','RankInfoQueryTrace.h','RankInfoQueryTraceChecks.c')],
             build.NATIVE/'Fm08UefaQualifying.c', build.NATIVE/'Fm08UefaQualifying.h']
    pins = {str(p): wb.digest(p) for p in files}
    out.mkdir(exist_ok=False)
    env = dict(os.environ, VSLANG='1033')
    env['INCLUDE'] = ';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB'] = ';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    results = []
    for name, sources, arguments in (
        ('owner', [src/'ReputationRankInfoQuery.c',src/'ReputationRankInfoCounts.c',src/'RankInfoOwnerChecks.c',build.NATIVE/'Fm08UefaQualifying.c'], graphs),
        ('trace', [src/'ReputationRankInfoQuery.c',src/'RankInfoQueryTrace.c',src/'RankInfoQueryTraceChecks.c'], [out/'trace-fixture.bin'])):
        folder = out/name
        folder.mkdir()
        objects = []
        for source in sources:
            obj = folder/(source.stem+'.obj')
            objects.append(obj)
            build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                       '/I'+str(src),'/I'+str(build.NATIVE),'/I'+str(query),'/I'+str(cache),'/Fo'+str(obj),source], folder/(source.stem+'.build.log'), env)
        exe = folder/'Checks.exe'
        build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'], folder/'link.log', env)
        log = build.run([exe,*arguments], folder/'checks.log')
        rows = [json.loads(line) for line in log.splitlines() if line.startswith('{')]
        assert len(rows)==2 and all(r['Failures']==0 for r in rows)
        assert rows[0]['Checks']==966 and rows[1]['OriginalQueryChecks']==966
        if name=='owner':
            assert rows[1]['OwnerChecks']==671 and rows[1]['WorkerChecks']==48004 and rows[1]['StressLeases']==16000
        else:
            assert rows[1]['CpuComparisons']==12 and rows[1]['StressSelected']+rows[1]['StressBusyDrops']==4000
        results.append(dict(Name=name,Checks=rows[1],ExeSha256=wb.digest(exe)))
    assert all(wb.digest(Path(p))==digest for p,digest in pins.items())
    report = dict(Status='PASS_BYTE_INDEX_OWNER_AND_PASSIVE_TRACE_REGRESSIONS', Results=results, InputPins=pins,
                  ProcessAccess=False, Installed=False, PackageChanges=0,
                  Limits=['Owned x86 regression checks, not production lifecycle integration or an installed count projection'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins','Limits')}))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',required=True)
    prepare(parser.parse_args().output)
