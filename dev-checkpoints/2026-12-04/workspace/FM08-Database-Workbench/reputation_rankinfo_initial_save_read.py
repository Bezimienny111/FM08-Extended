"""Preserve and authenticate a first-career save, its book and current capture."""
import argparse,json,shutil,struct,subprocess,sys,zlib
from pathlib import Path
import era_consumer as ec
import workbench as wb
from reputation_rankinfo_live_read import binding,load

def check(package,save,output,pid):
    package,save,out=map(lambda p:Path(p).resolve(),(package,save,output))
    assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    d,n,module,build,symbols,branches=binding(package)
    assert n['CandidateNativeSha256']=='913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1'
    initial_dir=wb.HERE/'runs/reputation-rankinfo-initial-live-20261203-b';initial=load(initial_dir/'RESULT.json')
    assert initial['Pid']==pid and initial['CountRows']==33 and initial['Credits']==0
    assert all(wb.digest(Path(p))==h for p,h in initial['InputPins'].items())
    tools={};tool_pins={}
    for kind,relative in [('read','reputation-rankinfo-save-a-20261203-c/reader'),('book','reputation-rankinfo-save-c-20261203-c/book-reader')]:
        folder=wb.HERE/'runs'/relative;record=load(folder/'build.json')
        assert record['controller_sha256']==d['Helper']['Sha256']
        assert all(wb.digest(folder/name)==h for name,h in record['outputs'].items())
        assert wb.digest(Path(record['source']))==record['source_sha256']
        tool_pins.update({str(folder/name):h for name,h in record['outputs'].items()})
        tool_pins[str(folder/'build.json')]=wb.digest(folder/'build.json')
        tool_pins[record['source']]=record['source_sha256'];tools[kind]=folder/'FmLauncher.Tests.dll'
    save_sha=wb.digest(save);companion=save.parent/'.fm08-uefa'/(save_sha+'.uefa');companion_sha=wb.digest(companion)
    out.mkdir();preserved=out/'preserved';(preserved/'.fm08-uefa').mkdir(parents=True)
    local=preserved/save.name;local_companion=preserved/'.fm08-uefa'/companion.name
    shutil.copyfile(save,local);shutil.copyfile(companion,local_companion)
    assert wb.digest(local)==save_sha and wb.digest(local_companion)==companion_sha
    wb.dump_new(out/'PRESERVED.json',dict(Save=str(save),SaveSha256=save_sha,Companion=str(companion),CompanionSha256=companion_sha,
                                       PreservedSave=str(local),PreservedCompanion=str(local_companion)))
    def run(args,name):
        p=subprocess.run(list(map(str,args)),capture_output=True)
        (out/(name+'.stdout')).write_bytes(p.stdout);(out/(name+'.stderr')).write_bytes(p.stderr)
        assert p.returncode==0,'Readback refused: '+name
        return json.loads(p.stdout)
    run([ec.DOTNET,tools['read'],local,package/'uefa-deployment.json',out/'decoded'],'readback')
    decoded=out/'decoded';awards=load(decoded/'AWARDS.json');runs=load(decoded/'section-1.json')['Value']
    assert awards['Season']==2007 and awards['Sequence']>0 and not awards['Years']
    checkpoint=runs['NativeCheckpoint'];assert checkpoint['NativeSaveDate']==initial['PackedDate']
    frame=(decoded/'section-6.bin').read_bytes();assert len(frame)==8227540
    assert struct.unpack_from('<5I',frame)==(4,8227540,1,awards['NativeWatermark'],2007)
    assert frame[33380:33380+25964]==(initial_dir/'current-qualifying.bin').read_bytes()
    initial_finance=zlib.decompress((initial_dir/'finance2.bin.zlib').read_bytes())
    assert frame[64404:]==initial_finance,'First save changed the zero-payment financial image'
    result=run([ec.DOTNET,tools['book'],local,package/'uefa-deployment.json',out/'book.bin'],'book-check')
    assert (result['Bytes'],result['Years'],result['First'],result['Last'])==(25996,1,2007,2007)
    book=(out/'book.bin').read_bytes()
    assert struct.unpack_from('<8I',book)==(0x4B424B52,1,25996,1,initial['CountHeader'][7],1,2007,2007)
    assert book[32:]==frame[33380:33380+25964]
    oracle=wb.HERE/'runs/reputation-historical-counts-20261202-b/ReadHistoricalRankCounts.exe'
    assert wb.digest(oracle)==initial['InputPins'][str(oracle)]
    (out/'saved-qualifying.bin').write_bytes(book[32:])
    assert run([oracle,out/'saved-qualifying.bin'],'native-counts')==initial['Years'][0]
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    reader=PrivateReadOnly(pid,module,n['CandidateNativeSha256'])
    try:
        assert reader.u32(0x1B1EE14)==initial['PackedDate'] and reader.u32(0x1911160)==initial['CountHeader'][7]
        ca=reader.exports['fm08_reputation_rankinfo_control'];ch=reader.read(ca,64)
        assert list(struct.unpack('<16I',ch))==initial['CountHeader']
        owner=reader.u32(reader.base+symbols['owner']);oh=reader.read(owner,48)
        assert list(struct.unpack('<10IQ',oh))==initial['OwnerHeader']
        assert reader.read(owner+48,72)==(initial_dir/'owner-book.bin').read_bytes()
        at=reader.exports['fm08_uefa_private_modern_capture'];raw=reader.read(at,32);h=struct.unpack('<8I',raw)
        assert h[:3]==(5,8235508,0) and h[3]>0 and h[4:6]==(1,awards['NativeWatermark']) and h[7]==0
        actual=reader.large(at+32,len(frame));assert actual==frame,'Saved World4 must match actual first save capture exactly'
        assert reader.read(at,32)==raw and reader.read(ca,64)==ch and reader.read(owner,48)==oh
        assert reader.u32(0x1B1EE14)==initial['PackedDate']
        reads,read_bytes=reader.reads,reader.bytes_read
    finally:reader.close()
    (out/'live-world4.bin.zlib').write_bytes(zlib.compress(actual));assert zlib.decompress((out/'live-world4.bin.zlib').read_bytes())==actual
    assert wb.digest(save)==wb.digest(local)==save_sha and wb.digest(companion)==wb.digest(local_companion)==companion_sha
    assert all(wb.digest(Path(p))==h for p,h in tool_pins.items())
    pins={**tool_pins,**{str(p):wb.digest(p) for p in (Path(__file__),package/'uefa-deployment.json',package/'FmLauncher.dll',module,build,
          initial_dir/'RESULT.json',initial_dir/'current-qualifying.bin',initial_dir/'finance2.bin.zlib',initial_dir/'owner-book.bin',
          out/'PRESERVED.json',decoded/'AWARDS.json',decoded/'section-6.bin',out/'book.bin',oracle)}}
    summary=dict(Status='PASS_FIRST_CAREER_MATCHED_SAVE_33_COUNTS_AND_EXACT_NATIVE_CAPTURE',Save=str(save),SaveSha256=save_sha,
        CompanionSha256=companion_sha,PackedDate=initial['PackedDate'],Season=2007,SourceEpoch=1,
        CareerId=awards['CareerId'],World=awards['World'],Sequence=awards['Sequence'],RevisionId=awards['RevisionId'],
        NativeWatermark=awards['NativeWatermark'],CountRows=33,Years=initial['Years'],Credits=0,
        CurrentGraphRawExact=True,FinanceRawExact=True,WholeCaptureRawExact=True,CaptureHeader=list(h),
        Pid=pid,RemoteReads=reads,RemoteBytes=read_bytes,GameWrites=0,EngineCalls=0,InputPins=pins,
        Limits=['Actual first save validated; first same-process reload and early qualifying progression remain required',
                'Matched domain/financial facts,not independent whole-club cash-ledger replay'])
    wb.dump_new(out/'SUMMARY.json',summary)
    print(json.dumps({k:v for k,v in summary.items() if k not in ('InputPins','Limits','Years','World')}))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',required=True);p.add_argument('--save',required=True);p.add_argument('--output',required=True);p.add_argument('--pid',type=int,required=True)
    a=p.parse_args();check(a.package,a.save,a.output,a.pid)
