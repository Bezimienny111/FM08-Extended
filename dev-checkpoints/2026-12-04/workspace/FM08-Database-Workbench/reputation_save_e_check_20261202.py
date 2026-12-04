"""Preserve and authenticate this corrected-career E checkpoint;no game calls."""
import json,shutil,struct,subprocess,sys
from pathlib import Path
import workbench as wb
sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE
output=wb.HERE/'runs/reputation-diagnostic-save-e-20261202-a';output.mkdir(exist_ok=False)
save=wb.ROOT/'Dane/games/UEFA_REPUTATION_DIAG_E.fm';sha=wb.digest(save)
companion=save.parent/'.fm08-uefa'/(sha+'.uefa');ch=wb.digest(companion)
preserved=output/'preserved';preserved.mkdir();(preserved/'.fm08-uefa').mkdir()
local=preserved/save.name;lc=preserved/'.fm08-uefa'/companion.name
shutil.copyfile(save,local);shutil.copyfile(companion,lc)
assert wb.digest(save)==wb.digest(local)==sha and wb.digest(companion)==wb.digest(lc)==ch
wb.dump_new(output/'PRESERVED.json',dict(Save=str(save),SaveSha256=sha,Companion=str(companion),CompanionSha256=ch,PreservedSave=str(local),PreservedCompanion=str(lc),SourceUnchanged=True))
package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-Diagnostics'
deploy=package/'uefa-deployment.json';d=json.loads(deploy.read_text(encoding='utf-8-sig'))
reader=wb.HERE/'runs/ucl-awards-audit-20261201-a/reader/FmLauncher.Tests.dll'
p=subprocess.run(['dotnet',str(reader),str(local),str(deploy),str(output/'decoded')],capture_output=True)
(output/'reader.stdout').write_bytes(p.stdout);(output/'reader.stderr').write_bytes(p.stderr)
if p.returncode:raise ValueError('Actual matched reader refused;preserved exact checkpoint and output')
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
a=load(output/'decoded/AWARDS.json');book=load(output/'decoded/section-1.json')['Value'];frame=(output/'decoded/section-6.bin').read_bytes()
prior=wb.HERE/'runs/reputation-diagnostic-save-d-20261202-a';old=load(prior/'decoded/AWARDS.json')
assert a['CareerId']==old['CareerId']=='7a3c321b-6e62-40b7-8af2-b59fee327711' and a['World']==old['World'] and a['RulesSha256'].lower()==d['RulesSha256']
assert a['Season']==2008 and book['NativeCheckpoint']['NativeSaveDate']==131596473
assert a['Sequence']>old['Sequence'] and len(frame)==8227540
assert a['Years']==old['Years'] and sum(y['Credits'] for y in a['Years'])==501
rollover=wb.HERE/'runs/reputation-diagnostic-rollover-2008-20261202-a';graph=rollover/'native/qualifying.bin'
assert frame[33380:33380+25964]==graph.read_bytes()
assert struct.unpack_from('<H',frame,16)[0]==2008
r=PrivateReadOnly(25464,package/d['Module']['Path'],d['Module']['Sha256'])
try:
    at=r.exports['fm08_uefa_private_modern_capture'];header=r.read(at,32);h=struct.unpack('<8I',header)
    assert h[:3]==(5,8235508,0) and h[3]>0 and h[5]==a['NativeWatermark'] and h[6:]==(1,0)
    assert r.large(at+32,len(frame))==frame and r.read(at,32)==header and r.u32(DATE)==131596473
finally:r.close()
newstages=[x for x in book['Stages'] if x['Key']['Season']==2008]
assert newstages
reps=wb.HERE/'runs/ucl-awards-deferral-resume-20261201-a/reputation-20261202T131041745207Z/RESULT.json';rep=load(reps)
r=PrivateReadOnly(25464,package/d['Module']['Path'],d['Module']['Sha256'])
try:
    assert r.u32(DATE)==rep['PackedDate']==131596473
    for row in rep['Rows']:
        tp=row['TeamPointer'];assert r.u32(tp+0x14)==row['Uid'] and r.u32(tp+0x3C)==0 and struct.unpack('<H',r.read(tp+0x70,2))[0]==row['ObservedReputation']
    assert r.u32(DATE)==131596473
finally:r.close()
paths=(output/'PRESERVED.json',output/'decoded/AWARDS.json',output/'decoded/section-1.json',output/'decoded/section-6.bin',prior/'decoded/AWARDS.json',graph,deploy,reps,Path(__file__))
result=dict(Status='PASS_E_MATCHED_CURRENT2008_GRAPH_NATIVE_CAPTURE_501_OLD_CREDITS_AND_CURRENT_REPUTATIONS',SaveSha256=sha,CompanionSha256=ch,
 CareerId=a['CareerId'],Season=2008,Sequence=a['Sequence'],NativeWatermark=a['NativeWatermark'],NativeCaptureHeader=list(h),NativeFrameExact=True,
 CurrentGraphExact=True,Previous501CreditsExact=True,Current26ReputationsUnchangedSinceRolloverRead=True,NewYearStageRows=len(newstages),GameWrites=0,SourceDatabaseWrites=0,
 InputPins={str(p):wb.digest(p) for p in paths},Limits=['Native save and companion preserved exactly;native reputation persistence needs later fresh reload,not inferred from companion',
 'Annual root-count metadata has fiveconfirmed mismatches;not corrected by this save',
 'Returned-credit archive evidence,not independent whole-club cash-ledger proof'])
wb.dump_new(output/'SUMMARY.json',result)
print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','Limits')}))
