"""Read exact restored G and unchanged reputation/finance owners in the QueryTrace build."""
import json,re,struct,sys,zlib
from pathlib import Path
import workbench as wb
import reputation_observer_read as observer
from reputation_rankinfo_trace_read import binding
sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

def main():
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    run=wb.HERE/'runs/reputation-query-trace-cold-g-20261202-a'
    package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace'
    dp=package/'uefa-deployment.json';d=load(dp);build=wb.HERE/'runs/reputation-rankinfo-trace-native-20261202-a';module=package/d['Module']['Path']
    report,_,_=binding(build,module)
    assert report['UnchangedParentObjects']==59 and report['ChangedObjects']==['Fm08UefaPrivateInstall.obj']
    saved=wb.HERE/'runs/reputation-diagnostic-save-g-20261202-a';preserved=load(saved/'PRESERVED.json');summary=load(saved/'SUMMARY.json')
    frame=(saved/'decoded/section-6.bin').read_bytes();awards=load(saved/'decoded/AWARDS.json')
    assert wb.digest(Path(preserved['PreservedSave']))==summary['SaveSha256'] and wb.digest(Path(preserved['PreservedCompanion']))==summary['CompanionSha256']
    old=load(wb.HERE/'runs/reputation-diagnostic-second-finals-20261202-a/native/RESULT.json');native=load(run/'native/RESULT.json')
    assert native['Pid']==14316 and native['PackedDate']==131661966
    key=lambda n:[(r['Cup'],r['Stage'],r['Actual'],r['Completed']) for r in n['Rows'] if r['Stage']]
    assert key(native)==key(old) and len(key(native))==34
    cache=lambda n:[(c['Cup'],v['Level'],v['NumberTeams'],v['StageLabel'],bytes.fromhex(v['RawHex'])[8:10],bytes.fromhex(v['RawHex'])[12:16]) for c in n['Competitions'] for v in c['RootRankCache']]
    assert cache(native)==cache(old) and len(cache(native))==33
    assert (run/'native/qualifying.bin').read_bytes()==frame[33380:33380+25964]
    rep_path=wb.HERE/'runs/ucl-awards-deferral-resume-20261201-a/reputation-20261202T150835453320Z/RESULT.json';rep=load(rep_path)
    final_path=wb.HERE/'runs/reputation-diagnostic-second-finals-20261202-a/SECOND_FINALS_PASS.json';final=load(final_path)
    assert rep['Pid']==14316 and rep['PackedDate']==131661966 and not rep['MissingUids']
    expected={t['Uid']:t['After'] for t in final['Targets']}
    assert len(rep['Rows'])==len(expected)==26
    for row in rep['Rows']:
        assert not row['IdentityReview'] and row['NativeTeamType']==0 and row['ObservedClubFirstTeam'] and row['ObservedReputation']==expected[row['Uid']]
    layout_path=wb.HERE/'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json';layout=load(layout_path)['OwnerLayout']
    mapping=(build/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    def rva(name,obj):
        match=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9A-Fa-f]+)\s+(?:f\s+)?'+re.escape(obj)+r'\s*$',mapping,re.M)
        assert len(match)==1,(name,obj)
        return int(match[0],16)-0x10000000
    r=PrivateReadOnly(14316,module,report['CandidateNativeSha256'])
    try:
        assert r.u32(DATE)==131661966
        at=r.exports['fm08_uefa_private_modern_load_control'];header=r.read(at,64);control=struct.unpack('<16I',header)
        assert control[:5]==(5,8262444,7,1,0) and control[13]==1 and control[15]==1 and control[14]==summary['NativeWatermark'] and 0<control[12]<1024
        pathraw=r.read(at+64,(control[12]+1)*2);assert pathraw[-2:]==b'\0\0'
        loaded=pathraw[:-2].decode('utf-16-le');assert Path(loaded).resolve()==Path(preserved['Save']).resolve()
        restore=r.large(at+layout['load_restore'],len(frame));assert restore==frame
        obsat=r.exports['fm08_reputation_events'];obshead=r.read(obsat,observer.HEADER);obsraw=r.large(obsat,observer.STATE_BYTES);obs=observer.decode(obsraw)
        assert all(obs[k]==0 for k in ('count','refused','overwritten','busy_drops','exhausted'))
        assert r.u32(r.exports['fm08_reputation_install_result'])==1
        entry=r.read(0xC9CFA0,12);assert entry[0]==0xE9 and entry[5:]==bytes.fromhex('66894170c20400')
        assert 0xC9CFA5+struct.unpack_from('<i',entry,1)[0]==r.base+rva('_fm08_rep_entry','ReputationObserver.obj')
        assert obsat==r.base+rva('_fm08_reputation_events','<common>')
        loc=r.base+rva('_owner','Fm08UefaPrivateModernOwner.obj');active=r.base+rva('_active4','Fm08UefaFinancialWorld2.obj')
        owner=r.u32(loc);assert owner and r.u32(active)==owner
        head=r.read(owner,layout['owner_pending']+4)
        assert struct.unpack_from('<I',head,layout['owner_epoch'])[0]==control[6]
        assert struct.unpack_from('<i',head,layout['owner_enabled'])[0]==1 and struct.unpack_from('<i',head,layout['owner_pending'])[0]==0
        finance=struct.unpack_from('<I',head,layout['owner_finance'])[0];actual=r.large(finance,layout['finance_bytes'])
        assert actual==frame[layout['world_finance']:] and struct.unpack_from('<4I',actual)[:3]==(2,8163136,2)
        credits=[]
        for i in range(2):
            year=16+i*27120;season=struct.unpack_from('<i',actual,year)[0]
            paid=[struct.unpack_from('<8i',actual,year+368+j*32) for j in range(836) if struct.unpack_from('<i',actual,year+368+j*32+28)[0]]
            assert season==awards['Years'][i]['Season'] and len(paid)==awards['Years'][i]['Credits']
            assert len({tuple(row[:4]) for row in paid})==len(paid)
            credits.append(dict(Season=season,Credits=len(paid)))
        assert [x['Credits'] for x in credits]==[501,503]
        assert r.large(finance,len(actual))==actual and r.read(owner,len(head))==head and r.u32(loc)==owner and r.u32(active)==owner
        assert r.read(obsat,observer.HEADER)==obshead==obsraw[:observer.HEADER] and r.read(at,64)==header and r.read(at+64,len(pathraw))==pathraw and r.u32(DATE)==131661966
        remote_reads,remote_bytes=r.reads,r.bytes_read
    finally:r.close()
    # Keep full passive evidence without duplicating uncompressed multi-MB data.
    for name,value in [('restored-world4',restore),('current-finance2',actual)]:
        p=run/(name+'.zlib');p.write_bytes(zlib.compress(value));assert zlib.decompress(p.read_bytes())==value
    (run/'observer.bin').write_bytes(obsraw)
    wb.dump_new(run/'LEGACY_READER_REFUSAL.json',dict(Status='EXPECTED_OLD_BUILD_STATUS_GUARD_REFUSED_NEW_QUERYTRACE_BEFORE_PROCESS_ACCESS',OldReaderUnchanged=True,Reason='Wrong observer build',Replacement='Dedicated exact-querytrace binding and entry/map verification in reputation_query_trace_cold_g.py'))
    pins=(Path(__file__),Path(observer.__file__),build/'BUILD.json',build/'Fm08UefaDraw.map',dp,layout_path,saved/'PRESERVED.json',saved/'SUMMARY.json',saved/'decoded/section-6.bin',rep_path,final_path,run/'native/RESULT.json')
    result=dict(Status='PASS_COLD_G_QUERYTRACE_FULL_RESTORE_CURRENT1004_CREDITS_26_REPUTATIONS',Pid=14316,LauncherPid=11028,PackedDate=131661966,LoadedPath=loaded,
        ModernLoadControl=list(control),CurrentFinance2Exact=True,FullRestoredWorld4Exact=True,Credits=credits,TotalCredits=1004,
        ReputationsExact=26,KoDefinitionsExact=34,RootCacheRowsExact=33,ObserverAttempts=0,GameCalls=0,GameWrites=0,RemoteReads=remote_reads,RemoteBytes=remote_bytes,
        InputPins={str(p):wb.digest(p) for p in pins},Limits=['Current returned-credit archive exact,not an independent whole-club cash-ledger replay','Query trace has a bounded exhausted measurement window;no claim of universal query coverage','Annual count projection/owner not installed'])
    wb.dump_new(run/'RESULT.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','Limits','ModernLoadControl')}))

if __name__=='__main__':main()
