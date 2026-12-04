"""Run inherited real-object regressions on the complete count/helper candidate."""
import json,subprocess,sys
from pathlib import Path
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-full-pair-20261203-b';out.mkdir(exist_ok=False)
    parent=wb.HERE/'runs/reputation-refusals-checks-20261202-a/check_pair.py'
    native=wb.HERE/'runs/reputation-rankinfo-hookup-native-20261203-d'
    controller=wb.HERE/'runs/reputation-rankinfo-managed-plan-20261203-b/controller'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    n=load(native/'BUILD.json');c=load(controller/'build.json')
    assert wb.digest(native/'Fm08UefaDraw.dll')==n['CandidateNativeSha256']
    assert all(wb.digest(Path(p))==h for p,h in n['InputPins'].items())
    assert wb.digest(controller/'FmLauncher.dll')==c['CandidateSha256']=='d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df'
    assert all(wb.digest(controller/name)==h for name,h in c['Outputs'].items())
    text=parent.read_text(encoding='utf-8-sig')
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1,'Inherited pair anchor changed: '+old;text=text.replace(old,new,1)
    replace("BUILD=ROOT/'FM08-Database-Workbench/runs/reputation-refusals-native-20261202-a'",
        "BUILD=ROOT/'FM08-Database-Workbench/runs/reputation-rankinfo-hookup-native-20261203-d'")
    replace("sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()",
        "CTRL=ROOT/'FM08-Database-Workbench/runs/reputation-rankinfo-managed-plan-20261203-b/controller'\nsha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()")
    replace("record['Inputs']","record['InputPins']")
    replace("    for name in prior['FinancialMemoryCorrection']['UnchangedNativeObjects']|prior['FinancialMemoryCorrection']['ChangedNativeObjects']:\n        if name!='Fm08UefaPrivateInstall.obj':shutil.copyfile(Path(prior['NativeBuild'])/name,BUILD/name)\n",'')
    deps="BUILD/'ReputationInstall.obj',BUILD/'Fm08UefaDraw.lib'"
    replace(deps,"BUILD/'ReputationInstall.obj',*[BUILD/name for name in record['AddedObjects']],BUILD/'Fm08UefaDraw.lib'")
    assert text.count("BASE/'FmLauncher.dll'")==4
    text=text.replace("BASE/'FmLauncher.dll'","CTRL/'FmLauncher.dll'")
    replace("ControllerBuild=str(ec.BASE)","ControllerBuild=str(CTRL)")
    replace("    for n in ('stage-evidence','owner-evidence'):(native_out/n).mkdir()",
        "    inputs.update({str(p):sha(p) for p in (closed,money_fixture,barrier_fixture,*(initial/n for n in ('initial-pending.bin','initial-qualified.bin','initial-active.bin')),*(owner_fixture/n for n in ('financial-world-initial-active.bin','financial-world-complete.bin')))})\n    for n in ('stage-evidence','owner-evidence'):(native_out/n).mkdir()")
    replace("    (OUT/'runtime-binding-proof.json').write_text",
        "    proof['AnnualRankInfo']={'Status':'OWNED_COUNT_LOAD_INITIAL_ANNUAL_CONSTRUCTOR_BRIDGES_CHECKED_FM_PENDING','NativeBuild':str(BUILD),'ControllerBuild':str(CTRL),'CompanionSchemaChanged':False}\n    (OUT/'runtime-binding-proof.json').write_text")
    generated=out/'check_pair.py';generated.write_text(text,encoding='utf-8')
    pins={str(p):wb.digest(p) for p in (parent,Path(__file__),generated,native/'BUILD.json',controller/'build.json')}
    before={str(p):wb.digest(p) for p in native.iterdir() if p.is_file()}
    with (out/'run.log').open('x',encoding='utf-8') as stream:run=subprocess.run([sys.executable,str(generated)],stdout=stream,stderr=subprocess.STDOUT)
    if run.returncode:raise ValueError('Pair checks refused; retained '+str(out/'run.log'))
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    assert before=={str(p):wb.digest(p) for p in native.iterdir() if p.is_file()}
    result=load(out/'pair-checks-a/RESULT.json')
    assert result['NativeStage']==83 and result['NativeScope']==1150 and result['NativeFinance']['Checks']==2115
    wb.dump_new(out/'DELIVERY.json',dict(Status='PASS_COMPLETE_COUNT_NATIVE_CONTROLLER_OWNED_PAIR_NO_GAME_OR_PACKAGE_MUTATION',InputPins=pins,
        NativeSha256=n['CandidateNativeSha256'],ControllerSha256=c['CandidateSha256'],NativeStage=83,NativeScope=1150,NativeFinance=2115,
        NativeBuildUnchanged=True,ProcessAccess=False,GameStarted=False,PackageChanges=0,
        Limits=['Owned protocol/financial/stage checks,not installed FM lifecycle/annual simulation or cash ledger replay']))
    print(json.dumps(dict(Status='PASS_COMPLETE_COUNT_NATIVE_CONTROLLER_PAIR',NativeStage=83,NativeScope=1150,NativeFinance=2115)))

if __name__=='__main__':prepare()
