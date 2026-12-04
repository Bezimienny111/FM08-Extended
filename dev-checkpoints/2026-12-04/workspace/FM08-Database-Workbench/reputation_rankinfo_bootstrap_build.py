"""Relink three isolated bootstrap objects; authenticate every retained object."""
import argparse,json,os,shutil
from pathlib import Path
import pefile
import workbench as wb
import runtime_pair_checks as build

def load(p):return json.loads(Path(p).read_text(encoding='utf-8-sig'))

def prepare(source,checks,output):
    src,out=Path(source).resolve(),Path(output).resolve();assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    previous=wb.HERE/'runs/reputation-rankinfo-hookup-native-20261203-d';parent=load(previous/'BUILD.json');test=load(Path(checks)/'RESULT.json')
    assert wb.digest(previous/'Fm08UefaDraw.dll')==parent['CandidateNativeSha256']=='a11696743a96a9ecc5cbba55d3dacd3307561e941f40f001e94efbffaf67e4dd'
    assert test['Status']=='PASS_ISOLATED_FOREIGN_STARTUP_AND_RETAINED_REGRESSIONS' and Path(test['Source'])==src
    assert all(wb.digest(Path(p))==h for p,h in {**parent['InputPins'],**test['InputPins']}.items())
    changed={'ReputationRankInfoOwner.obj','ReputationRankInfoNative.obj','ReputationRankInfoDispatch.obj'}
    objects={p.name:wb.digest(p) for p in previous.glob('*.obj') if p.name!='BaselineLoad4.obj'}
    assert changed<=objects.keys()
    pins={**parent['InputPins'],**test['InputPins'],str(Path(checks)/'RESULT.json'):wb.digest(Path(checks)/'RESULT.json'),
          str(Path(__file__)):wb.digest(Path(__file__)),str(previous/'BUILD.json'):wb.digest(previous/'BUILD.json'),
          str(previous/'RankInfo.def'):wb.digest(previous/'RankInfo.def')}
    pins.update({str(previous/n):h for n,h in objects.items()})
    out.mkdir()
    for n in objects:
        if n not in changed:shutil.copyfile(previous/n,out/n)
    shutil.copyfile(previous/'RankInfo.def',out/'RankInfo.def')
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    for name in sorted(changed):
        source=src/(Path(name).stem+'.c')
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/DFM08_PRIVATE_RANKINFO',
                   *['/I'+str(p) for p in (src,build.NATIVE,build.REF)],'/Fo'+str(out/name),source],out/(name+'.build.log'),env)
    target=out/'Fm08UefaDraw.dll'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/DLL','/MACHINE:X86','/INCREMENTAL:NO','/DEF:'+str(out/'RankInfo.def'),
               '/OUT:'+str(target),'/IMPLIB:'+str(out/'Fm08UefaDraw.lib'),'/MAP:'+str(out/'Fm08UefaDraw.map'),*[out/n for n in objects],'kernel32.lib'],out/'link.log',env)
    pe=pefile.PE(str(target));exports={s.name.decode():s.address for s in pe.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
    assert set(parent['Exports'])<=exports.keys()
    assert all(wb.digest(out/n)==h for n,h in objects.items() if n not in changed)
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    result=dict(Status='COMPILED_REAL_PRIVATEINSTALL_LOAD4_COUNT_NATIVE_NOT_PACKAGED_OR_FM_PROVEN',InputPins=pins,
                ParentSha256=parent['CandidateNativeSha256'],CandidateNativeSha256=wb.digest(target),ChangedParentObjects=sorted(changed),
                UnchangedParentObjects=len(objects)-len(changed),AddedObjects=parent['AddedObjects'],
                Exports={k:v for k,v in exports.items() if k.startswith('fm08_reputation_rankinfo_')},
                ProcessAccess=False,HooksInstalled=False,PackageChanges=0,
                Limits=['Observed foreign startup warmer has owned regression coverage; fresh FM trial still required'])
    wb.dump_new(out/'BUILD.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','Exports','AddedObjects')}))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--checks',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();prepare(a.source,a.checks,a.output)
