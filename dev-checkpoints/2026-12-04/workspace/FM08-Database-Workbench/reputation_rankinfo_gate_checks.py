"""Exercise typed native mutation wrappers around the original archive setter."""
import argparse
import json
import os
import struct
from pathlib import Path
import pefile
import capstone
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    previous=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/RESULT.json'
    before=wb.HERE/'runs/reputation-rankinfo-gate-before-20261203-a'
    dispatch_before=wb.HERE/'runs/reputation-rankinfo-dispatch-before-20261203-a'
    ancestry={}
    for path,digest in load(previous)['InputPins'].items():
        p=Path(path);candidate=before/p.name if p.parent==src and (before/p.name).is_file() else p
        if wb.digest(candidate)!=digest and p.parent==src and (dispatch_before/p.name).is_file():candidate=dispatch_before/p.name
        if wb.digest(candidate)!=digest:raise ValueError('Previous source ancestry differs: '+path)
        ancestry[path]=dict(Path=str(candidate),Sha256=digest)
    book=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/book.bin'
    raw_book=book.read_bytes();assert struct.unpack('<8I',raw_book[:32])==(0x4B424B52,1,77924,7,152224,3,2007,2009)
    history=wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a'
    assert raw_book[32:]==(history/'qualifying-book.bin').read_bytes() and wb.digest(history/'qualifying-book.bin')==load(history/'RESULT.json')['BookSha256']
    original=wb.ROOT/'fm.exe';assert wb.digest(original)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    raw=pefile.PE(str(original)).get_data(0xDAE620-0x400000,0x2F)
    md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    instructions=list(md.disasm(raw,0xDAE620));assert sum(i.size for i in instructions)==len(raw)
    assert [(i.address,i.op_str) for i in instructions if i.mnemonic=='call']==[(0xDAE631,'dword ptr [eax]')]
    assert [(i.address,i.op_str) for i in instructions if i.mnemonic=='ret']==[(0xDAE63E,'4'),(0xDAE64C,'4')]
    for i in instructions:
        if i.mnemonic.startswith('j'):assert 0xDAE620<=i.operands[0].imm<0xDAE64F
        for op in i.operands:
            if op.type==capstone.CS_OP_MEM:assert op.mem.base or op.mem.index
    query=wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b'
    cache=wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    files=[Path(__file__),previous,book,history/'RESULT.json',history/'qualifying-book.bin',original,
           query/'HistoricalCountsFixture.h',cache/'RankInfoCacheFixture.h',
           *[src/n for n in ('ReputationRankInfoQuery.c','ReputationRankInfoQuery.h','RankInfoQueryChecks.c',
               'ReputationRankInfoOwner.c','ReputationRankInfoOwner.h','ReputationRankInfoCounts.c','ReputationRankInfoCounts.h',
               'ReputationRankInfoBinding.c','ReputationRankInfoBinding.h','ReputationRankInfoBook.c','ReputationRankInfoBook.h',
               'ReputationRankInfoGate.c','ReputationRankInfoGate.h','ReputationRankInfoCalls.c','ReputationRankInfoCalls.h','RankInfoGateChecks.c')],
           *[src/n for n in ('ReputationRankInfoDispatch.c','ReputationRankInfoDispatch.h','RankInfoDispatchChecks.c')],
           build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h']
    pins={str(p):wb.digest(p) for p in files};out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,HistoricalAncestry=ancestry))
    (out/'RankInfoArchiveFixture.h').write_text('static const unsigned char archive_replace_raw[]={'+','.join(map(str,raw))+'};',encoding='ascii')
    wb.dump_new(out/'ORIGINAL.json',dict(Start=0xDAE620,End=0xDAE64F,Hex=raw.hex(),Instructions=[dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in instructions]))
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in [src/(name+'.c') for name in ('ReputationRankInfoQuery','ReputationRankInfoOwner','ReputationRankInfoCounts','ReputationRankInfoBinding','ReputationRankInfoBook','ReputationRankInfoGate','ReputationRankInfoCalls','ReputationRankInfoDispatch','RankInfoGateChecks','RankInfoDispatchChecks')]+[build.NATIVE/'Fm08UefaQualifying.c']:
        obj=out/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(build.NATIVE),'/I'+str(query),'/I'+str(cache),'/I'+str(out),'/Fo'+str(obj),source],out/(source.stem+'.build.log'),env)
    exe=out/'RankInfoGateChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*[o for o in objects if o.stem!='RankInfoDispatchChecks'],'kernel32.lib'],out/'link.log',env)
    results=[]
    for case in range(9):
        row=json.loads(build.run([exe,book,case],out/('case-'+str(case)+'.log')))
        assert row['Failures']==0 and row['Case']==case
        results.append(row)
    dispatch_exe=out/'RankInfoDispatchChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(dispatch_exe),*[o for o in objects if o.stem!='RankInfoGateChecks'],'kernel32.lib'],out/'dispatch-link.log',env)
    dispatch=json.loads(build.run([dispatch_exe,book],out/'dispatch.log').strip().splitlines()[-1])
    assert dispatch['Failures']==0 and dispatch['Rows']==66
    assert all(wb.digest(Path(p))==digest for p,digest in pins.items())
    report=dict(Status='PASS_TYPED_NATIVE_MUTATION_WRAPPERS_DISPATCH_AND_ORIGINAL_ARCHIVE_SETTER',Cases=results,Dispatch=dispatch,
                InputPins=pins,HistoricalAncestry=ancestry,ProcessAccess=False,Installed=False,PackageChanges=0,
                Limits=['Original DAE620 setter and cached D73AE0 execute in owned x86,not the full archive loader/reset/root destructor',
                        'Wrapper original lookup/year/clear/teardown callbacks are explicit owned fixtures; actual FM hook installation and held-frame attestation remain pending'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins','HistoricalAncestry','Limits')}))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
