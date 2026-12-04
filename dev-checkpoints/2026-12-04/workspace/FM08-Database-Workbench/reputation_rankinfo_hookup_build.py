"""Build a separate real native count candidate from authenticated parent COFFs."""
import argparse,json,os,shutil,struct
from pathlib import Path
import pefile
import workbench as wb
import runtime_pair_checks as build

def load4_coff_agreement(a,b):
    def decode(raw):
        h=struct.unpack_from('<HHIIIHH',raw);assert h[0]==0x14C and h[5]==0
        sections=[struct.unpack_from('<8sIIIIIIHHI',raw,20+40*i) for i in range(h[1])]
        return h,sections
    ah,aa=decode(a);bh,bb=decode(b);assert (ah[0:2],ah[4:])==(bh[0:2],bh[4:])
    debug=[i for i,s in enumerate(aa) if s[0]==b'.debug$S'];assert len(debug)==1;debug=debug[0]
    for i,(x,y) in enumerate(zip(aa,bb)):
        assert x[0:3]==y[0:3] and x[7:]==y[7:] and x[6]==y[6]==0
        assert i==debug or x[3]==y[3]
        ar=a[x[4]:x[4]+x[3]] if x[4] else b'';br=b[y[4]:y[4]+y[3]] if y[4] else b''
        assert a[x[5]:x[5]+10*x[7]]==b[y[5]:y[5]+10*y[7]]
        if i==debug:
            assert x[-1]==y[-1]==0x42100040
            def cv(raw):
                signature,kind,size=struct.unpack_from('<III',raw);assert signature==4 and kind==0xF1
                assert size<=len(raw)-12 and not any(raw[12+size:])
                n,t,sig=struct.unpack_from('<HHI',raw,12);assert t==0x1101 and sig==0
                path=raw[20:12+2+n];assert path.endswith(b'\0')
                return path,raw[12+2+n:12+size]
            ap,ac=cv(ar);bp,bc=cv(br);assert ac==bc and ap.endswith(b'BaselineLoad4.obj\0') and bp.endswith(b'Fm08UefaPrivateLoad4.obj\0')
        elif x[0].rstrip(b'\0')==b'.chks64':
            assert x[-1]==y[-1]==0xA00 and len(ar)==len(br)==8*len(aa)
            assert ar[:8*debug]==br[:8*debug] and ar[8*(debug+1):]==br[8*(debug+1):]
        else:assert ar==br,'Runtime section differs: '+str((i,x[0]))
    sa=bytearray(a[ah[3]:ah[3]+18*ah[4]]);sb=bytearray(b[bh[3]:bh[3]+18*bh[4]])
    symbol=0;debug_aux=0
    while symbol<ah[4]:
        e=sa[18*symbol:18*(symbol+1)];n=e[17]
        if e[:8]==b'.debug$S':
            assert e[16]==3 and n==1 and struct.unpack_from('<h',e,12)[0]==debug+1
            at=18*(symbol+1);assert struct.unpack_from('<I',sa,at)[0]==aa[debug][3] and struct.unpack_from('<I',sb,at)[0]==bb[debug][3]
            sa[at:at+4]=sb[at:at+4]=b'\0'*4;debug_aux+=1
        symbol+=1+n
    assert debug_aux==1 and sa==sb and a[ah[3]+18*ah[4]:]==b[bh[3]+18*bh[4]:]
    return dict(Sections=len(aa),Symbols=ah[4],RuntimeSectionsAndRelocationsExact=True,
        AllowedNonruntimeDifferences=['COFF timestamp/layout offsets','discardable CodeView S_OBJNAME output path and exact length/padding',
            'debug-section auxiliary length and its sole removed .chks64 entry'])

