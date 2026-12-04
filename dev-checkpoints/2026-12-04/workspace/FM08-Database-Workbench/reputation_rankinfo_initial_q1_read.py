"""Passive initial Q1 progress: actual outcomes, next fields and immutable counts."""
import argparse,json,re,struct,subprocess,sys,zlib
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import binding,load

def capture(package,output,pid):
    package,out=Path(package).resolve(),Path(output).resolve()
    assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    d,n,module,build,symbols,branches=binding(package)
    assert n['CandidateNativeSha256']=='913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1'
    before_path=wb.HERE/'runs/reputation-rankinfo-reload-new-a-20261203-b/native/RESULT.json';before=load(before_path)
    initial_dir=wb.HERE/'runs/reputation-rankinfo-initial-live-20261203-b';initial=load(initial_dir/'RESULT.json')
    saved_root=wb.HERE/'runs/reputation-rankinfo-save-new-a-20261203-a'
    assert pid==before['Pid']==initial['Pid'] and before['CountRows']==33
    assert all(wb.digest(Path(p))==h for p,h in {**before['InputPins'],**initial['InputPins']}.items())
    original=(initial_dir/'current-qualifying.bin').read_bytes()
    layout_path=wb.HERE/'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json';layout=load(layout_path)['OwnerLayout']
    mapping=(build.parent/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    reader=PrivateReadOnly(pid,module,n['CandidateNativeSha256']);proofs=[]
    def held(at,size):
        value=reader.read(at,size);proofs.append((at,value));return value
    def runtime(name):
        rows=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9A-Fa-f]+)\s+Fm08UefaRuntime.obj\s*$',mapping,re.M)
        assert len(rows)==1,name
        return reader.base+int(rows[0],16)-0x10000000
    try:
        date=reader.u32(0x1B1EE14);assert date==131530953,'Paused21July2007 required'
        assert reader.u32(reader.exports['fm08_reputation_rankinfo_install_result'])==1
        for at,offset in branches.items():
            raw=held(at,5);assert raw[0]==0xE9 and at+5+struct.unpack_from('<i',raw,1)[0]==reader.base+offset
        ca=reader.exports['fm08_reputation_rankinfo_control'];ch=held(ca,64)
        assert list(struct.unpack('<16I',ch))==before['CountHeader']
        owner=reader.u32(reader.base+symbols['owner']);oh=held(owner,48)
        assert list(struct.unpack('<10IQ',oh))==before['OwnerHeader']
        book=held(owner+48,72);assert book==(initial_dir/'owner-book.bin').read_bytes()
        assert struct.unpack_from('<i',book)[0]==2007
        assert list(struct.unpack_from('<33h',book,4))==sum(initial['Years'][0]['Counts'],[])
        expected_packet=bytearray((saved_root/'book.bin').read_bytes());struct.pack_into('<I',expected_packet,12,before['LiveEpoch'])
        assert held(ca+64,len(expected_packet))==expected_packet
        status=struct.unpack('<19i',held(runtime('_status'),76))
        assert status[0]==1 and status[2]==1 and status[6]==0 and status[17:]==(2,before['LiveEpoch'])
        assert reader.u32(runtime('_phase_season'))==2007 and not reader.u32(runtime('_annual_phases_active'))
        assert reader.u32(runtime('_initial_qualifying'))==1
        graph=held(runtime('_qualifying'),25964);q=struct.unpack_from('<27I',graph)
        assert q[:3]==(2,25964,2007) and q[25]==((1<<0)|(1<<7)|(1<<12))
        assert q[24]&initial['DrawnMask']==initial['DrawnMask']
        assert graph[:96]==original[:96] and graph[108:11372]==original[108:11372],'Frozen initial cohorts changed'
        for node in range(19):
            if initial['DrawnMask']&(1<<node):
                off=11372+node*512;assert graph[off:off+512]==original[off:off+512],'Previously drawn pairs changed'
        financial=reader.u32(reader.base+symbols['finance_owner'])
        assert financial and reader.u32(reader.base+symbols['finance_active'])==financial
        fh=held(financial,layout['owner_pending']+4)
        assert struct.unpack_from('<I',fh,layout['owner_epoch'])[0]==before['LiveEpoch']
        assert struct.unpack_from('<i',fh,layout['owner_enabled'])[0]==1 and not struct.unpack_from('<i',fh,layout['owner_pending'])[0]
        fp=struct.unpack_from('<I',fh,layout['owner_finance'])[0];finance=reader.large(fp,layout['finance_bytes'])
        assert finance==zlib.decompress((initial_dir/'finance2.bin.zlib').read_bytes())
        for at,raw in proofs:assert reader.read(at,len(raw))==raw,'Paused state moved'
        assert reader.large(fp,len(finance))==finance and reader.u32(0x1B1EE14)==date
        reads,read_bytes=reader.reads,reader.bytes_read
    finally:reader.close()
    out.mkdir();(out/'qualifying.bin').write_bytes(graph);(out/'owner-book.bin').write_bytes(book)
    (out/'finance2.bin.zlib').write_bytes(zlib.compress(finance))
    def run(exe,name):
        result=subprocess.run([str(exe),str(out/'qualifying.bin')],capture_output=True)
        (out/(name+'.stdout')).write_bytes(result.stdout);(out/(name+'.stderr')).write_bytes(result.stderr)
        assert result.returncode==0,'Detached graph check refused: '+name
        return json.loads(result.stdout)
    oracle=wb.HERE/'runs/reputation-q2-outcomes-20261202-b/Readback.exe'
    oracle_receipt=wb.HERE/'runs/reputation-q2-outcomes-20261202-b/RESULT.json';receipt=load(oracle_receipt)
    assert wb.digest(oracle)==receipt['exe_sha256']=='e52efc43ac16ddb85f2d800958a98bbc3d83db0077e07393b0fb6cb028e7a388'
    assert all(wb.digest(Path(p))==h for p,h in receipt['input_pins'].items())
    outcomes=run(oracle,'outcomes');assert outcomes['season']==2007 and {x['node'] for x in outcomes['nodes']}=={0,7,12}
    counts=initial['Years'][0]['Counts'];expected=[counts[c][10] for c in range(3)]
    assert [len(x['winners']) for x in outcomes['nodes']]==expected
    ties=sum(len(x['winners']) for x in outcomes['nodes']);assert ties==sum(expected)==43
    field_root=wb.HERE/'runs/reputation-rankinfo-q1-fields-reader-20261203-a';field_build=load(field_root/'BUILD.json');field_exe=field_root/'ReadQualifyingFields.exe'
    assert wb.digest(field_exe)==field_build['ExeSha256']
    assert all(wb.digest(Path(p))==h for p,h in field_build['InputPins'].items())
    fields=run(field_exe,'next-fields');assert fields['Season']==2007
    drawn={i for i in range(19) if q[24]&(1<<i)};assert {x['Node'] for x in fields['Nodes']}==drawn
    next_nodes={x['Node']:x for x in fields['Nodes'] if not x['Completed']}
    assert set(next_nodes)=={1,4,8,13,16}
    assert {x['Node'] for x in fields['Nodes'] if x['Completed']}=={0,7,12}
    assert all(len(set(x['Pairs']))==x['Teams'] for x in fields['Nodes'])
    pins={str(p):wb.digest(p) for p in (Path(__file__),before_path,initial_dir/'RESULT.json',initial_dir/'current-qualifying.bin',
          initial_dir/'owner-book.bin',initial_dir/'finance2.bin.zlib',saved_root/'book.bin',layout_path,module,build,
          build.parent/'Fm08UefaDraw.map',package/'uefa-deployment.json',oracle,oracle_receipt,field_exe,field_root/'BUILD.json')}
    pins.update(receipt['input_pins']);pins.update(field_build['InputPins'])
    report=dict(Status='PASS_INITIAL_Q1_43_TIES_FIVE_Q2_FIELDS_33_COUNTS_UNCHANGED',Pid=pid,PackedDate=date,Season=2007,
                CountHeader=before['CountHeader'],OwnerHeader=before['OwnerHeader'],CountRows=33,
                DrawnMask=q[24],CompletedMask=q[25],CompletedRounds=3,ResolvedTies=ties,
                Q1Ties=expected,NextFieldsValidated=5,NextFields=list(next_nodes.values()),
                FrozenDirectCohortsExact=True,PriorDrawnPairsExact=True,Credits=0,FinanceRawExact=True,
                RuntimeStatus=list(status),RemoteReads=reads,RemoteBytes=read_bytes,GameWrites=0,EngineCalls=0,InputPins=pins,
                Limits=['Actual native graph outcomes/routes; matched saved-domain result reconstruction follows',
                        'Financial activation is not yet due; no whole-club cash-ledger proof'])
    wb.dump_new(out/'RESULT.json',report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins','Limits','RuntimeStatus','NextFields')}))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',required=True);p.add_argument('--output',required=True);p.add_argument('--pid',type=int,required=True)
    a=p.parse_args();capture(a.package,a.output,a.pid)
