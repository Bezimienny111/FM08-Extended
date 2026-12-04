"""Actual-controller managed encoder -> native count owner, using protected J."""
import argparse
import json
import os
from pathlib import Path
import era_consumer
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    managed=wb.HERE/'runtime/Reputation'
    history=wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a'
    original=load(history/'RESULT.json')
    assert all(wb.digest(Path(p))==digest for p,digest in original['InputPins'].items())
    preserved=load(wb.HERE/'runs/reputation-diagnostic-save-j-20261202-readback-a/PRESERVED.json')
    save=Path(preserved['PreservedSave']);companion=Path(preserved['PreservedCompanion'])
    assert wb.digest(save)==preserved['SaveSha256'] and wb.digest(companion)==preserved['CompanionSha256']
    package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace'
    deployment=package/'uefa-deployment.json';metadata=load(deployment);controller=package/metadata['Helper']['Path']
    assert wb.digest(controller)==metadata['Helper']['Sha256']==era_consumer.BASE_SHA
    files=[Path(__file__),history/'RESULT.json',save,companion,deployment,controller,
           managed/'UefaNativeRankInfoBookImage.cs',managed/'RankInfoBookImageChecks.cs',
           *[src/n for n in ('ReputationRankInfoOwner.c','ReputationRankInfoOwner.h','ReputationRankInfoQuery.h',
               'ReputationRankInfoCounts.c','ReputationRankInfoCounts.h','ReputationRankInfoBook.c','ReputationRankInfoBook.h','RankInfoBookChecks.c')],
           build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h']
    pins={str(p):wb.digest(p) for p in files};out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins))
    checker_source=out/'RankInfoBookImageChecks.cs'
    checker_source.write_text((managed/'UefaNativeRankInfoBookImage.cs').read_text(encoding='utf-8')+'\n'+
                              (managed/'RankInfoBookImageChecks.cs').read_text(encoding='utf-8'),encoding='utf-8')
    checker=era_consumer.build_check(checker_source,out/'reader',controller)
    build.run([era_consumer.DOTNET,checker,save,deployment,out/'managed'],out/'managed.log')
    image=(out/'managed/book.bin').read_bytes()
    assert image[32:]==(history/'qualifying-book.bin').read_bytes()
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in (src/'ReputationRankInfoBook.c',src/'ReputationRankInfoOwner.c',src/'ReputationRankInfoCounts.c',src/'RankInfoBookChecks.c',build.NATIVE/'Fm08UefaQualifying.c'):
        obj=out/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(build.NATIVE),'/Fo'+str(obj),source],out/(source.stem+'.build.log'),env)
    exe=out/'RankInfoBookChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    native=json.loads(build.run([exe,out/'managed/book.bin'],out/'native.log'))
    assert native['Failures']==0 and native['CountRows']==99 and native['Counts']==[r['Counts'] for r in original['Rows']]
    assert all(wb.digest(Path(p))==digest for p,digest in pins.items())
    result=dict(Status='PASS_ACTUAL_CONTROLLER_BOOK_TO_NATIVE_OWNER',Managed=load(out/'managed/RESULT.json'),Native=native,
                ExactPreviouslyAuthenticatedGraphPayload=True,BookSha256=wb.digest(out/'managed/book.bin'),
                InputPins=pins,ProcessAccess=False,Installed=False,SaveWrites=0,PackageChanges=0,
                Limits=['Cold publication format and encoder/consumer are checked; actual managed/native lifecycle transport callbacks are not wired into a launcher package'])
    wb.dump_new(out/'RESULT.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','Limits')}))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
