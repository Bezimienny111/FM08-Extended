"""Protect actual G,then compare the matched controller image with held live state."""
import json,shutil,struct,subprocess,sys
from pathlib import Path
import workbench as wb
sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

def main():
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    run=wb.HERE/'runs/reputation-diagnostic-save-g-20261202-a';run.mkdir(exist_ok=False)
    save=wb.ROOT/'Dane/games/UEFA_REPUTATION_DIAG_G.fm';sha=wb.digest(save)
    companion=save.parent/'.fm08-uefa'/(sha+'.uefa');ch=wb.digest(companion)
    preserved=run/'preserved';(preserved/'.fm08-uefa').mkdir(parents=True)
    local=preserved/save.name;lc=preserved/'.fm08-uefa'/companion.name
    shutil.copyfile(save,local);shutil.copyfile(companion,lc)
    assert wb.digest(save)==wb.digest(local)==sha and wb.digest(companion)==wb.digest(lc)==ch
    wb.dump_new(run/'PRESERVED.json',dict(Save=str(save),SaveSha256=sha,Companion=str(companion),CompanionSha256=ch,
        PreservedSave=str(local),PreservedCompanion=str(lc),SourceUnchanged=True,ObservedFilePresent=True,ExplicitUserReplyReceived=False))
    package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-Diagnostics'
    dp=package/'uefa-deployment.json';d=load(dp)
    reader=wb.HERE/'runs/ucl-awards-audit-20261201-a/reader/FmLauncher.Tests.dll'
    p=subprocess.run(['dotnet',str(reader),str(local),str(dp),str(run/'decoded')],capture_output=True)
    (run/'reader.stdout').write_bytes(p.stdout);(run/'reader.stderr').write_bytes(p.stderr)
    assert p.returncode==0,'Actual matched reader refused;preserved checkpoint unchanged'
    a=load(run/'decoded/AWARDS.json');book=load(run/'decoded/section-1.json')['Value'];frame=(run/'decoded/section-6.bin').read_bytes()
    prior=wb.HERE/'runs/reputation-diagnostic-save-f-20261202-a';old=load(prior/'decoded/AWARDS.json')
    observed=wb.HERE/'runs/reputation-diagnostic-second-finals-20261202-a';proof=load(observed/'SECOND_FINALS_PASS.json')
    assert a['CareerId']==old['CareerId']=='7a3c321b-6e62-40b7-8af2-b59fee327711' and a['World']==old['World']
    assert a['RulesSha256'].lower()==d['RulesSha256'] and a['Season']==2008 and a['Sequence']>old['Sequence']
    assert book['NativeCheckpoint']['NativeSaveDate']==proof['PackedDate']==131661966 and len(frame)==8227540
    assert [y['Season'] for y in a['Years']]==[2007,2008] and [y['Credits'] for y in a['Years']]==[501,503]
    assert a['Years'][0]==old['Years'][0] and frame[64404:]==(observed/'current-finance2.bin').read_bytes()
    assert frame[33380:33380+25964]==(observed/'native/qualifying.bin').read_bytes()
    previous=[]
    for y in a['Years']:
        paid=[r for r in y['Awards'] if r['Paid']]
        key=lambda r:tuple(r[k] for k in ('TeamUid','CompetitionUid','Stage','Kind'))
        assert len(paid)==y['Credits'] and len({key(r) for r in paid})==len(paid)
        baseline=next(z for z in old['Years'] if z['Season']==y['Season'])
        current={key(r):r for r in paid}
        prior_paid=[r for r in baseline['Awards'] if r['Paid']]
        assert all(current[key(r)]==r for r in prior_paid);previous.extend(prior_paid)
    assert len(previous)==788
    slots=struct.unpack_from('<108i',frame,140);assert len(set(slots))==108
    fbook=load(prior/'decoded/section-1.json')['Value']
    for cup in (1301394,1301396,99000001):
        key=dict(CompetitionUid=cup,Season=2008,Stage=0)
        s=next(s for s in book['Stages'] if s['Key']==key);old_stage=next(s for s in fbook['Stages'] if s['Key']==key)
        assert len(s['EntrantUids'])==36 and set(s['EntrantUids'])==set(old_stage['EntrantUids'])
    rep_path=wb.HERE/'runs/ucl-awards-deferral-resume-20261201-a/reputation-20261202T140950660400Z/RESULT.json';rep=load(rep_path)
    assert rep['Pid']==25464 and rep['PackedDate']==131661966
    r=PrivateReadOnly(25464,package/d['Module']['Path'],d['Module']['Sha256'])
    try:
        assert r.u32(DATE)==131661966
        at=r.exports['fm08_uefa_private_modern_capture'];raw=r.read(at,32);h=struct.unpack('<8I',raw)
        assert h[:3]==(5,8235508,0) and h[3]>0 and h[5]==a['NativeWatermark'] and h[6:]==(1,0)
        assert r.large(at+32,len(frame))==frame
        for row in proof['Targets']:
            oldrow=next(t for t in rep['Rows'] if t['Uid']==row['Uid']);tp=oldrow['TeamPointer']
            assert r.u32(tp+0x14)==row['Uid'] and r.u32(tp+0x3C)==0
            assert struct.unpack('<H',r.read(tp+0x70,2))[0]==row['After']
        assert r.read(at,32)==raw and r.u32(DATE)==131661966
    finally:r.close()
    pins=(Path(__file__),dp,reader,run/'PRESERVED.json',run/'decoded/AWARDS.json',run/'decoded/section-1.json',run/'decoded/section-6.bin',
        prior/'decoded/AWARDS.json',prior/'decoded/section-1.json',observed/'SECOND_FINALS_PASS.json',observed/'current-finance2.bin',observed/'native/qualifying.bin',rep_path)
    summary=dict(Status='PASS_G_MATCHED1004_CREDITS_PRIOR788_EXACT_AND_FULL_NATIVE_FRAME',SaveSha256=sha,CompanionSha256=ch,
        CareerId=a['CareerId'],Season=2008,SaveDate=131661966,Sequence=a['Sequence'],NativeWatermark=a['NativeWatermark'],
        NativeCaptureHeader=list(h),NativeFrameExact=True,TotalCredits=1004,All788PreviousCreditsExact=True,
        All108PhaseClubsRetained=True,All26CurrentReputationsExact=True,InputPins={str(p):wb.digest(p) for p in pins},
        GameWrites=0,SourceDatabaseWrites=0,PackageChanges=0,
        Limits=['Saved credit archive is not an independent bank-ledger replay','Fresh-process G restoration remains pending','No count projection or old-career migration installed'])
    wb.dump_new(run/'SUMMARY.json',summary)
    print(json.dumps({k:v for k,v in summary.items() if k not in ('InputPins','Limits')}))

if __name__=='__main__':main()
