"""Create a separate, pinned history-getter trial; no process or source-data writes."""
from datetime import datetime
from pathlib import Path
import argparse,hashlib,json,shutil

ROOT=Path(r'J:\FM08dev')
UI=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'
F=ROOT/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
OLD=ROOT/'UEFA_Private_20261124_110215067692'
BUILD=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-121515463'
STAGE=F/'stage-dispatch-owned-20261124-1215533632356/RESULT.json'
OWNED=UI/'history-owned-20261124-121455812/RESULT.json'
STATIC=UI/'history-static-121733301481/RESULT.json'
H=F/'X49_JAN_H-authenticated-20261123-210543-416225/RESULT.json'
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def write(p,v):p.write_text(json.dumps(v,indent=2),encoding='utf-8')
def main():
    global BUILD,STAGE,OWNED,STATIC,H
    parser=argparse.ArgumentParser()
    parser.add_argument('--native-build',type=Path,default=BUILD)
    parser.add_argument('--stage-proof',type=Path,default=STAGE)
    parser.add_argument('--owned-proof',type=Path,default=OWNED)
    parser.add_argument('--static-proof',type=Path,default=STATIC)
    parser.add_argument('--save-auth',type=Path,default=H)
    args=parser.parse_args();BUILD=args.native_build;STAGE=args.stage_proof;OWNED=args.owned_proof;STATIC=args.static_proof;H=args.save_auth
    build=read(BUILD/'RESULT.json');stage=read(STAGE);owned=read(OWNED);static=read(STATIC);h=read(H)
    assert build['Status']=='PASS' and int(stage['StageChecks'])==83 and int(stage['ScopeChecks'])==1150
    assert owned['Status']=='PASS_OWNED_X86_NOT_FM' and owned['Checks']>=(75 if owned.get('NativeFinalCommit') else 33) and static['InstallerSites']==50
    credits=sum(y['Credits'] for y in h['FinancialYears'])
    assert sha(Path(h['Save']))==h['SaveSha256'] and credits in (393,1005)
    save_name=Path(h['Save']).name
    for name,digest in build['Sources'].items():assert sha(Path(name))==digest,name
    for name,digest in owned['SourcePins'].items():assert sha(Path(name))==digest,name
    manifest=read(OLD/'private-deployment.json');oldproof=read(OLD/'runtime-binding-proof.json')
    inventory=read(OLD/'DATABASE_INPUT.json');db=Path(manifest['DatabaseInput']['Path'])
    for row in inventory:assert sha(db/row['Path'])==row['Sha256'],row['Path']
    assert sha(OLD/'DATABASE_INPUT.json')==manifest['DatabaseSourceSha256']==manifest['DatabaseInput']['Sha256']
    assert sha(OLD/'UefaPrivate.dll')==oldproof['ControllerSha256']=='4d2be2e573532de45b143160684d9e5fb66aa9410bdf5e234cbb9205647adcbf'
    assert sha(Path(manifest['ProtectedOldCheckpoint']['Path']))==manifest['ProtectedOldCheckpoint']['Sha256']
    out=ROOT/('UEFA_Private_'+datetime.now().strftime('%Y%m%d_%H%M%S%f'));out.mkdir()
    for name in ('UefaPrivate.dll','UefaPrivate.runtimeconfig.json','DATABASE_INPUT.json'):shutil.copyfile(OLD/name,out/name)
    proof=dict(oldproof)
    proof.update(NativeDllSha256=sha(BUILD/'Fm08UefaDraw.dll'),NativeBuild=str(BUILD),
        NativeDispatchEvidence=str(STAGE),PreviousProofPreserved=str(OLD/'runtime-binding-proof.json'),
        PreviousProofSha256=sha(OLD/'runtime-binding-proof.json'),NativeSourcePins=build['Sources'],
        EvidenceLimit='New history getter source/owned only. Prior menu/Rules/Italy summary accepted; Germany summary unavailable. New module runtime pending.')
    history={'Status':'SOURCE_OWNED_READY_NOT_FM','Checks':str(OWNED),'Static':str(STATIC),
        'CallSite':'D74F84 virtual1B0 exact6bytes -> scoped final-pair getter RET12',
        'NativeOwner':'D74EF0 and DB37E0 retain history allocation/archive/year/serialization',
        'ActualGap':str(UI/'native-history-gap-20261124-120026050339/RESULT.json'),
        'CurrentJAlreadyPlayedSuperCup':'PROTECTED_NOT_RETROACTIVELY_CHANGED','Runtime':'NOT_STARTED',
        'FreshFinalCommit':bool(owned.get('NativeFinalCommit')),
        'CompletionScope':'New phase5 bit0->1 only, same epoch, ready modern runtime; native D74EF0 commit + readback, no13D clear or old completed/load repair',
        'Next':f'Load existing {save_name}, authenticate full state, then inspect actual final history and future SuperCup entrants'}
    proof['NativeHistory']=history
    proof['MenuUi']=dict(proof['MenuUi'],Prior5caRuntime='USERPASS absent Intertoto, four cups open; counters Hidden1/Stock0/Refused0',
        Prior5caEvidence=str(UI/'summary-publication-live-20261124-114222548539/RESULT.json'))
    write(out/'runtime-binding-proof.json',proof)
    manifest['Module']={'Path':str(BUILD/'Fm08UefaDraw.dll'),'Sha256':sha(BUILD/'Fm08UefaDraw.dll')}
    manifest['ModernMoney']['RuntimeProof']={'Path':str(out/'runtime-binding-proof.json'),'Sha256':sha(out/'runtime-binding-proof.json')}
    manifest['TrialScope']=f'Existing {save_name}: authenticate{credits}receipts, then actual finals/history. No newcareer/SI/database edits; H/J remain protected.'
    manifest['ProtectedReturnCheckpoint']=manifest['ProtectedOldCheckpoint']
    manifest['ProtectedOldCheckpoint']={'Path':h['Save'],'Sha256':h['SaveSha256']}
    manifest['NativeHistory']=history
    manifest['CurrentStatusOverride']={'Menu':'Prior5ca USER/RUNTIME PASS; new module not started',
        'DomesticRules':'Prior415 coexistence USERPASS; no new sporting changes',
        'Summary':'Italy/reload USERPASS; Germany unavailable in this save, open UI gap',
        'EarlyStart':'Existing January2007 runtime series passed; no new January test claimed for new history module',
        'WholeModuleSwitchAndDbFilter':'DESIGN_ONLY_NOT_PUBLIC_LAUNCHER'}
    write(out/'private-deployment.json',manifest)
    pins=[]
    def inspect(v):
        if isinstance(v,dict):
            if isinstance(v.get('Path'),str) and isinstance(v.get('Sha256'),str) and Path(v['Path']).is_file():
                assert sha(Path(v['Path']))==v['Sha256'],v['Path'];pins.append(v['Path'])
            for child in v.values():inspect(child)
        elif isinstance(v,list):
            for child in v:inspect(child)
    inspect(manifest)
    assert sha(out/'DATABASE_INPUT.json')==manifest['DatabaseSourceSha256']
    write(out/'PREFLIGHT.json',{'Status':'PASS_SOURCE_AND_OWNED_NOT_FM','ManifestFilePins':len(pins),
        'DatabaseFiles':len(inventory),'InventoryFileSha256':sha(out/'DATABASE_INPUT.json'),
        'HSaveAndCompanionAuthenticated':str(H),'JProtected':True,'NoGameChanges':True,
        'NativeSources':len(build['Sources']),'Stage':str(STAGE),'Owned':str(OWNED),'Static':str(STATIC)})
    write(out/'READY.json',{'Status':'READY_NOT_STARTED_USER_CLOSE_REQUIRED','PreviousPackage':str(OLD),
        'ControllerSha256':sha(out/'UefaPrivate.dll'),'NativeSha256':sha(BUILD/'Fm08UefaDraw.dll'),
        'NativeBuild':str(BUILD),'HistoryGetterChecks':owned['Checks'],'NativeStage':83,'LoadScope':1150,
        'RulesUnchanged':True,'SourceBindingUnchanged':True,'ProtectedSave':save_name,
        'Next':f'Fresh process only after user closes current FM; load {save_name} and pause first; do not overwrite checkpoints'})
    (UI/'READY_HISTORY_TRIAL.txt').write_text(str(out));print(out);print(sha(BUILD/'Fm08UefaDraw.dll'))
if __name__=='__main__':main()
