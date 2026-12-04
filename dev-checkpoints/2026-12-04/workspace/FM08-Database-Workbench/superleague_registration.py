"""Verify native registration dispatch ABI in an owned x86 harness; no FM hooks/install."""
import argparse
import json
import os
from pathlib import Path
import struct
import hashlib
import subprocess
import pefile
import runtime_pair_checks as build
import workbench as wb

GAME='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
DISPATCH=bytes.fromhex('68c84b5f01e896eeffff85c07402ffe0c3')
CALLER=bytes.fromhex('8a44243084c075098b4c2410e8922afcff')
FROZEN=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'


def need(ok,why):
    if not ok:raise ValueError(why)


def native_edges(raw):
    need(hashlib.sha256(raw).hexdigest()==GAME,'Exact original FM08 EXE required;no executable rewrite or LAA normalization')
    pe=pefile.PE(data=raw)
    need(pe.FILE_HEADER.Machine==0x14c and pe.OPTIONAL_HEADER.Magic==0x10b and pe.OPTIONAL_HEADER.ImageBase==0x400000,'Original x86 image layout required')
    at=lambda va,n:pe.get_data(va-0x400000,n)
    dispatcher=at(0xd64280,17)
    need(dispatcher==DISPATCH,'Native register dispatcher instructions changed')
    need(at(0x15f4bc8,len(b'_register_teams_for_comps\0'))==b'_register_teams_for_comps\0','Native suffix literal differs')
    need(at(0xd631bd,3)==at(0xd631d1,3)==b'\xc2\x04\x00','Resolver callee cleanup differs')
    need(0xd6428a+struct.unpack_from('<i',dispatcher,6)[0]==0xd63120,'Native resolver relative call differs')
    caller=at(0xda17dd,17)
    need(caller==CALLER and 0xda17ee+struct.unpack_from('<i',caller,13)[0]==0xd64280,'Registration caller gate differs')
    need(at(0xda1837,3)==b'\xc2\x08\x00' and at(0xda1305,6)==bytes.fromhex('83ec10535556'),'Bootstrap frame/cleanup differs')
    return dispatcher,caller


def read_dispatch(path):
    return native_edges(Path(path).resolve().read_bytes())[0]


def prepare(game,output):
    game,output=Path(game).resolve(),Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New owned registration check folder under Workbench/runs required')
    raw,caller=native_edges(game.read_bytes())
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    sources=[wb.HERE/'native'/name for name in ('SuperleagueRegistration.h','SuperleagueRegistration.c','SuperleagueRegistrationChecks.c')]
    evidence=[FROZEN/('ram_'+name+'.c')for name in ('d64280','d63120','da12f0','d642a0','d68cb0','d69a90','d69770')]
    pins={str(p):wb.digest(p)for p in [game,Path(__file__),compiler,linker,*sources,*evidence]}
    output.mkdir(parents=True,exist_ok=False);(output/'register-dispatch.bin').write_bytes(raw)
    (output/'register-caller.bin').write_bytes(caller)
    env=dict(os.environ)
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')));env['VSLANG']='1033'
    objects=[]
    for source in sources[1:]:
        obj=output/(source.stem+'.obj')
        build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/I'+str(wb.HERE/'native'),'/Fo'+str(obj),source],output/(source.stem+'.build.log'),env)
        objects.append(obj)
    exe=output/'SuperleagueRegistrationChecks.exe'
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE','/OUT:'+str(exe),*objects,'kernel32.lib'],output/'link.log',env)
    text=build.run([exe,output/'register-dispatch.bin',output/'register-caller.bin'],output/'checks.log');checks=json.loads(text)
    need(checks['Status']=='PASS_RAW17_X86_REGISTER_DISPATCH_AND_OWNED_POLICY_NOT_FM' and checks['OriginalDispatcherBytes']==17,'Owned native registration check failed')
    need(all(wb.digest(Path(p))==h for p,h in pins.items()),'Source/compiler/executable changed during owned check')
    report=dict(schema=1,status='PASS_ORIGINAL_REGISTER_DISPATCH_X86_AND_OWNED_FILTER_NOT_GLOBAL_SUPPRESSION',input_pins=pins,
        reference_exe=GAME,dispatcher=dict(address='0x00D64280',bytes=raw.hex(),suffix_address='0x015F4BC8',resolver='0x00D63120',resolver_ret_pop=4,
            flow='push literal;call resolver;test EAX;null returns without callback;nonnull tail-jumps callback',owned_relocations=['literal pointer','CALL rel32']),
        checks=checks,source_group_identity='OWNED_POINTER_MAP_ONLY_NO_NATIVE_GROUP_READER',callback_args_tested=[0,1,3],
        caller=dict(address='0x00DA17DD',bytes=caller.hex(),function='0x00DA12F0',native_return_pop=8,
            flow='if first stack argument low byte is zero:load ECX from group local and call D64280;otherwise skip',
            flag_semantics='UNPROVEN_DO_NOT_LABEL_AS_LOAD_OR_NEWCAREER',owned_relocations=['CALL rel32'],owned_append='one RET after raw caller slice'),
        source_unchanged=True,game_started=False,game_memory_accessed=False,installed=False,suppression_ready=False,
        limits=['Registration only;not create/setup/reset/load/callup suppression','Owned fake resolver matches ECX/ret4 ABI;actual D63120 not executed against mock objects',
                'Runtime group identity/map generation and refusal/hold transport not integrated','Unknown group refuses;never silently calls original registrar in active matching scope','No native memory readability or corrupt-this protection established'],
        outputs=wb.inventory(output))
    wb.dump_new(output/'RESULT.json',report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.game,a.output);print(json.dumps(dict(status=r['status'],checks=r['checks']['Checks'],game_started=False,suppression_ready=False)))
