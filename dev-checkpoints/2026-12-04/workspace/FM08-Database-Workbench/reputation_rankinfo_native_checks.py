"""Exercise production rank-info resolver/frame with owned native bindings."""
import argparse,json,os
from pathlib import Path
import workbench as wb
import runtime_pair_checks as build

def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    parent=wb.HERE/'runs/reputation-rankinfo-install-20261203-d/RESULT.json'
    previous=json.loads(parent.read_text(encoding='utf-8-sig'))
    before=wb.HERE/'runs/reputation-rankinfo-hookup-native-20261203-b';ancestry={}
    for path,h in previous['InputPins'].items():
        candidate=Path(path)
        if wb.digest(candidate)!=h and candidate.parent==src:candidate=before/(candidate.name+'.before-plan')
        assert wb.digest(candidate)==h,'Historical installer input differs: '+path
        ancestry[path]=dict(Path=str(candidate),Sha256=h)
    gate=wb.HERE/'runs/reputation-rankinfo-dispatch-20261203-c'
    query=wb.HERE/'runs/reputation-rankinfo-query-candidate-20261202-b'
    cache=wb.HERE/'runs/reputation-rankinfo-cache-20261202-b'
    book=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/book.bin'
    names=('ReputationRankInfoQuery','ReputationRankInfoOwner','ReputationRankInfoCounts','ReputationRankInfoBinding',
        'ReputationRankInfoBook','ReputationRankInfoGate','ReputationRankInfoCalls','ReputationRankInfoDispatch',
        'ReputationRankInfoRuntime','ReputationRankInfoInstall','ReputationRankInfoNative','ReputationRankInfoConstructor','RankInfoNativeChecks')
    paths=[Path(__file__),parent,book,gate/'RankInfoArchiveFixture.h',query/'HistoricalCountsFixture.h',cache/'RankInfoCacheFixture.h',
        *[src/(n+'.c') for n in names],*[src/(n+'.h') for n in names[:-1]],src/'RankInfoQueryChecks.c',src/'RankInfoGateChecks.c',src/'RankInfoSites.h',
        build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h',build.NATIVE/'Fm08UefaPrivateLoad.h',build.NATIVE/'Fm08UefaPrivateTransport.h']
    pins={str(p):wb.digest(p) for p in paths};out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,ParentEvidence=wb.digest(parent),HistoricalAncestry=ancestry))
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in [src/(n+'.c') for n in names]+[build.NATIVE/'Fm08UefaQualifying.c']:
        obj=out/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            *['/I'+str(p) for p in (src,build.NATIVE,build.REF,gate,query,cache)],'/Fo'+str(obj),source],out/(source.stem+'.build.log'),env)
    exe=out/'RankInfoNativeChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    result=json.loads(build.run([exe,book],out/'checks.log').strip().splitlines()[-1]);assert result['Failures']==0
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_PRODUCTION_NATIVE_RESOLVER_FRAME_OWNED_NOT_INSTALLED',Owned=result,InputPins=pins,
        ProcessAccess=False,HooksInstalled=False,PackageChanges=0,
        Limits=['Production fixed native addresses are compiled,not executed against FM','Owned current lookup/root fixture,not original C21500 execution',
            'Initial/annual publication and derived PrivateInstall/GUI package remain pending']))
    print(json.dumps(result))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
