"""Extend exact observer refusals with owned diagnostic receipts;no FM access."""
import argparse,json,os
from pathlib import Path
import pefile
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver';original=source/'ReputationObserver.c'
    if wb.digest(original)!='e3a80059e6eaa3c1f66340387109833bd4c8193e3a288f1ef2fb7f75d91dfffc':raise ValueError('Reviewed original observer changed')
    sites=[i+1 for i,line in enumerate(original.read_text().splitlines()) if 'InterlockedIncrement(&s->refused)' in line]
    if len(sites)!=5:raise ValueError('Exact five reviewed refusal sites required')
    files=[original,source/'ReputationObserver.h',source/'ReputationObserverChecks.c',source/'ReputationInstall.c',source/'ReputationInstall.h',
        *(source/'RefusalReasons'/n for n in ('ReputationObserverReasons.c','RefusalReasons.h','RefusalChecks.c')),Path(__file__),wb.ROOT/'fm.exe']
    pins={str(p):wb.digest(p) for p in files};output.mkdir(parents=True,exist_ok=False)
    header=output/'RefusalReasonSites.h';header.write_text('static const unsigned refusal_lines[5]={'+','.join(map(str,sites))+'};\n',encoding='ascii')
    pe=pefile.PE(str(wb.ROOT/'fm.exe'));image=pe.get_memory_mapped_image();fixture=output/'original-image.bin'
    if pe.OPTIONAL_HEADER.SizeOfImage!=0x1804000 or len(image)>0x1804000:raise ValueError('Pinned original PE layout required')
    fixture.write_bytes(image.ljust(0x1804000,b'\0'))
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    exe=output/'RefusalChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(output),'/I'+str(build.REF),'/Fe'+str(exe),'/Fo'+str(output)+'/',source/'RefusalReasons/RefusalChecks.c',source/'ReputationInstall.c',
        '/link','kernel32.lib'],output/'build.log',env)
    log=build.run([exe,fixture],output/'checks.log');values=[json.loads(line) for line in log.splitlines() if line.startswith('{')]
    if len(values)!=2 or values[0]['status']!='PASS_OWNED_X86_REPUTATION_OBSERVER_NOT_INSTALLED' or values[1]['status']!='PASS_OWNED_REFUSAL_REASON_EXTENSION_ORIGINAL_GUARDS_AND_ENTRY_RETAINED':raise ValueError('Both original and additional checks required')
    if values[1]['sample_bytes']!=80 or values[1]['refusal_bytes']!=10288:raise ValueError('Actual refusal ABI differs')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status=values[1]['status'],InputPins=pins,OriginalChecks=values[0],AdditionalChecks=values[1],
        RefusalSites=dict(zip(map(str,sites),('generation','wrong-or-null-vtable','invalid-uid','changed-context','guarded-read-exception'))),
        ExeSha256=wb.digest(exe),HeaderSha256=wb.digest(header),GameWrites=0,GameAccess=False,HooksInstalled=False,
        Limits=['Owned buffers only;does not recover20 already-refused live events','Context-change site classification tested directly,not forced actual race',
            'No production DLL or GUI package delivered by this check'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args();r=prepare(a.output)
    print(json.dumps(dict(Status=r['Status'],Original=r['OriginalChecks'],Additional=r['AdditionalChecks'])))
