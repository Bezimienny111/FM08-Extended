"""Pin original reset/seeding ABI and execute only owned relocated copies, never FM."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import pefile
import runtime_pair_checks as build
import superleague_registration as registration
import workbench as wb

PARTS=((0xe47d20,157),(0xd63370,12),(0xdaeb50,7),(0xd69d74,19))
RAW_SHA='d5f0a45b7de32dc202ed925e5f40d7ae4365ccf22b568fb73ea473e7023cdb5c'


def native_edges(raw):
    if hashlib.sha256(raw).hexdigest()!=registration.GAME:
        raise ValueError('Exact original FM08 executable required')
    pe=pefile.PE(data=raw,fast_load=True)
    bodies=[pe.get_data(address-0x400000,size) for address,size in PARTS]
    result=b''.join(bodies)
    if hashlib.sha256(result).hexdigest()!=RAW_SHA:
        raise ValueError('Original reset/seeding bodies differ')
    body=bodies[0]
    for offset,target in [(0x10,0xd63370),(0x31,0xe47390),(0x43,0xe47390),(0x5d,0xe47390),(0x77,0xe47390),(0x91,0xe47390)]:
        if body[offset]!=0xe8 or 0xe47d20+offset+5+struct.unpack_from('<i',body,offset+1)[0]!=target:
            raise ValueError('Original seeding call target differs')
    if body[-3:]!=bytes.fromhex('c20400') or pe.get_data(0xe47d07-0x400000,3)!=bytes.fromhex('c20c00'):
        raise ValueError('Original seeding cleanup differs')
    return result


def prepare(game,output):
    game,output=Path(game).resolve(),Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:
        raise ValueError('New owned seeding output under Workbench/runs required')
    raw=native_edges(game.read_bytes());source=wb.HERE/'native/SuperleagueSeedingChecks.c'
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    frozen=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    paths=[game,source,Path(__file__),compiler,linker]
    paths.extend(frozen/('ram_'+name+'.c') for name in ('d69a90','e47d20','e47390','d63370','daeb50'))
    pins={str(p):wb.digest(p) for p in paths}
    output.mkdir(parents=True,exist_ok=False);payload=output/'original-seeding.bin';payload.write_bytes(raw)
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    obj=output/'SuperleagueSeedingChecks.obj';exe=output/'SuperleagueSeedingChecks.exe'
    build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/Fo'+str(obj),source],output/'compile.log',env)
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE','/OUT:'+str(exe),obj,'kernel32.lib','advapi32.lib'],output/'link.log',env)
    checks=json.loads(build.run([exe,payload],output/'checks.log'))
    if checks.get('Status')!='PASS_RAW_SEEDING_DISPATCH_AND_RESET_CALLER_OWNED_X86_NOT_FM' or checks.get('Cases')!=4096:
        raise ValueError('Owned original seeding checks differ')
    if not all(wb.digest(Path(p))==h for p,h in pins.items()):raise ValueError('Seeding source or original input changed')
    report=dict(schema=1,status='PASS_ORIGINAL_SEEDING_DISPATCH_AND_RESET_CALLER_ABI_NOT_GLOBAL_SUPPRESSION',input_pins=pins,checks=checks,raw_sha256=RAW_SHA,executable_sha256=wb.digest(exe),
                original_parts=[dict(address=hex(address),bytes=size) for address,size in PARTS],
                game_memory_access=False,game_started=False,hooks_installed=False,global_suppression_ready=False,
                limits=['E47390 callback is an owned recorder;actual seeding lists not executed',
                        'Reset caller slice only;D69A90 body is not executed',
                        'Mode2 check skips dispatch;this does not authorize changing native mode fields',
                        'No FM lifecycle adapter,host selection,transfer/discipline removal or national callup suppression'])
    wb.dump_new(output/'RESULT.json',report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game',required=True);p.add_argument('--output',required=True);args=p.parse_args()
    result=prepare(args.game,args.output);print(json.dumps(dict(status=result['status'],checks=result['checks']['Checks'],cases=result['checks']['Cases'])))
