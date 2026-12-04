"""Run exact inherited money/save/scope regressions without mutating native builds."""
import json,subprocess,sys
from pathlib import Path
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-trace-pair-20261202-a';out.mkdir(exist_ok=False)
    parent=wb.HERE/'runs/reputation-refusals-checks-20261202-a/check_pair.py'
    build=wb.HERE/'runs/reputation-rankinfo-trace-native-20261202-a'
    report=json.loads((build/'BUILD.json').read_text(encoding='utf-8-sig'))
    assert wb.digest(build/'Fm08UefaDraw.dll')==report['CandidateNativeSha256']
    assert all(wb.digest(Path(p))==h for p,h in report['Inputs'].items())
    text=parent.read_text(encoding='utf-8-sig')
    old="BUILD=ROOT/'FM08-Database-Workbench/runs/reputation-refusals-native-20261202-a'"
    assert text.count(old)==1;text=text.replace(old,"BUILD=ROOT/'FM08-Database-Workbench/runs/reputation-rankinfo-trace-native-20261202-a'",1)
    # Never recopy baseline objects over an already authenticated derived build.
    copy="    for name in prior['FinancialMemoryCorrection']['UnchangedNativeObjects']|prior['FinancialMemoryCorrection']['ChangedNativeObjects']:\n        if name!='Fm08UefaPrivateInstall.obj':shutil.copyfile(Path(prior['NativeBuild'])/name,BUILD/name)\n"
    assert text.count(copy)==1;text=text.replace(copy,'',1)
    deps="BUILD/'ReputationInstall.obj',BUILD/'Fm08UefaDraw.lib'"
    assert text.count(deps)==1
    text=text.replace(deps,"BUILD/'ReputationInstall.obj',BUILD/'RankInfoQueryTrace.obj',BUILD/'RankInfoQueryTraceInstall.obj',BUILD/'Fm08UefaDraw.lib'",1)
    extra="    for n in ('stage-evidence','owner-evidence'):(native_out/n).mkdir()"
    assert text.count(extra)==1
    text=text.replace(extra,"    inputs.update({str(p):sha(p) for p in (closed,money_fixture,barrier_fixture,*(initial/n for n in ('initial-pending.bin','initial-qualified.bin','initial-active.bin')),*(owner_fixture/n for n in ('financial-world-initial-active.bin','financial-world-complete.bin')))})\n"+extra,1)
    tag="    (OUT/'runtime-binding-proof.json').write_text"
    assert text.count(tag)==1
    text=text.replace(tag,"    proof['RankInfoQueryTrace']={'Status':'OWNED_CHECKED_FM_STARTUP_LOAD_PENDING','SportingPolicyChanged':False,'AnnualCountProjectionIncluded':False}\n"+tag,1)
    generated=out/'check_pair.py';generated.write_text(text,encoding='utf-8')
    pins={str(p):wb.digest(p) for p in (parent,Path(__file__),generated,build/'BUILD.json',build/'Fm08UefaDraw.dll')}
    before={str(p):wb.digest(p) for p in build.iterdir() if p.is_file()}
    with (out/'run.log').open('x',encoding='utf-8') as log:
        p=subprocess.run([sys.executable,str(generated)],stdout=log,stderr=subprocess.STDOUT)
    if p.returncode:raise ValueError('Pair checks failed;retained '+str(out/'run.log'))
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    assert {str(p):wb.digest(p) for p in build.iterdir() if p.is_file()}==before
    result=json.loads((out/'pair-checks-a/RESULT.json').read_text(encoding='utf-8-sig'))
    assert result['NativeStage']==83 and result['NativeScope']==1150 and result['NativeFinance']['Checks']==2115
    wb.dump_new(out/'DELIVERY.json',dict(Status='PASS_EXACT_TRACE_NATIVE_PAIR_NO_GAME_OR_PACKAGE_MUTATION',InputPins=pins,
        NativeStage=83,NativeScope=1150,NativeFinance=2115,NativeBuildUnchanged=True,ProcessAccess=False,GameStarted=False,PackageChanges=0,
        Limits=['Owned native and managed mock regressions,not fresh FM startup or interprocess/load-window proof']))
    print(json.dumps(dict(Status='PASS_EXACT_TRACE_NATIVE_PAIR',NativeStage=83,NativeScope=1150,NativeFinance=2115,NativeBuildUnchanged=True)))

if __name__=='__main__':prepare()
