"""Build and exercise an uninstalled reputation observer in owned x86 memory."""
import argparse
import json
import os
import pefile
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:
        raise ValueError('New run directory under Workbench/runs required')
    source=wb.HERE.parent/'FmLauncher/native/ClubReputationObserver'
    files=[source/n for n in ('ReputationObserver.h','ReputationInstall.h','ReputationObserver.c','ReputationInstall.c','ReputationObserverChecks.c')]
    game=wb.ROOT/'fm.exe'
    if wb.digest(game)!='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d':raise ValueError('Wrong EXE')
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe'
    pins={str(p):wb.digest(p) for p in [*files,Path(__file__),compiler,game,
          source.parent/'UefaModern/Fm08UefaPrivateLoad.h']}
    output.mkdir(parents=True,exist_ok=False)
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    exe=output/'ReputationObserverChecks.exe'
    pe=pefile.PE(str(game));image=pe.get_memory_mapped_image()
    if pe.OPTIONAL_HEADER.SizeOfImage!=0x1804000 or len(image)>0x1804000:raise ValueError('Unexpected original image')
    if image[0x89cfa0:0x89cfac]!=bytes.fromhex('668b44240466894170c20400'):raise ValueError('Original setter differs')
    fixture=output/'original-image.bin';fixture.write_bytes(image.ljust(0x1804000,b'\0'))
    build.run([compiler,'/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
               '/I'+str(build.REF),
               '/Fe'+str(exe),'/Fo'+str(output)+'/',*(p for p in files if p.suffix=='.c'),'/link','kernel32.lib'],output/'build.log',env)
    result=json.loads(build.run([exe,fixture],output/'checks.log'))
    if result['status']!='PASS_OWNED_X86_REPUTATION_OBSERVER_NOT_INSTALLED':
        raise ValueError('Unexpected observer result')
    if any(wb.digest(Path(p))!=sha for p,sha in pins.items()):raise ValueError('Inputs changed')
    report=dict(status=result['status'],input_pins=pins,checks=result,executable_sha256=wb.digest(exe),
                game_memory_access=False,hooks_installed=False,limits=[
                    'Typed TEAM field UID;no canonical world/database lookup in observer',
                    'Generation/date pointers must be authenticated by a future host installer',
                    'Entries are attempts before native write,not committed changes',
                    'Only calls through C9CFA0;other direct writes or block copies are not covered',
                    'Installer preflight/negative guard tested;not installed in FM or positive startup-tested',
                    'Runtime package is not delivered by this check'])
    wb.dump_new(output/'RESULT.json',report)
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);args=p.parse_args()
    print(json.dumps(prepare(args.output)['checks']))
