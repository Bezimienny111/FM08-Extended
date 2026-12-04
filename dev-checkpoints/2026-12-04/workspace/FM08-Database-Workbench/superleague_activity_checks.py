"""Compile scoped creation/seeding adapters with world leases; never installs hooks."""
import argparse
import json
import os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb

PROOFS=('SUPERLEAGUE_EMPTY_GROUP_ABI_DELIVERY_20261201.json',
        'SUPERLEAGUE_SEEDING_ABI_DELIVERY_20261201.json','SUPERLEAGUE_GROUP_SCOPE_DELIVERY_20261201.json')


def checked_dependencies():
    paths=[]
    for name in PROOFS:
        path=wb.HERE/'runs'/name;report=json.loads(path.read_text(encoding='utf-8-sig'));paths.append(path)
        if report.get('hooks_installed') is not False or report.get('global_suppression_ready') is not False:
            raise ValueError('Owned ABI/scope evidence required;not an active runtime package')
        if name.startswith('SUPERLEAGUE_GROUP_SCOPE'):
            for item in report['proofs'].values():
                p=Path(item['path'])
                if wb.digest(p)!=item['sha256']:raise ValueError('Group scope proof changed')
                child=json.loads(p.read_text(encoding='utf-8-sig'));paths.append(p)
                for source,sha in child['input_pins'].items():
                    if wb.digest(Path(source))!=sha:raise ValueError('Group scope input changed')
        else:
            for source,sha in report['input_pins'].items():
                if wb.digest(Path(source))!=sha:raise ValueError('Original ABI input changed')
    return paths


def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:
        raise ValueError('New owned activity output under Workbench/runs required')
    proofs=checked_dependencies()
    names=('SuperleagueRegistration.h','SuperleagueRegistration.c','SuperleagueRegistrationOwner.h',
           'SuperleagueRegistrationOwner.c','SuperleagueActivity.h','SuperleagueActivity.c','SuperleagueActivityChecks.c',
           'SuperleagueActivityRawChecks.c','SuperleagueEmptyGroupChecks.c')
    sources=[wb.HERE/'native'/name for name in names]
    original=wb.HERE/'runs/superleague-empty-group-x86-20261201-a/original-d68cb0.bin'
    if wb.digest(original)!='0bc36cce22c99d218ea9a5dde103332444396ac7c6799c76be6cc45faf8b6078':
        raise ValueError('Original empty-group raw fixture changed')
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    pins={str(p):wb.digest(p) for p in [*sources,Path(__file__),compiler,linker,*proofs,original]}
    output.mkdir(parents=True,exist_ok=False);env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects={}
    for source in sources:
        if source.suffix!='.c' or source.name=='SuperleagueEmptyGroupChecks.c':continue
        obj=output/(source.stem+'.obj')
        build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                   '/I'+str(wb.HERE/'native'),'/Fo'+str(obj),source],output/(source.stem+'.build.log'),env);objects[source.stem]=obj
    exe=output/'SuperleagueActivityChecks.exe'
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE',
               '/OUT:'+str(exe),*[objects[n] for n in ('SuperleagueRegistration','SuperleagueRegistrationOwner','SuperleagueActivity','SuperleagueActivityChecks')],
               'kernel32.lib'],output/'link.log',env)
    result=json.loads(build.run([exe],output/'checks.log'))
    if result.get('Status')!='PASS_OWNED_CREATION_AND_SEEDING_ACTIVITY_ADAPTER_NOT_FM' or \
       result.get('Cases',0)<20 or result.get('SoftwareExceptionPropagated') is not True:
        raise ValueError('Owned activity adapter checks differ')
    raw_exe=output/'SuperleagueActivityRawChecks.exe'
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE',
               '/OUT:'+str(raw_exe),*[objects[n] for n in ('SuperleagueRegistration','SuperleagueRegistrationOwner','SuperleagueActivity','SuperleagueActivityRawChecks')],
               'kernel32.lib','advapi32.lib'],output/'raw-link.log',env)
    raw_result=json.loads(build.run([raw_exe,original],output/'raw-checks.log'))
    if raw_result.get('Status')!='PASS_ACTIVITY_ADAPTER_TO_ORIGINAL_EMPTY_GROUP_RAW_OWNED_X86_NOT_FM' or raw_result.get('Cases')!=52:
        raise ValueError('Owned original/raw activity bridge differs')
    if any(wb.digest(Path(p))!=sha for p,sha in pins.items()):raise ValueError('Activity inputs changed during checks')
    checked_dependencies()
    report=dict(schema=1,status='PASS_SCOPED_ACTIVITY_ADAPTER_OWNED_CALLBACKS_NOT_FM_HOOKS',input_pins=pins,checks=result,raw_checks=raw_result,
                raw_executable_sha256=wb.digest(raw_exe),
                executable_sha256=wb.digest(exe),game_started=False,game_memory_access=False,hooks_installed=False,global_suppression_ready=False,
                limits=['Native accessors/callbacks are owned fixtures;actual FM field adapter and hook transport not installed',
                        'New empty-group creation only;not populated archive restoration or annual reset',
                        'REFUSE requires native hold/abort transport;do not convert it to success or silent NULL',
                        'SEH cleanup propagates original exception;does not claim to recover a corrupt native world',
                        'Host UID must come from reviewed source binding;no actual superleague host admission'])
    wb.dump_new(output/'RESULT.json',report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.output);print(json.dumps(dict(status=r['status'],checks=r['checks']['Checks'],cases=r['checks']['Cases'])))
