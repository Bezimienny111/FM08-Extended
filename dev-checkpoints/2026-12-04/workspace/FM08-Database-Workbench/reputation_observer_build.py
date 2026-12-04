"""Derive a PRIVATE observer from exact retained award-fix objects; never runs FM."""
import argparse
import json
import os
from pathlib import Path
import shutil
import pefile
import runtime_pair_checks as build
import workbench as wb

PARENT=wb.HERE/'runs/ucl-awards-deferral-20261201-a'
NATIVE_SHA='f797bd1b94937973c746aead2025a0d34e9867ef7a57cced6dd7f99aaba9cdb2'

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    parent=PARENT/'native-period-candidate-a';record=json.loads((parent/'BUILD.json').read_text(encoding='utf-8-sig'))
    if wb.digest(parent/'Fm08UefaDraw.dll')!=NATIVE_SHA:raise ValueError('Award-fix parent differs')
    for path,sha in record['Inputs'].items():
        if wb.digest(Path(path))!=sha:raise ValueError('Parent build input changed: '+path)
    prior=json.loads((build.BASE_PACKAGE/'runtime-binding-proof.json').read_text(encoding='utf-8-sig'))
    objects=prior['FinancialMemoryCorrection']['ChangedNativeObjects']|prior['FinancialMemoryCorrection']['UnchangedNativeObjects']
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver'
    selected=[source/n for n in ('ReputationObserver.c','ReputationObserver.h','ReputationInstall.c','ReputationInstall.h')]
    checks=wb.HERE/'runs/reputation-observer-owned-x86-20261202-f/RESULT.json'
    checked=json.loads(checks.read_text(encoding='utf-8-sig'))
    for p,h in checked['input_pins'].items():
        if wb.digest(Path(p))!=h:raise ValueError('Owned observer checks stale')
    paths=[*selected,checks,parent/'BUILD.json',parent/'Fm08UefaDraw.dll',parent/'PlayerAwardPeriod.obj',
           PARENT/'PrivateInstallPlayerAwards.c',PARENT/'PlayerAwardInstall.inc',PARENT/'PlayerAwardPeriod.h',
           build.NATIVE/'Fm08UefaDraw.def',Path(__file__),build.MSVC/'bin/Hostx64/x86/cl.exe',build.MSVC/'bin/Hostx64/x86/link.exe']
    for n,h in objects.items():
        obj=parent/n
        # The parent pair check retained all unchanged COFF objects here.
        if n!='Fm08UefaPrivateInstall.obj' and wb.digest(obj)!=h:raise ValueError('Reused object differs: '+n)
        paths.append(obj)
    pins={str(p):wb.digest(p) for p in paths}
    output.mkdir(parents=True,exist_ok=False)
    installer=(PARENT/'PrivateInstallPlayerAwards.c').read_text(encoding='utf-8-sig')
    needle='int __cdecl fm08_uefa_private_install('
    if installer.count(needle)!=1:raise ValueError('Award installer boundary changed')
    installer=installer.replace(needle,'int __cdecl fm08_uefa_private_install_before_reputation(',1)
    installer+='''
#include "ReputationInstall.h"
int __cdecl fm08_uefa_private_install(const byte *seed,unsigned int bytes)
{
 int result;
 if(fm08_reputation_install_result==1)return installed;
 if(!fm08_rep_preflight((const unsigned char *)0x400000,0x1804000u))return -31;
 result=fm08_uefa_private_install_before_reputation(seed,bytes);
 if(result!=1)return result;
 fm08_reputation_install_result=fm08_rep_install_at_startup();
 if(fm08_reputation_install_result!=1)return installed=-32;
 fm08_uefa_private_log("PRIVATE reputation entry observer installed;first enhanced load only;no reputation policy change\\n");
 return 1;
}
'''
    generated=output/'PrivateInstallReputation.c';generated.write_text(installer,encoding='utf-8')
    definition=output/'Reputation.def'
    definition.write_bytes((build.NATIVE/'Fm08UefaDraw.def').read_bytes()+b'\n    fm08_reputation_events DATA\n    fm08_reputation_install_result DATA\n')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    for src,name in [(generated,'Fm08UefaPrivateInstall'),(source/'ReputationObserver.c','ReputationObserver'),(source/'ReputationInstall.c','ReputationInstall')]:
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                   *('/I'+str(p) for p in (PARENT,build.NATIVE,build.REF,source)),'/Fo'+str(output/(name+'.obj')),src],output/(name+'.build.log'),env)
    for n in objects:
        if n!='Fm08UefaPrivateInstall.obj':shutil.copyfile(parent/n,output/n)
    shutil.copyfile(parent/'PlayerAwardPeriod.obj',output/'PlayerAwardPeriod.obj')
    dll=output/'Fm08UefaDraw.dll'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/DLL','/MACHINE:X86','/INCREMENTAL:NO',
               '/DEF:'+str(definition),'/OUT:'+str(dll),'/IMPLIB:'+str(output/'Fm08UefaDraw.lib'),'/MAP:'+str(output/'Fm08UefaDraw.map'),
               *(output/n for n in objects),*(output/(n+'.obj') for n in ('PlayerAwardPeriod','ReputationObserver','ReputationInstall')),'kernel32.lib'],output/'link.log',env)
    exports={x.name.decode():x.address for x in pefile.PE(str(dll)).DIRECTORY_ENTRY_EXPORT.symbols if x.name}
    if not {'fm08_reputation_events','fm08_reputation_install_result'}<=exports.keys():raise ValueError('Missing diagnostic exports')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed during build')
    report=dict(Status='PRIVATE_REPUTATION_OBSERVER_COMPILED_NOT_DEPLOYED_NOT_FM_PROVEN',Inputs=pins,
                BaselineNativeSha256=NATIVE_SHA,CandidateNativeSha256=wb.digest(dll),
                UnchangedParentObjects=57,OverriddenObjects=['Fm08UefaPrivateInstall.obj'],
                AddedObjects=['ReputationObserver.obj','ReputationInstall.obj'],Exports={k:v for k,v in exports.items() if k.startswith('fm08_reputation_')},
                GameStarted=False,HooksInstalled=False,ReputationPolicyChanged=False,
                GenerationScope='First successful enhanced load only;later generation refused')
    wb.dump_new(output/'BUILD.json',report)
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.output);print(json.dumps({k:v for k,v in r.items() if k!='Inputs'}))
