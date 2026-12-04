"""Original group initialization ABI/path checks in an owned x86 process; no hooks."""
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

RAW_SHA='0bc36cce22c99d218ea9a5dde103332444396ac7c6799c76be6cc45faf8b6078'
CALLS={0x1f:0xf4f380,0x3e:0xca4aa0,0x51:0xd642a0,0x61:0xd63120,0x76:0xf4f520,
       0xa1:0xd68270,0xce:0x4d1410,0xd5:0xda8bb0,0x1e5:0xf4f520}


def need(condition,message):
    if not condition:raise ValueError(message)


def native_path(raw):
    need(hashlib.sha256(raw).hexdigest()==registration.GAME,'Exact original FM08 executable required')
    image=pefile.PE(data=raw,fast_load=True);body=image.get_data(0xd68cb0-0x400000,510)
    need(len(body)==510 and hashlib.sha256(body).hexdigest()==RAW_SHA,'Original D68CB0 body differs')
    need(body[0x8c:0x8f]==body[0x1fb:0x1fe]==bytes.fromhex('c20400'),'D68CB0 one-stack-argument cleanup differs')
    need(body[0x24:0x29]==bytes.fromhex('8a451484c0') and body[0xdd:0xe2]==bytes.fromhex('8a450884c0'),
         'Original active/empty guards differ')
    need(body[0x1ee:0x1f0]==bytes.fromhex('b001'),'Original boolean AL result differs')
    for offset,target in CALLS.items():
        need(body[offset]==0xe8 and 0xd68cb0+offset+5+struct.unpack_from('<i',body,offset+1)[0]==target,
             'Original group direct-call target differs')
    return body


def prepare(game,output):
    game,output=Path(game).resolve(),Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New owned creation-check output under Workbench/runs required')
    body=native_path(game.read_bytes());source=wb.HERE/'native/SuperleagueEmptyGroupChecks.c'
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    frozen=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    pins={str(p):wb.digest(p) for p in (game,source,Path(__file__),compiler,linker,frozen/'ram_d68cb0.c')}
    output.mkdir(parents=True,exist_ok=False);raw_path=output/'original-d68cb0.bin';raw_path.write_bytes(body)
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    obj=output/'SuperleagueEmptyGroupChecks.obj';exe=output/'SuperleagueEmptyGroupChecks.exe'
    build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/Fo'+str(obj),source],output/'compile.log',env)
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE',
               '/OUT:'+str(exe),obj,'kernel32.lib','advapi32.lib'],output/'link.log',env)
    checks=json.loads(build.run([exe,raw_path],output/'checks.log'))
    need(checks.get('Status')=='PASS_RAW510_INACTIVE_EMPTY_GROUP_PATH_OWNED_X86_NOT_FM' and checks.get('Cases')==26 and
         checks.get('ReturnPop')==4 and checks.get('BooleanResultRegister')=='AL','Owned empty-group ABI checks differ')
    need(all(wb.digest(Path(p))==h for p,h in pins.items()),'Creation source/executable/compiler changed')
    report=dict(schema=1,status='PASS_ORIGINAL_INACTIVE_EMPTY_GROUP_INITIALIZATION_PATH_OWNED_X86_NOT_DEACTIVATION',
                input_pins=pins,checks=checks,raw_sha256=RAW_SHA,executable_sha256=wb.digest(exe),
                native_address='0x00D68CB0',native_bytes=510,relocated_direct_calls={hex(k):hex(v) for k,v in CALLS.items()},
                guard='Active flag+14=0 AND signed group count+8=0;not a transformation of a populated group',
                game_memory_access=False,game_started=False,hooks_installed=False,global_suppression_ready=False,
                limits=['Only inactive/empty branch;not populated/active group or native archive load',
                        'String helpers replaced with owned ABI stubs;native helper semantics not executed',
                        'SEH handler replaced in owned copy;no exception induced/native EH ABI proof',
                        'No active-flag write or suppression installed in FM','Host per-COMP XML selection and reset/seeding/callup paths remain separate'])
    wb.dump_new(output/'RESULT.json',report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.game,a.output);print(json.dumps(dict(status=r['status'],checks=r['checks']['Checks'],cases=r['checks']['Cases'])))