def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    parent=wb.HERE/'runs/reputation-refusals-native-20261202-a';record=load(parent/'BUILD.json')
    assert wb.digest(parent/'Fm08UefaDraw.dll')==record['CandidateNativeSha256']=='1acaae278230df18d4d50f7cad4323ad1dc1fa172f749f708b0dd3f84569df8d'
    assert all(wb.digest(Path(p))==h for p,h in record['Inputs'].items())
    ancestry=wb.HERE/'runs/ucl-awards-deferral-20261201-a/native-period-candidate-a/BUILD.json'
    baseline=load(ancestry)['Inputs'];before=wb.HERE/'runs/reputation-rankinfo-hookup-before-20261203-a'
    load_before=wb.HERE/'runs/reputation-rankinfo-load-before-20261203-a'
    old_sources={}
    for name,preserved in [('Fm08UefaPrivateInstall.c',before),('Fm08UefaPrivateLoad4.c',load_before)]:
        path=build.NATIVE/name
        pin=baseline[str(path)] if name=='Fm08UefaPrivateInstall.c' else '09654972c67ffa272428d083c8a788ea8730d1ce76b8c3f4b846cb756c294295'
        assert wb.digest(preserved/name)==pin
        old_sources[str(path)]=dict(Preserved=str(preserved/name),Sha256=pin)
    evidence=wb.HERE/'runs/reputation-rankinfo-native-adapter-20261203-d/RESULT.json';checked=load(evidence)
    assert all(wb.digest(Path(p))==h for p,h in checked['InputPins'].items())
    constructor=wb.HERE/'runs/reputation-rankinfo-constructor-20261203-d/RESULT.json';ctor=load(constructor)
    assert all(wb.digest(Path(p))==h for p,h in ctor['InputPins'].items())
    plan=wb.HERE/'runs/reputation-rankinfo-plan-20261203-b/RESULT.json';plan_checks=load(plan)
    assert all(wb.digest(Path(p))==h for p,h in plan_checks['InputPins'].items())
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    names=('ReputationRankInfoQuery','ReputationRankInfoOwner','ReputationRankInfoCounts','ReputationRankInfoBinding',
        'ReputationRankInfoBook','ReputationRankInfoGate','ReputationRankInfoCalls','ReputationRankInfoDispatch',
        'ReputationRankInfoRuntime','ReputationRankInfoInstall','ReputationRankInfoNative','ReputationRankInfoConstructor')
    original_wrapper=wb.HERE/'runs/reputation-observer-native-20261202-a/PrivateInstallReputation.c'
    awards=wb.HERE/'runs/ucl-awards-deferral-20261201-a'
    objects={p.name:wb.digest(p) for p in parent.glob('*.obj')}
    changed={'Fm08UefaPrivateInstall.obj','Fm08UefaPrivateLoad4.obj'};assert changed<=objects.keys()
    paths=[Path(__file__),parent/'BUILD.json',parent/'Fm08UefaDraw.dll',parent/'Reputation.def',ancestry,evidence,constructor,plan,
        original_wrapper,awards/'PlayerAwardInstall.inc',awards/'PlayerAwardPeriod.h',
        *[Path(v['Preserved']) for v in old_sources.values()],build.NATIVE/'Fm08UefaPrivateInstall.c',build.NATIVE/'Fm08UefaPrivateLoad4.c',
        *[src/(n+'.c') for n in names],*[src/(n+'.h') for n in names],src/'RankInfoSites.h',
        wb.ROOT/'FmLauncher/native/ClubReputationObserver/ReputationInstall.h',
        build.MSVC/'bin/Hostx64/x86/cl.exe',build.MSVC/'bin/Hostx64/x86/link.exe']
    pins={str(p):wb.digest(p) for p in paths};pins.update({str(parent/n):h for n,h in objects.items()})
    out.mkdir(exist_ok=False);wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,OriginalSourceAncestry=old_sources,ParentSha256=wb.digest(parent/'Fm08UefaDraw.dll')))
    # This retained wrapper includes the actual changed PrivateInstall, then
    # the existing award and reputation-observer startup installers unchanged.
    generated=out/'PrivateInstallRankInfo.c';generated.write_bytes(original_wrapper.read_bytes())
    definition=out/'RankInfo.def';definition.write_bytes((parent/'Reputation.def').read_bytes()+
        b'\n    fm08_reputation_rankinfo_control DATA\n    fm08_reputation_rankinfo_install_result DATA\n')
    for n in objects:
        if n not in changed:shutil.copyfile(parent/n,out/n)
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    # The award delta receipt did not pin the unchanged Load4 source. Prove its
    # retained before-image by reproducing the actual parent object instead.
    old_load=out/'BaselineLoad4.obj'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        *['/I'+str(p) for p in (src,build.NATIVE,build.REF)],'/Fo'+str(old_load),load_before/'Fm08UefaPrivateLoad4.c'],out/'baseline-load.build.log',env)
    old_object=old_load.read_bytes();actual_object=(parent/'Fm08UefaPrivateLoad4.obj').read_bytes()
    agreement=load4_coff_agreement(old_object,actual_object)
    sections=[struct.unpack_from('<8sIIIIIIHHI',old_object,20+40*i) for i in range(struct.unpack_from('<H',old_object,2)[0])]
    mutations=[next(s[4] for s in sections if s[-1]&0x20 and s[3]),next(s[4] for s in sections if s[0].rstrip(b'\0')==b'.data'),
        next(s[5] for s in sections if s[7]),struct.unpack_from('<I',old_object,8)[0]+8]
    for at in mutations:
        mutated=bytearray(old_object);mutated[at]^=1
        try:load4_coff_agreement(mutated,actual_object)
        except AssertionError:pass
        else:raise ValueError('COFF agreement accepted a runtime/relocation/symbol mutation')
    wb.dump_new(out/'BASELINE_COFF.json',dict(**agreement,NegativeMutationsRefused=len(mutations),
        PreservedSourceSha256=wb.digest(load_before/'Fm08UefaPrivateLoad4.c'),ParentObjectSha256=wb.digest(parent/'Fm08UefaPrivateLoad4.obj')))
    sources=[(generated,'Fm08UefaPrivateInstall'),(build.NATIVE/'Fm08UefaPrivateLoad4.c','Fm08UefaPrivateLoad4')]+[(src/(n+'.c'),n) for n in names]
    for source,name in sources:
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/DFM08_PRIVATE_RANKINFO',
            *['/I'+str(p) for p in (src,wb.ROOT/'FmLauncher/native/ClubReputationObserver',awards,build.NATIVE,build.REF)],
            '/Fo'+str(out/(name+'.obj')),source],out/(name+'.build.log'),env)
    target=out/'Fm08UefaDraw.dll'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/DLL','/MACHINE:X86','/INCREMENTAL:NO','/DEF:'+str(definition),
        '/OUT:'+str(target),'/IMPLIB:'+str(out/'Fm08UefaDraw.lib'),'/MAP:'+str(out/'Fm08UefaDraw.map'),
        *[out/n for n in objects],*[out/(n+'.obj') for n in names],'kernel32.lib'],out/'link.log',env)
    pe=pefile.PE(str(target));exports={s.name.decode():s.address for s in pe.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
    assert {'fm08_reputation_rankinfo_control','fm08_reputation_rankinfo_install_result','fm08_reputation_events','fm08_reputation_refusals'}<=exports.keys()
    assert 'fm08_rankinfo_query_trace' not in exports
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    assert all(wb.digest(out/n)==h for n,h in objects.items() if n not in changed)
    wb.dump_new(out/'BUILD.json',dict(Status='COMPILED_REAL_PRIVATEINSTALL_LOAD4_COUNT_NATIVE_NOT_PACKAGED_OR_FM_PROVEN',InputPins=pins,
        ParentSha256=wb.digest(parent/'Fm08UefaDraw.dll'),CandidateNativeSha256=wb.digest(target),ChangedParentObjects=sorted(changed),
        UnchangedParentObjects=len(objects)-len(changed),AddedObjects=[n+'.obj' for n in names],OriginalSourceAncestry=old_sources,
        Exports={k:v for k,v in exports.items() if k.startswith('fm08_reputation_rankinfo_')},
        GameStarted=False,HooksInstalled=False,PackageChanges=0,
        Limits=['Fresh-start actual installer compiled,not executed in FM','Initial/annual book and constructor bridges compiled and owned-tested,not full native sporting executions',
            'Controller/GUI manifests/pair checks must be rebuilt together before user trials']))
    print(json.dumps(dict(Status='COMPILED_NATIVE_NOT_PACKAGED',Sha256=wb.digest(target),UnchangedObjects=len(objects)-len(changed),AddedObjects=len(names))))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
