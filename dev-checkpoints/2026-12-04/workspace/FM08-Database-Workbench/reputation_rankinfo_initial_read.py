"""Prove actual first-world initial publication, without using load-era assumptions."""
import argparse,json,re,struct,subprocess,sys,zlib
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import binding,load

def capture(package,output,pid):
    package,out=Path(package).resolve(),Path(output).resolve()
    assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    d,n,module,build,symbols,branches=binding(package)
    assert n['CandidateNativeSha256']=='913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1'
    layout_path=wb.HERE/'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json';layout=load(layout_path)['OwnerLayout']
    oracle=wb.HERE/'runs/reputation-historical-counts-20261202-b/ReadHistoricalRankCounts.exe'
    oracle_receipt=wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a/RESULT.json'
    source_receipt=wb.HERE/'runs/reputation-historical-counts-20261202-b/RESULT.json'
    assert wb.digest(oracle)==load(oracle_receipt)['InputPins'][str(oracle)]=='db7de5cf4c0f307cd9d9e33231db07e74af493e9f74f68a591c1556506fb90ae'
    source_pins=load(source_receipt)['InputPins']
    source_paths=[wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'/name for name in
                  ('ReputationRankInfoCounts.c','ReputationRankInfoCounts.h','ReadHistoricalRankCounts.c')]
    source_paths += [wb.ROOT/'FmLauncher/native/UefaModern'/name for name in ('Fm08UefaQualifying.c','Fm08UefaQualifying.h')]
    assert all(wb.digest(p)==source_pins[str(p)] for p in source_paths)
    pins={str(p):wb.digest(p) for p in (Path(__file__),package/'uefa-deployment.json',module,build,
          build.parent/'Fm08UefaDraw.map',package/'FmLauncher.dll',layout_path,oracle,oracle_receipt,source_receipt,*source_paths)}
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    mapping=(build.parent/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    reader=PrivateReadOnly(pid,module,n['CandidateNativeSha256']);proofs=[]
    def held(at,size):
        value=reader.read(at,size);proofs.append((at,value));return value
    def runtime(name):
        rows=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9A-Fa-f]+)\s+Fm08UefaRuntime.obj\s*$',mapping,re.M)
        assert len(rows)==1,name
        return reader.base+int(rows[0],16)-0x10000000
    try:
        date=reader.u32(0x1B1EE14);token=reader.u32(0x1911160)
        assert date==131530939,'Initial standard English7July2007 checkpoint required'
        assert reader.u32(reader.exports['fm08_reputation_rankinfo_install_result'])==1
        for at,offset in branches.items():
            raw=held(at,5);assert raw[0]==0xE9 and at+5+struct.unpack_from('<i',raw,1)[0]==reader.base+offset
        ca=reader.exports['fm08_reputation_rankinfo_control'];ch=held(ca,64);h=struct.unpack('<16I',ch)
        assert h[:7]==(1,7815260,2,1,1,1,1) and h[7]==token and h[8:11]==(1,2,25996)
        assert h[11] and h[12:]==(1,2007,2007,0)
        la=reader.exports['fm08_uefa_private_modern_load_control'];lh=held(la,64)
        assert struct.unpack('<16I',lh)==(5,8262444,*([0]*14)),'First career must not inherit any load generation'
        aa=reader.exports['fm08_uefa_annual_boundary_control'];ah=held(aa,64);a=struct.unpack('<16I',ah)
        assert a[:7]==(2,140964,1,0,2,1,1) and a[7]==0 and a[8:11]==(2007,2007,token)
        assert a[12:15]==(1301394,3,1) and a[15]>0,'Initial ACK,not annual renewal'
        packet=held(ca+64,h[10]);assert struct.unpack_from('<8I',packet)==(0x4B424B52,1,25996,1,token,1,2007,2007)
        owner=reader.u32(reader.base+symbols['owner']);oh=held(owner,48);o=struct.unpack('<10IQ',oh)
        assert o==(0,1,1,token,0,0,0,1,1,0,1),'Actual first publication must drain all provisional pins'
        book=held(owner+48,72);assert struct.unpack_from('<i',book)[0]==2007
        counts=list(struct.unpack_from('<33h',book,4));year=dict(Season=2007,Counts=[counts[k*11:(k+1)*11] for k in range(3)])
        graph=held(runtime('_qualifying'),25964);q=struct.unpack_from('<27i',graph)
        assert q[:3]==(2,25964,2007) and q[25]==0,'No qualification results before this checkpoint'
        status_raw=held(runtime('_status'),76);status=struct.unpack('<19i',status_raw)
        assert status[0]==1 and status[2]==1 and status[6]==0 and status[11:14]==(0,0,0) and status[17:]==(2,1)
        assert reader.u32(runtime('_phase_season'))==2007 and not reader.u32(runtime('_annual_phases_active'))
        assert reader.u32(runtime('_initial_qualifying'))==reader.u32(runtime('_initial_mode_selected'))==1
        setup=struct.unpack('<7I',held(runtime('_setup'),28));assert setup[0]==1
        comps=[]
        for uid,cp in zip((1301394,1301396,99000001),(setup[3],setup[4],setup[6])):
            raw=held(cp,256)
            assert struct.unpack_from('<I',raw)[0]==0x15F6D4C and struct.unpack_from('<i',raw,20)[0]==uid
            assert struct.unpack_from('<H',raw,216)[0]==2007 and 0<raw[212]<=13
            comps.append(dict(Cup=uid,Stages=raw[212]))
        finance_owner=reader.u32(reader.base+symbols['finance_owner'])
        assert finance_owner and reader.u32(reader.base+symbols['finance_active'])==finance_owner
        fh=held(finance_owner,layout['owner_pending']+4)
        assert struct.unpack_from('<I',fh,layout['owner_epoch'])[0]==1
        assert struct.unpack_from('<i',fh,layout['owner_enabled'])[0]==1 and not struct.unpack_from('<i',fh,layout['owner_pending'])[0]
        fp=struct.unpack_from('<I',fh,layout['owner_finance'])[0];finance=reader.large(fp,layout['finance_bytes'])
        f=struct.unpack_from('<4I',finance);assert f[:2]==(2,8163136) and f[2]<=1
        credits=[]
        for i in range(f[2]):
            off=16+i*27120;fy,flags,events,initial=struct.unpack_from('<4I',finance,off)
            paid=[struct.unpack_from('<8i',finance,off+368+j*32) for j in range(836) if struct.unpack_from('<i',finance,off+368+j*32+28)[0]]
            assert fy==2007 and not paid
            credits.append(dict(Season=fy,Credits=len(paid),Flags=flags,Events=events,Initial=initial))
        for at,raw in proofs:assert reader.read(at,len(raw))==raw,'Paused checkpoint moved'
        assert reader.u32(0x1B1EE14)==date and reader.u32(0x1911160)==token
        assert reader.large(fp,len(finance))==finance
        reads,read_bytes=reader.reads,reader.bytes_read
    finally:reader.close()
    out.mkdir()
    (out/'transport-book.bin').write_bytes(packet);(out/'owner-book.bin').write_bytes(book)
    (out/'current-qualifying.bin').write_bytes(graph);(out/'finance2.bin.zlib').write_bytes(zlib.compress(finance))
    assert zlib.decompress((out/'finance2.bin.zlib').read_bytes())==finance
    validations=[]
    for label,raw in [('initial-staged',packet[32:]),('current-live',graph)]:
        path=out/(label+'.bin');path.write_bytes(raw)
        result=subprocess.run([str(oracle),str(path)],capture_output=True)
        (out/(label+'.stdout')).write_bytes(result.stdout);(out/(label+'.stderr')).write_bytes(result.stderr)
        assert result.returncode==0 and json.loads(result.stdout)==year,'Native count builder disagrees with actual owner'
        validations.append(label)
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status='PASS_ACTUAL_FRESH_INITIAL_KIND2_PUBLICATION_33_COUNTS_NO_PRIOR_LOAD',Pid=pid,PackedDate=date,
                CountHeader=list(h),LoadHeader=list(struct.unpack('<16I',lh)),AnnualHeader=list(a),OwnerHeader=list(o),
                Years=[year],CountRows=33,ValidatedGraphs=validations,DrawnMask=q[24],CompletedMask=q[25],
                Competitions=comps,Credits=0,FinancialYears=credits,RuntimeStatus=list(status),
                RemoteReads=reads,RemoteBytes=read_bytes,GameWrites=0,EngineCalls=0,InputPins=pins,
                Limits=['Actual initial book/publication; matched save/load and early qualifying progression remain required',
                        'Zero current returned-credit receipts,not independent whole-club cash-ledger proof'])
    wb.dump_new(out/'RESULT.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','RuntimeStatus','Limits')}))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',required=True);p.add_argument('--output',required=True);p.add_argument('--pid',type=int,required=True)
    a=p.parse_args();capture(a.package,a.output,a.pid)
