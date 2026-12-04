"""Check guarded receiver admission and archive drain with authenticated J years."""
import argparse
import json
import os
from pathlib import Path
import pefile
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:
        raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    before=wb.HERE/'runs/reputation-rankinfo-scope-before-20261203-a'
    previous=wb.HERE/'runs/reputation-rankinfo-byte-regressions-20261203-a/RESULT.json'
    # Historical receipts keep their guards; explicitly bind their old source
    # bytes to the preserved before-image instead of pretending they are current.
    ancestry={}
    for path,digest in load(previous)['InputPins'].items():
        p=Path(path);candidate=before/p.name if p.parent==src and (before/p.name).is_file() else p
        if wb.digest(candidate)!=digest:raise ValueError('Baseline ancestry changed: '+path)
        ancestry[path]=dict(Preserved=str(candidate),Sha256=digest)
    historical=wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a'
    h=load(historical/'RESULT.json')
    assert h['Years']==3 and h['CountRows']==99
    graphs=[historical/('j/qualifying-'+str(y)+'.bin') for y in (2007,2008,2009)]
    for graph,row in zip(graphs,h['Rows']):assert wb.digest(graph)==row['Sha256']
    query=wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b'
    cache=wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    byte_receipt=wb.HERE/'runs/reputation-rankinfo-byte-20261203-b/RESULT.json'
    byte_report=load(byte_receipt);original=wb.ROOT/'fm.exe'
    assert wb.digest(original)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    byte_raw=bytes.fromhex(byte_report['OriginalByteArrayHex'])
    assert pefile.PE(str(original)).get_data(byte_report['OriginalByteArrayAddress']-0x400000,len(byte_raw))==byte_raw
    files=[Path(__file__),previous,byte_receipt,original,historical/'RESULT.json',*graphs,
           query/'HistoricalCountsFixture.h',cache/'RankInfoCacheFixture.h',
           *[src/n for n in ('ReputationRankInfoQuery.c','ReputationRankInfoQuery.h','RankInfoQueryChecks.c',
               'ReputationRankInfoOwner.c','ReputationRankInfoOwner.h','RankInfoOwnerChecks.c',
               'ReputationRankInfoBinding.c','ReputationRankInfoBinding.h','RankInfoReadScopeChecks.c',
               'RankInfoByteChecks.c','ReputationRankInfoCounts.c','ReputationRankInfoCounts.h',
               'RankInfoQueryTrace.c','RankInfoQueryTrace.h','RankInfoQueryTraceChecks.c')],
           build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h',
           build.NATIVE/'Fm08UefaPickerBinding.h',build.NATIVE/'Fm08UefaPickerTransport.h']
    pins={str(p):wb.digest(p) for p in files}
    out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,HistoricalAncestry=ancestry))
    (out/'RankInfoByteFixture.h').write_text('static const unsigned char byte_array_raw[]={'+','.join(map(str,byte_raw))+'};',encoding='ascii')
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    cases=[
        ('query',[src/'ReputationRankInfoQuery.c',src/'RankInfoQueryChecks.c'],[]),
        ('byte',[src/'ReputationRankInfoQuery.c',src/'RankInfoByteChecks.c'],[]),
        ('owner',[src/'ReputationRankInfoQuery.c',src/'ReputationRankInfoCounts.c',src/'RankInfoOwnerChecks.c',build.NATIVE/'Fm08UefaQualifying.c'],graphs[:2]),
        ('trace',[src/'ReputationRankInfoQuery.c',src/'RankInfoQueryTrace.c',src/'RankInfoQueryTraceChecks.c'],[out/'trace-fixture.bin']),
        ('scope',[src/'ReputationRankInfoQuery.c',src/'ReputationRankInfoOwner.c',src/'ReputationRankInfoCounts.c',src/'ReputationRankInfoBinding.c',src/'RankInfoReadScopeChecks.c',build.NATIVE/'Fm08UefaQualifying.c'],graphs)]
    results=[]
    for name,sources,args in cases:
        folder=out/name;folder.mkdir();objects=[]
        for source in sources:
            obj=folder/(source.stem+'.obj');objects.append(obj)
            build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                '/I'+str(src),'/I'+str(build.NATIVE),'/I'+str(query),'/I'+str(cache),'/I'+str(out),'/Fo'+str(obj),source],folder/(source.stem+'.build.log'),env)
        exe=folder/'Checks.exe'
        build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],folder/'link.log',env)
        log=build.run([exe,*args],folder/'checks.log')
        rows=[json.loads(line) for line in log.splitlines() if line.startswith('{')]
        assert rows and all(r['Failures']==0 for r in rows)
        if name=='query':assert rows[0]['Checks']==966
        elif name=='byte':assert rows[0]['ByteCases']==27648 and rows[0]['AliasRows']==660
        elif name=='owner':assert rows[1]['WorkerChecks']==48004 and rows[1]['StressLeases']==16000
        elif name=='trace':assert rows[1]['CpuComparisons']==12
        else:assert rows[0]['YearRows']==99 and rows[0]['UnreadableReceiverGate'] and rows[0]['ArchiveDrain']
        results.append(dict(Name=name,Checks=rows,ExeSha256=wb.digest(exe)))
    assert all(wb.digest(Path(p))==digest for p,digest in pins.items())
    report=dict(Status='PASS_GUARDED_COMP_READ_YEAR_SELECTION_AND_ARCHIVE_DRAIN',Results=results,InputPins=pins,
                HistoricalAncestry=ancestry,ProcessAccess=False,Installed=False,PackageChanges=0,
                Limits=['World/year leases and archive drain protocol execute in owned x86; actual FM lifecycle hooks are not installed',
                        'Canonical resolver callbacks use owned current/archive pointers; production must use the existing native snapshot under the same lease',
                        'No native reset/archive replacement is allowed before READY; production boundaries and managed book publication remain pending'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins','HistoricalAncestry','Limits')}))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',required=True)
    prepare(parser.parse_args().output)
