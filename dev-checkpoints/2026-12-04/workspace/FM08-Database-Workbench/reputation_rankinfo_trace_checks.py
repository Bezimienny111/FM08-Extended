"""Build a passive original-getter entry trace candidate;no game/hook installation."""
import json
import os
import re
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
import runtime_pair_checks as build
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-trace-owned-20261202-b';out.mkdir(exist_ok=False)
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    query=wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b'
    old=wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    prior=load(query/'RESULT.json');assert all(wb.digest(Path(p))==h for p,h in prior['InputPins'].items())
    assert wb.digest(old/'RankInfoCacheFixture.h')==load(old/'RESULT.json')['FixtureSha256']
    original=wb.ROOT/'fm.exe';assert wb.digest(original)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    pe=pefile.PE(str(original));raw=pe.get_data(0xD73AE0-0x400000,5)
    ins=list(Cs(CS_ARCH_X86,CS_MODE_32).disasm(raw,0xD73AE0))
    assert raw==bytes.fromhex('83ec205355') and [(i.mnemonic,i.op_str) for i in ins]==[('sub','esp, 0x20'),('push','ebx'),('push','ebp')]
    files=[Path(__file__),original,query/'RESULT.json',query/'HistoricalCountsFixture.h',old/'RankInfoCacheFixture.h',
        *[src/n for n in ('ReputationRankInfoQuery.c','ReputationRankInfoQuery.h','RankInfoQueryChecks.c','RankInfoQueryTrace.c','RankInfoQueryTrace.h','RankInfoQueryTraceChecks.c')]]
    pins={str(p):wb.digest(p) for p in files}
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for p in (src/'ReputationRankInfoQuery.c',src/'RankInfoQueryTrace.c',src/'RankInfoQueryTraceChecks.c'):
        obj=out/(p.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(query),'/I'+str(old),'/Fo'+str(obj),p],out/(p.stem+'.build.log'),env)
    exe=out/'RankInfoQueryTraceChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),'/MAP:'+str(out/'checks.map'),*objects,'kernel32.lib'],out/'link.log',env)
    log=build.run([exe,out/'trace-fixture.bin'],out/'checks.log')
    rows=[json.loads(line) for line in log.splitlines() if line.startswith('{')]
    assert len(rows)==2 and all(r['Failures']==0 for r in rows)
    assert rows[1]['OriginalQueryChecks']==966 and rows[1]['CpuComparisons']==12
    assert rows[1]['StressSelected']+rows[1]['StressBusyDrops']==4000 and rows[1]['SampleBytes']==96 and rows[1]['TraceBytes']==393296
    emitted=pefile.PE(str(exe));mapping=(out/'checks.map').read_text(encoding='utf-8-sig')
    matches=re.findall(r'^\s*\S+\s+_fm08_rank_query_trace_entry\s+([0-9A-Fa-f]+)\s+.*$',mapping,re.M)
    assert len(matches)==1;va=int(matches[0],16)
    body=emitted.get_data(va-emitted.OPTIONAL_HEADER.ImageBase,256)
    assembly=list(Cs(CS_ARCH_X86,CS_MODE_32).disasm(body,va))
    # Both observed and quota/disabled branches replay the exact displaced5.
    assert body.count(raw)==2
    wb.dump_new(out/'ENTRY.json',dict(OriginalAddress=0xD73AE0,DisplacedHex=raw.hex(),OwnedEntry=va,
        Instructions=[dict(Address=i.address,Bytes=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in assembly]))
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    report=dict(Status=rows[1]['Status'],Checks=rows[1],RetainedOriginalQueryChecks=rows[0],InputPins=pins,
        OwnedExeSha256=wb.digest(exe),FixtureSha256=wb.digest(out/'trace-fixture.bin'),
        GameCalls=0,ProcessAccess=False,GameWrites=0,PackageChanges=0,Installed=False,
        Limits=['Owned buffers and original cached getter only;no installer or private FM package in this delivery',
            'Initial/new/load contexts are intentionally raw diagnostic facts,not canonical COMP/world admission',
            'Per-generation/phase/active budget can omit later calls;limited/busy/capacity/fault/changed counters must qualify coverage',
            'After quota exhaustion,the naked fast path skips diagnostic C/FXSAVE until the trusted scalar context changes',
            'Trusted stable binding scalar pointers must be established before entry can run;not a generic arbitrary-pointer binding API',
            'Observer exceptions are isolated;original getter faults still propagate;diagnostic state uses a fixed393296bytes',
            'No actual FM startup/load-window evidence or full-XML-miss execution yet'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps(rows[1]))

if __name__=='__main__':prepare()
