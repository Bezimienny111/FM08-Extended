"""Relink exact observer parent with refusal receipts;no FM/GUI operations."""
import argparse,json,os,shutil
from pathlib import Path
import pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    parent=wb.HERE/'runs/reputation-observer-native-20261202-a';record=json.loads((parent/'BUILD.json').read_text())
    if wb.digest(parent/'Fm08UefaDraw.dll')!=record['CandidateNativeSha256'] or record['CandidateNativeSha256']!='51e20c2374a61bc0881245eab59426641839ca1084938e07ad2b026a6fed16e6':raise ValueError('Exact observed parent required')
    if any(wb.digest(Path(p))!=h for p,h in record['Inputs'].items()):raise ValueError('Parent build inputs changed')
    checks=wb.HERE/'runs/reputation-refusals-owned-20261202-a/RESULT.json';checked=json.loads(checks.read_text())
    if checked['Status']!='PASS_OWNED_REFUSAL_REASON_EXTENSION_ORIGINAL_GUARDS_AND_ENTRY_RETAINED' or any(wb.digest(Path(p))!=h for p,h in checked['InputPins'].items()):raise ValueError('Current refusal/original-entry checks required')
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/RefusalReasons/ReputationObserverReasons.c'
    header=checks.parent/'RefusalReasonSites.h';objects={p.name:wb.digest(p) for p in parent.glob('*.obj')}
    if 'ReputationObserver.obj' not in objects or 'ReputationInstall.obj' not in objects:raise ValueError('Parent objects incomplete')
    pins={str(p):wb.digest(p) for p in (parent/'BUILD.json',parent/'Fm08UefaDraw.dll',parent/'Reputation.def',source,source.parent/'RefusalReasons.h',header,checks,Path(__file__))}
    pins.update({str(parent/name):h for name,h in objects.items()})
    output.mkdir(parents=True,exist_ok=False)
    for name in objects:
        if name!='ReputationObserver.obj':shutil.copyfile(parent/name,output/name)
    shutil.copyfile(header,output/header.name)
    definition=output/'Reputation.def';definition.write_bytes((parent/'Reputation.def').read_bytes()+b'\n    fm08_reputation_refusals DATA\n')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(output),'/Fo'+str(output/'ReputationObserver.obj'),source],output/'observer.build.log',env)
    target=output/'Fm08UefaDraw.dll'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/DLL','/MACHINE:X86','/INCREMENTAL:NO','/DEF:'+str(definition),
        '/OUT:'+str(target),'/IMPLIB:'+str(output/'Fm08UefaDraw.lib'),'/MAP:'+str(output/'Fm08UefaDraw.map'),
        *(output/name for name in objects),'kernel32.lib'],output/'link.log',env)
    exports={x.name.decode():x.address for x in pefile.PE(str(target)).DIRECTORY_ENTRY_EXPORT.symbols if x.name}
    if not {'fm08_reputation_events','fm08_reputation_install_result','fm08_reputation_refusals'}<=exports.keys():raise ValueError('Diagnostic exports missing')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    if any(wb.digest(output/name)!=h for name,h in objects.items() if name!='ReputationObserver.obj'):raise ValueError('Unchanged parent object changed')
    result=dict(Status='PRIVATE_REPUTATION_OBSERVER_COMPILED_NOT_DEPLOYED_NOT_FM_PROVEN',Inputs=pins,
        BaselineNativeSha256=record['CandidateNativeSha256'],CandidateNativeSha256=wb.digest(target),
        ChangedObjects=['ReputationObserver.obj'],UnchangedParentObjects=len(objects)-1,
        RefusalExtension=dict(ABI=1,Bytes=10288,SampleBytes=80,Capacity=128,Evidence=str(checks)),
        Exports={k:v for k,v in exports.items() if k.startswith('fm08_reputation_')},
        AcceptedRingABIUnchanged=True,GuardsUnchanged=True,ReputationPolicyChanged=False,GameStarted=False,HooksInstalled=False)
    wb.dump_new(output/'BUILD.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();r=prepare(a.output)
    print(json.dumps({k:v for k,v in r.items() if k not in ('Inputs','Exports')}))
