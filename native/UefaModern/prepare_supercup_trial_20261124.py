"""A separate pinned trial of the Super Cup binding; never starts or alters FM."""
from pathlib import Path
from datetime import datetime
import hashlib,json,shutil
ROOT=Path(r'J:\FM08dev')
UI=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'
F=ROOT/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
OLD=ROOT/'UEFA_Private_20261124_130539678407'
BUILD=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-143648819'
CTRL=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/private-controller-20261124-143802836'
STAGE=F/'stage-dispatch-owned-20261124-1438442854902/RESULT.json'
STATIC=UI/'supercup-static-143939583778/RESULT.json'
BIND=UI/'supercup-source-owned-20261124-1436345964636/RESULT.json'
SOURCE=UI/'supercup-source-owned-20261124-1424090265586/RESULT.json'
MANAGED=UI/'supercup-combined-managed-143941818673/owned-case/RESULT.json'
AUTH=F/'X49_HISTORY_B-authenticated-20261124-1405/RESULT.json'
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def write(p,v):p.write_text(json.dumps(v,indent=2),encoding='utf-8')
def main():
    build,ctrl,stage,static,bind,source,managed,auth=map(read,(BUILD/'RESULT.json',CTRL/'BUILD.json',STAGE,STATIC,BIND,SOURCE,MANAGED,AUTH))
    assert build['Status']=='PASS' and int(stage['StageChecks'])==83 and int(stage['ScopeChecks'])==1150
    assert static['InstallerSites']==53 and static['Prior50Preserved']
    assert managed['Checks']==14 and managed['NativeReceipts']==501
    assert bind['Status']=='PASS_OWNED_SCOPED_BINDING_NOT_FM'
    for path,digest in build['Sources'].items():assert sha(Path(path))==digest,path
    for row in ctrl['Sources']:assert sha(Path(row['Path'])).lower()==row['Sha256'].lower(),row['Path']
    for path,digest in bind['Hashes'].items():assert sha(Path(path))==digest,path
    assert sha(Path(auth['Save']))==auth['SaveSha256'] and sum(x['Credits'] for x in auth['FinancialYears'])==501
    old=read(OLD/'private-deployment.json');inventory=read(OLD/'DATABASE_INPUT.json')
    assert sha(OLD/'DATABASE_INPUT.json')==old['DatabaseSourceSha256']==old['DatabaseInput']['Sha256']
    for row in inventory:assert sha(Path(old['DatabaseInput']['Path'])/row['Path'])==row['Sha256']
    out=ROOT/('UEFA_Private_'+datetime.now().strftime('%Y%m%d_%H%M%S%f'));out.mkdir()
    for name in ('UefaPrivate.dll','UefaPrivate.runtimeconfig.json'):shutil.copyfile(CTRL/name,out/name)
    shutil.copyfile(OLD/'DATABASE_INPUT.json',out/'DATABASE_INPUT.json')
    proof=read(OLD/'runtime-binding-proof.json')
    proof.update(NativeDllSha256=sha(BUILD/'Fm08UefaDraw.dll'),ControllerSha256=sha(out/'UefaPrivate.dll'),
        NativeBuild=str(BUILD),ControllerBuild=str(CTRL),ControllerSources=ctrl['Sources'],NativeSourcePins=build['Sources'],
        NativeDispatchEvidence=str(STAGE),ManagedMoneySaveLoadEvidence=str(MANAGED),PreviousProofPreserved=str(OLD/'runtime-binding-proof.json'))
    proof['SuperCup']={'Status':'SOURCE_OWNED_READY_NOT_FM','SourceSelection':str(SOURCE),'Binding35':str(BIND),'Static53':str(STATIC),
        'ActualSource':'Existing completed phase knockouts, checked against actual native CL/EL trophy histories',
        'InitialSource':'Two explicit native seasons from authenticated domestic data, configured before game entry',
        'Rebuild':'Game thread only, canonical current-year unplayed stage, no existing calendar fixture; original D77BA0/D7D0F0',
        'Protection':'Played legacy finals unchanged; same correct pair does not rebuild; no manual stage arrays or direct seat writes',
        'Runtime':'PENDING fresh HISTORY_B load; seating and calendar fixture require actual readback'}
    proof['LoadPublication']={'Native':'phase0 published before changing load generation','Managed':'fresh whole64byte header after diagnostics',
        'OwnedEvidence':str(UI/'load-begin-publication-135450089259/RESULT.json'),'FreshRuntime':'PENDING'}
    proof['EvidenceLimit']='New combined module source/owned only; previously accepted sporting/UI runtime retained as historical evidence, not new runtime proof.'
    write(out/'runtime-binding-proof.json',proof)
    old['Module']={'Path':str(BUILD/'Fm08UefaDraw.dll'),'Sha256':sha(BUILD/'Fm08UefaDraw.dll')}
    old['ModernMoney']['RuntimeProof']={'Path':str(out/'runtime-binding-proof.json'),'Sha256':sha(out/'runtime-binding-proof.json')}
    old['ProtectedReturnCheckpoint']=old['ProtectedOldCheckpoint']
    old['ProtectedOldCheckpoint']={'Path':auth['Save'],'Sha256':auth['SaveSha256']}
    old['SuperCup']=proof['SuperCup']
    old['TrialScope']='Load existing UEFA_X49_HISTORY_B.fm and pause; authenticate501 old receipts, actual finals and new SuperCup entrants/fixture. No new career, SI or DB changes.'
    write(out/'private-deployment.json',old)
    pins=[]
    def inspect(v):
        if isinstance(v,dict):
            if isinstance(v.get('Path'),str) and isinstance(v.get('Sha256'),str) and Path(v['Path']).is_file():
                assert sha(Path(v['Path']))==v['Sha256'],v['Path'];pins.append(v['Path'])
            for x in v.values():inspect(x)
        elif isinstance(v,list):
            for x in v:inspect(x)
    inspect(old)
    write(out/'PREFLIGHT.json',{'Status':'PASS_COMBINED_SOURCE_OWNED_NOT_FM','Files':len(pins),'DatabaseFiles':len(inventory),
        'NativeBuild':str(BUILD),'ControllerBuild':str(CTRL),'Static53':str(STATIC),'Stage':str(STAGE),
        'ManagedSaveLoad':str(MANAGED),'ProtectedSaveAuth':str(AUTH),'SourceSelection':source['Status']})
    write(out/'READY.json',{'Status':'READY_NOT_STARTED_USER_CLOSE_REQUIRED','ControllerSHA256':sha(out/'UefaPrivate.dll'),
        'NativeSHA256':sha(BUILD/'Fm08UefaDraw.dll'),'ExistingSave':'UEFA_X49_HISTORY_B.fm','NoNewCareerOrEditor':True,
        'FreshRuntime':'PENDING','PreviousGameUntouched':True})
    (UI/'READY_SUPERCUP_TRIAL.txt').write_text(str(out));print(out)
if __name__=='__main__':main()
