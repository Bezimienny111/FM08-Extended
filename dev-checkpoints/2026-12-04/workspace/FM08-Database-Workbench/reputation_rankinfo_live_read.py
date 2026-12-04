"""Exact count-candidate binding;optional passive read only,never call FM."""
import argparse,json,re,struct,sys
from pathlib import Path
import pefile
import workbench as wb

def load(p):return json.loads(Path(p).read_text(encoding='utf-8-sig'))
def binding(package):
    package=Path(package).resolve();d=load(package/'uefa-deployment.json');build=Path(d['AnnualRoundCounts']['NativeBuild']);n=load(build)
    module=package/d['Module']['Path'];helper=package/d['Helper']['Path']
    assert n['Status']=='COMPILED_REAL_PRIVATEINSTALL_LOAD4_COUNT_NATIVE_NOT_PACKAGED_OR_FM_PROVEN'
    assert wb.digest(module)==n['CandidateNativeSha256']==d['Module']['Sha256']
    assert wb.digest(helper)==d['Helper']['Sha256']=='d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df'
    assert all(wb.digest(Path(p))==h for p,h in n['InputPins'].items())
    pe=pefile.PE(str(module));mapping=(build.parent/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    def rva(name,obj):
        rows=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9A-Fa-f]+)\s+(?:f\s+)?'+re.escape(obj)+r'\s*$',mapping,re.M)
        assert len(rows)==1,(name,obj);return int(rows[0],16)-pe.OPTIONAL_HEADER.ImageBase
    symbols={}
    names=[('owner','_owner','ReputationRankInfoRuntime.obj'),('finance_owner','_owner','Fm08UefaPrivateModernOwner.obj'),
        ('finance_active','_active4','Fm08UefaFinancialWorld2.obj'),('year','@fm08_reputation_rankinfo_year@24','ReputationRankInfoCalls.obj'),
        ('annual','@fm08_uefa_private_annual_entry@24','Fm08UefaPrivateInstall.obj')]
    for key,name,obj in names:symbols[key]=rva(name,obj)
    endpoints=[(0xD73AE0,'@fm08_reputation_rankinfo_dispatch@20','ReputationRankInfoDispatch.obj'),
        (0xD80AA0,'@fm08_reputation_rankinfo_lookup@12','ReputationRankInfoCalls.obj'),
        (0xDAE620,'@fm08_reputation_rankinfo_replace@12','ReputationRankInfoCalls.obj'),
        (0xD77BA0,'@fm08_reputation_rankinfo_clear@8','ReputationRankInfoCalls.obj'),
        (0xDB8650,'@fm08_reputation_rankinfo_teardown@8','ReputationRankInfoCalls.obj'),
        (0xD805B0,'@fm08_reputation_rankinfo_constructor@20','ReputationRankInfoConstructor.obj')]
    branches={at:rva(name,obj) for at,name,obj in endpoints}
    exports={x.name.decode():x.address for x in pe.DIRECTORY_ENTRY_EXPORT.symbols if x.name}
    for key in ('fm08_reputation_rankinfo_control','fm08_reputation_rankinfo_install_result'):
        assert exports[key]==n['Exports'][key]
    return d,n,module,build,symbols,branches

