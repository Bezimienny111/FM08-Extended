"""Compile/exercise registration-map lifecycle in an owned x86 process, never FM."""
import argparse
import json
import os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:
        raise ValueError('New owned registration-owner output under Workbench/runs required')
    names=('SuperleagueRegistration.h','SuperleagueRegistration.c','SuperleagueRegistrationOwner.h',
           'SuperleagueRegistrationOwner.c','SuperleagueRegistrationOwnerChecks.c')
    sources=[wb.HERE/'native'/name for name in names]
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    pins={str(p):wb.digest(p) for p in [*sources,Path(__file__),compiler,linker]}
    output.mkdir(parents=True,exist_ok=False)
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in sources:
        if source.suffix!='.c':continue
        obj=output/(source.stem+'.obj')
        build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                   '/I'+str(wb.HERE/'native'),'/Fo'+str(obj),source],output/(source.stem+'.build.log'),env)
        objects.append(obj)
    exe=output/'SuperleagueRegistrationOwnerChecks.exe'
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE',
               '/OUT:'+str(exe),*objects,'kernel32.lib'],output/'link.log',env)
    checks=json.loads(build.run([exe],output/'checks.log'))
    if checks.get('Status')!='PASS_OWNED_REGISTRATION_MAP_OWNER_DRAIN_AND_CONCURRENT_LEASES_NOT_FM' or \
       checks.get('Checks',0)<48000 or checks.get('Callbacks')!=8001 or checks.get('Threads')!=8 or checks.get('HeldWorkers')!=1 or checks.get('ScopedGroupLeasesTested') is not True:
        raise ValueError('Owned registration map lifecycle/concurrency checks differ')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):
        raise ValueError('Owner source/compiler changed during checks')
    result=dict(schema=1,status='PASS_OWNED_REGISTRATION_MAP_GENERATION_DRAIN_AND_LEASES_NOT_NATIVE_LIFECYCLE_HOOKS',
                input_pins=pins,checks=checks,executable_sha256=wb.digest(exe),game_started=False,
                game_memory_access=False,hooks_installed=False,global_suppression_ready=False,
                limits=['Caller must supply an authenticated complete map and world binding',
                        'DRAINING must block actual native world destruction outside this core',
                        'Lease must be held through host registration callback and released on every exit',
                        'Registration filter plus scoped group identity/lifetime leases;unrelated resolver keys remain native',
                        'No FM lifecycle hookup,archive/reset/seeding/callup coverage or native hold transport'])
    wb.dump_new(output/'RESULT.json',result)
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.output);print(json.dumps(dict(status=r['status'],checks=r['checks']['Checks'],callbacks=r['checks']['Callbacks'])))
