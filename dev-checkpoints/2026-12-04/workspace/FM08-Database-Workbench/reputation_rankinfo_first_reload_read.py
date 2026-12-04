"""Passive first NEW_A reload: initial epoch1 -> loaded epoch2, one-year book."""
import argparse,json,struct,sys,zlib
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import binding,load

def capture(package,output,pid):
    package,out=Path(package).resolve(),Path(output).resolve()
    assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    d,n,module,build,symbols,branches=binding(package)
    assert n['CandidateNativeSha256']=='913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1'
    saved_root=wb.HERE/'runs/reputation-rankinfo-save-new-a-20261203-a'
    summary,saved=load(saved_root/'SUMMARY.json'),load(saved_root/'PRESERVED.json')
    previous_path=wb.HERE/'runs/reputation-rankinfo-initial-live-20261203-b/RESULT.json';before=load(previous_path)
    assert summary['Status']=='PASS_FIRST_CAREER_MATCHED_SAVE_33_COUNTS_AND_EXACT_NATIVE_CAPTURE'
    assert pid==before['Pid']==summary['Pid'] and summary['Credits']==0 and before['LoadHeader'][3]==0
    assert all(wb.digest(Path(p))==h for p,h in {**summary['InputPins'],**before['InputPins']}.items())
    for key,hashkey in [('Save','SaveSha256'),('Companion','CompanionSha256'),('PreservedSave','SaveSha256'),('PreservedCompanion','CompanionSha256')]:
        assert wb.digest(Path(saved[key]))==saved[hashkey]
    controller_build=Path(d['AnnualRoundCounts']['ControllerBuild']);controller=load(controller_build)
    load_source=controller_build.parent/'sources/UefaPrivateLoadMonitor.cs'
    assert wb.digest(controller_build.parent/'FmLauncher.dll')==d['Helper']['Sha256']==controller['CandidateSha256']
    assert wb.digest(load_source)==wb.digest(wb.ROOT/'FmLauncher/src/FmLauncher/UefaPrivateLoadMonitor.cs')
    source=load_source.read_text(encoding='utf-8-sig')
    assert 'BitConverter.GetBytes(U(24)).CopyTo(restore,8);' in source
    assert 'BitConverter.GetBytes(U(24)).CopyTo(restore,fullOffset+UefaNativeFullImage.PhaseOffset+80);' in source
    frame_path=saved_root/'decoded/section-6.bin';book_path=saved_root/'book.bin'
    frame,staged=frame_path.read_bytes(),book_path.read_bytes()
    assert len(frame)==8227540 and len(staged)==25996
    source_epoch=struct.unpack_from('<I',frame,8)[0];assert source_epoch==1
    layout_path=wb.HERE/'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json';layout=load(layout_path)['OwnerLayout']
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    reader=PrivateReadOnly(pid,module,n['CandidateNativeSha256'])
    try:
        assert reader.u32(0x1B1EE14)==summary['PackedDate']
        assert reader.u32(reader.exports['fm08_reputation_rankinfo_install_result'])==1
        for at,offset in branches.items():
            code=reader.read(at,5);assert code[0]==0xE9 and at+5+struct.unpack_from('<i',code,1)[0]==reader.base+offset
        la=reader.exports['fm08_uefa_private_modern_load_control'];lh=reader.read(la,64);l=struct.unpack('<16I',lh)
        assert l[:5]==(5,8262444,7,before['LoadHeader'][3]+1,0)
        assert l[6:9]==(before['CountHeader'][6]+1,before['CountHeader'][7],summary['PackedDate'])
        assert l[13:]==(1,summary['NativeWatermark'],1) and 0<l[12]<1024
        path_raw=reader.read(la+64,(l[12]+1)*2);assert path_raw[-2:]==b'\0\0'
        loaded=path_raw[:-2].decode('utf-16-le');assert Path(loaded).resolve()==Path(saved['Save']).resolve()
        ca=reader.exports['fm08_reputation_rankinfo_control'];ch=reader.read(ca,64);h=struct.unpack('<16I',ch)
        assert h[:4]==(1,7815260,2,1) and h[4:6]==(before['CountHeader'][4]+1,1)
        assert h[6:9]==(l[6],l[7],l[3]) and h[9:12]==(1,len(staged),l[5]) and h[12:]==(1,2007,2007,0)
        expected_frame,expected_book=bytearray(frame),bytearray(staged)
        for offset in (8,136):struct.pack_into('<I',expected_frame,offset,l[6])
        struct.pack_into('<I',expected_book,12,l[6])
        restored=reader.large(la+layout['load_restore'],len(frame))
        assert restored==expected_frame,'Restore changed outside exact production two-word epoch rebind'
        assert reader.read(ca+64,len(staged))==expected_book
        owner=reader.u32(reader.base+symbols['owner']);oh=reader.read(owner,48);o=struct.unpack('<10IQ',oh)
        assert o[1:4]==(1,l[6],l[7]) and o[4:7]==(0,0,0) and o[8]==1 and o[10]==before['OwnerHeader'][10]+1
        book=reader.read(owner+48,72);assert book==(previous_path.parent/'owner-book.bin').read_bytes()
        assert struct.unpack_from('<i',book)[0]==2007 and list(struct.unpack_from('<33h',book,4))==sum(summary['Years'][0]['Counts'],[])
        financial=reader.u32(reader.base+symbols['finance_owner'])
        assert financial and reader.u32(reader.base+symbols['finance_active'])==financial
        fh=reader.read(financial,layout['owner_pending']+4)
        assert struct.unpack_from('<I',fh,layout['owner_epoch'])[0]==l[6]
        assert struct.unpack_from('<i',fh,layout['owner_enabled'])[0]==1 and not struct.unpack_from('<i',fh,layout['owner_pending'])[0]
        fp=struct.unpack_from('<I',fh,layout['owner_finance'])[0];finance=reader.large(fp,layout['finance_bytes'])
        assert finance==frame[layout['world_finance']:],'Financial image changed after first reload'
        assert reader.read(la,64)==lh and reader.read(ca,64)==ch and reader.read(ca+64,len(staged))==expected_book
        assert reader.u32(reader.base+symbols['owner'])==owner and reader.read(owner+48,72)==book
        after=struct.unpack('<10IQ',reader.read(owner,48));assert after[:9]==o[:9] and after[10]==o[10]
        assert reader.read(financial,len(fh))==fh and reader.u32(0x1B1EE14)==summary['PackedDate']
        reads,read_bytes=reader.reads,reader.bytes_read
    finally:reader.close()
    out.mkdir();(out/'restored-world4.bin.zlib').write_bytes(zlib.compress(restored));(out/'owner-book.bin').write_bytes(book)
    assert zlib.decompress((out/'restored-world4.bin.zlib').read_bytes())==restored
    paths=[Path(__file__),Path(saved['Save']),Path(saved['Companion']),saved_root/'SUMMARY.json',saved_root/'PRESERVED.json',
           frame_path,book_path,previous_path,controller_build,load_source,layout_path,module,build,package/'uefa-deployment.json']
    result=dict(Status='PASS_FIRST_NEW_A_RELOAD_EPOCH2_33_COUNTS_ZERO_CREDITS',Pid=pid,PackedDate=summary['PackedDate'],
                LoadedPath=loaded,SaveSha256=saved['SaveSha256'],CompanionSha256=saved['CompanionSha256'],
                LoadHeader=list(l),CountHeader=list(h),OwnerHeader=list(o),SourceEpoch=source_epoch,LiveEpoch=l[6],
                LoadGeneration=l[3],ReboundWords=[8,136],RestoredImageExactAfterTwoWordRebind=True,
                TransportBookExactAfterEpochRebind=True,CountRows=33,Credits=0,FinanceRawExact=True,
                Reads=reads,ReadBytes=read_bytes,GameWrites=0,EngineCalls=0,InputPins={str(p):wb.digest(p) for p in paths},
                Limits=['Actual first same-process reload; early qualifying progression and historical multi-year replay remain separate',
                        'No independent whole-club cash-ledger proof'])
    wb.dump_new(out/'RESULT.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','Limits')}))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',required=True);p.add_argument('--output',required=True);p.add_argument('--pid',type=int,required=True)
    a=p.parse_args();capture(a.package,a.output,a.pid)