def capture(package,output,pid=None):
    output=Path(output).resolve();assert not output.exists() and (wb.HERE/'runs').resolve() in output.parents
    d,n,module,build,symbols,branches=binding(package)
    protected=wb.HERE/'runs/reputation-diagnostic-save-j-20261202-readback-a';saved=load(protected/'PRESERVED.json')
    assert wb.digest(Path(saved['PreservedSave']))==saved['SaveSha256'] and wb.digest(Path(saved['PreservedCompanion']))==saved['CompanionSha256']
    history=load(wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a/RESULT.json')
    pins={str(p):wb.digest(p) for p in (Path(__file__),Path(package)/'uefa-deployment.json',build,build.parent/'Fm08UefaDraw.map',module,
        protected/'PRESERVED.json',protected/'decoded/section-6.bin',wb.HERE/'runs/reputation-rankinfo-j-history-20261203-a/RESULT.json')}
    if pid is None:
        output.mkdir(exist_ok=False);result=dict(Status='PASS_EXACT_COMPLETE_COUNT_CANDIDATE_BINDING_NO_PROCESS_ACCESS',Symbols=symbols,
            Branches=branches,InputPins=pins,GameWrites=0,EngineCalls=0,ProcessAccess=False)
        wb.dump_new(output/'RESULT.json',result);return {k:v for k,v in result.items() if k!='InputPins'}
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    layout_path=wb.HERE/'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json';layout=load(layout_path)['OwnerLayout']
    pins[str(layout_path)]=wb.digest(layout_path);frame=(protected/'decoded/section-6.bin').read_bytes()
    r=PrivateReadOnly(pid,module,n['CandidateNativeSha256'])
    try:
        date=r.u32(DATE);assert date==131662070,'First count trial requires protected J on4September2009'
        assert r.u32(r.exports['fm08_reputation_rankinfo_install_result'])==1
        for at,offset in branches.items():
            raw=r.read(at,5);assert raw[0]==0xE9 and at+5+struct.unpack_from('<i',raw,1)[0]==r.base+offset
        raw=r.read(0xD648F0,5);assert raw[0]==0xE9;guard=0xD648F5+struct.unpack_from('<i',raw,1)[0];g=r.read(guard,46)
        assert g[:3]==bytes.fromhex('9c60fc') and g[3:19]==bytes.fromhex('ff742434')*4
        assert g[25]==0xE8 and guard+30+struct.unpack_from('<i',g,26)[0]==r.base+symbols['annual']
        assert g[36]==0xE9 and guard+41+struct.unpack_from('<i',g,37)[0]==r.base+symbols['year']
        assert g[41:]==bytes.fromhex('619dc21000')
        ca=r.exports['fm08_reputation_rankinfo_control'];ch=r.read(ca,64);h=struct.unpack('<16I',ch)
        la=r.exports['fm08_uefa_private_modern_load_control'];lh=r.read(la,64);l=struct.unpack('<16I',lh)
        assert h[0:4]==(1,64+32+301*25964,2,1) and h[5]==1 and h[9]==1 and not h[15]
        assert l[0:5]==(5,8262444,7,1,0) and l[13]==1 and l[15]==1
        assert h[6]==l[6] and h[7]==l[7]==152224 and h[8]==l[3] and h[11]==l[5] and h[12:15]==(3,2007,2009)
        assert r.large(la+2112,len(frame))==frame,'Restored World4 differs from protected J'
        owner=r.u32(r.base+symbols['owner']);assert owner;oh=r.read(owner,48);o=struct.unpack('<10IQ',oh)
        assert o[1]==1 and o[2]==h[6] and o[3]==h[7] and o[8]==3 and o[10]>0
        raw_book=r.read(owner+48,o[8]*72);rows=[]
        for i in range(o[8]):
            year=struct.unpack_from('<i',raw_book,i*72)[0];values=list(struct.unpack_from('<33h',raw_book,i*72+4))
            counts=[values[k*11:(k+1)*11] for k in range(3)];assert year==history['Rows'][i]['Season'] and counts==history['Rows'][i]['Counts']
            rows.append(dict(Season=year,Counts=counts))
        financial=r.u32(r.base+symbols['finance_owner']);assert financial and r.u32(r.base+symbols['finance_active'])==financial
        fh=r.read(financial,layout['owner_pending']+4)
        assert struct.unpack_from('<I',fh,layout['owner_epoch'])[0]==l[6]
        assert struct.unpack_from('<i',fh,layout['owner_enabled'])[0]==1 and not struct.unpack_from('<i',fh,layout['owner_pending'])[0]
        fp=struct.unpack_from('<I',fh,layout['owner_finance'])[0];finance=r.large(fp,layout['finance_bytes'])
        assert finance==frame[layout['world_finance']:];credits=[]
        for i in range(3):
            at=16+i*27120;season=struct.unpack_from('<i',finance,at)[0]
            paid=[struct.unpack_from('<8i',finance,at+368+j*32) for j in range(836) if struct.unpack_from('<i',finance,at+368+j*32+28)[0]]
            assert len({tuple(row[:4]) for row in paid})==len(paid);credits.append(dict(Season=season,Credits=len(paid)))
        assert [x['Credits'] for x in credits]==[501,503,286]
        assert r.read(ca,64)==ch and r.read(la,64)==lh and r.read(owner,48)==oh and r.read(owner+48,len(raw_book))==raw_book
        assert r.u32(r.base+symbols['owner'])==owner and r.u32(DATE)==date
        result=dict(Status='PASS_ACTUAL_COUNT_STARTUP_J_RESTORE_THREE_YEAR_OWNER_1290_CREDITS',Pid=pid,PackedDate=date,
            CountHeader=list(h),LoadHeader=list(l),OwnerHeader=list(o),CountRows=99,Years=rows,Credits=credits,
            RemoteReads=r.reads,RemoteBytes=r.bytes_read,ProcessAccess=True,GameWrites=0,EngineCalls=0,InputPins=pins,
            Limits=['Installed entry and actual immutable count-book proof,not per-getter execution tracing',
                'Exact returned-credit archive,not independent whole-club bank-ledger replay','UI/current-archive switching and later progression remain separate trials'])
    finally:r.close()
    assert all(wb.digest(Path(p))==v for p,v in pins.items());output.mkdir(exist_ok=False);wb.dump_new(output/'RESULT.json',result)
    return {k:v for k,v in result.items() if k not in ('InputPins','Years','CountHeader','LoadHeader','OwnerHeader','Limits')}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--pid',type=int)
    a=p.parse_args();print(json.dumps(capture(a.package,a.output,a.pid)))
