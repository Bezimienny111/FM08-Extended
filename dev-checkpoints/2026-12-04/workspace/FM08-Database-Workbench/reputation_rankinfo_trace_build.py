"""Derive a startup-only passive getter trace from the exact active native parent."""
import ast,json,os,shutil
from pathlib import Path
import pefile
import runtime_pair_checks as build
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-trace-native-20261202-a';out.mkdir(exist_ok=False)
    parent=wb.HERE/'runs/reputation-refusals-native-20261202-a'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    report=load(parent/'BUILD.json')
    assert wb.digest(parent/'Fm08UefaDraw.dll')==report['CandidateNativeSha256']=='1acaae278230df18d4d50f7cad4323ad1dc1fa172f749f708b0dd3f84569df8d'
    assert all(wb.digest(Path(p))==h for p,h in report['Inputs'].items())
    checked=wb.HERE/'runs/reputation-rankinfo-trace-owned-20261202-b/RESULT.json'
    guards=wb.HERE/'runs/reputation-rankinfo-trace-install-owned-20261202-a/RESULT.json'
    decoded=wb.HERE/'runs/reputation-rankinfo-trace-decode-20261202-b/RESULT.json'
    for path in (checked,guards,decoded):
        value=load(path);assert all(wb.digest(Path(p))==h for p,h in value['InputPins'].items())
    # Reconstruct the old generated installer from its pinned recipe and parent.
    generator=wb.HERE/'reputation_observer_build.py';module=ast.parse(generator.read_text(encoding='utf-8-sig'))
    append=[n.value.value for n in ast.walk(module) if isinstance(n,ast.AugAssign) and isinstance(n.target,ast.Name)
        and n.target.id=='installer' and isinstance(n.value,ast.Constant) and isinstance(n.value.value,str)]
    assert len(append)==1
    original=wb.HERE/'runs/ucl-awards-deferral-20261201-a/PrivateInstallPlayerAwards.c'
    prior=wb.HERE/'runs/reputation-observer-native-20261202-a'
    baseline=original.read_text(encoding='utf-8-sig');needle='int __cdecl fm08_uefa_private_install('
    assert baseline.count(needle)==1
    reconstructed=baseline.replace(needle,'int __cdecl fm08_uefa_private_install_before_reputation(',1)+append[0]
    assert reconstructed==(prior/'PrivateInstallReputation.c').read_text(encoding='utf-8-sig')
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    objects={p.name:wb.digest(p) for p in parent.glob('*.obj')}
    assert 'Fm08UefaPrivateInstall.obj' in objects and 'ReputationObserver.obj' in objects
    paths=[Path(__file__),parent/'BUILD.json',parent/'Fm08UefaDraw.dll',parent/'Reputation.def',checked,guards,decoded,
        generator,original,prior/'PrivateInstallReputation.c',
        *[src/n for n in ('RankInfoQueryTrace.c','RankInfoQueryTrace.h','RankInfoQueryTraceInstall.c','RankInfoQueryTraceInstall.h')],
        build.NATIVE/'Fm08UefaPrivateLoad.h',build.MSVC/'bin/Hostx64/x86/cl.exe',build.MSVC/'bin/Hostx64/x86/link.exe']
    pins={str(p):wb.digest(p) for p in paths};pins.update({str(parent/n):h for n,h in objects.items()})
    installer=reconstructed.replace(needle,'int __cdecl fm08_uefa_private_install_before_rankinfo_trace(',1)
    assert installer.count(needle)==0
    installer+='''
#include "RankInfoQueryTraceInstall.h"
int __cdecl fm08_uefa_private_install(const byte *seed,unsigned int bytes)
{
 int result;
 if(fm08_rankinfo_query_trace_install_result==1)return installed;
 if(!fm08_rank_query_trace_preflight((const unsigned char *)0x400000,0x1804000u))return -71;
 result=fm08_uefa_private_install_before_rankinfo_trace(seed,bytes);
 if(result!=1)return result;
 fm08_rankinfo_query_trace_install_result=fm08_rank_query_trace_install_at_startup();
 if(fm08_rankinfo_query_trace_install_result!=1)return installed=-72;
 fm08_uefa_private_log("PRIVATE bounded rank-info query observer installed;no count/reputation changes\\n");
 return 1;
}
'''
    generated=out/'PrivateInstallRankInfoTrace.c';generated.write_text(installer,encoding='utf-8')
    definition=out/'Reputation.def'
    definition.write_bytes((parent/'Reputation.def').read_bytes()+b'\n    fm08_rankinfo_query_trace DATA\n    fm08_rankinfo_query_trace_install_result DATA\n')
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    for name in objects:
        if name!='Fm08UefaPrivateInstall.obj':shutil.copyfile(parent/name,out/name)
    sources=[(generated,'Fm08UefaPrivateInstall'),(src/'RankInfoQueryTrace.c','RankInfoQueryTrace'),(src/'RankInfoQueryTraceInstall.c','RankInfoQueryTraceInstall')]
    for source,name in sources:
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            *['/I'+str(p) for p in (src,wb.ROOT/'FmLauncher/native/ClubReputationObserver',wb.HERE/'runs/ucl-awards-deferral-20261201-a',build.NATIVE,build.REF)],
            '/Fo'+str(out/(name+'.obj')),source],out/(name+'.build.log'),env)
    target=out/'Fm08UefaDraw.dll'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/DLL','/MACHINE:X86','/INCREMENTAL:NO','/DEF:'+str(definition),
        '/OUT:'+str(target),'/IMPLIB:'+str(out/'Fm08UefaDraw.lib'),'/MAP:'+str(out/'Fm08UefaDraw.map'),
        *[out/n for n in objects],out/'RankInfoQueryTrace.obj',out/'RankInfoQueryTraceInstall.obj','kernel32.lib'],out/'link.log',env)
    exports={s.name.decode():s.address for s in pefile.PE(str(target)).DIRECTORY_ENTRY_EXPORT.symbols if s.name}
    assert {'fm08_reputation_events','fm08_reputation_refusals','fm08_rankinfo_query_trace','fm08_rankinfo_query_trace_install_result'}<=exports.keys()
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    assert all(wb.digest(out/n)==h for n,h in objects.items() if n!='Fm08UefaPrivateInstall.obj')
    wb.dump_new(out/'BUILD.json',dict(Status='PASSIVE_GETTER_TRACE_PRIVATE_NATIVE_COMPILED_NOT_PACKAGED_OR_FM_PROVEN',Inputs=pins,
        BaselineNativeSha256=report['CandidateNativeSha256'],CandidateNativeSha256=wb.digest(target),
        ChangedObjects=['Fm08UefaPrivateInstall.obj'],AddedObjects=['RankInfoQueryTrace.obj','RankInfoQueryTraceInstall.obj'],
        UnchangedParentObjects=len(objects)-1,GeneratedInstallerSha256=wb.digest(generated),
        Exports={k:v for k,v in exports.items() if k.startswith('fm08_rankinfo_')},
        PolicyChanged=False,AnnualCountProjectionIncluded=False,GameStarted=False,HooksInstalled=False,
        Limits=['Fresh-startup observer candidate only;no GUI package/native-pair acceptance or actual getter-call evidence yet',
            'Existing accepted/refused reputation observers,all Runtime/sporting/money objects are unchanged',
            'Startup refusal must abort the suspended launch,never resume a partially installed process']))
    print(json.dumps(dict(Status='COMPILED_NOT_PACKAGED',NativeSha256=wb.digest(target),UnchangedObjects=len(objects)-1)))

if __name__=='__main__':prepare()
