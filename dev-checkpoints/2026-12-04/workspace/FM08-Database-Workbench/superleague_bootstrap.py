"""Pin original new/load bootstrap callers and execute their edges only in an owned x86 harness."""
import argparse
import json
import os
from pathlib import Path
import struct
import capstone
from capstone.x86_const import X86_REG_EDI
import pefile
import runtime_pair_checks as build
import superleague_registration as registration
import workbench as wb

NEW=bytes.fromhex('6a0157b9b0fab101e8f2349300')
LOAD=bytes.fromhex('66833d2c1b8f01648bcf1ac0fec0506a01e826f9ffff')


def need(condition,message):
    if not condition:raise ValueError(message)


def native_edges(raw):
    _,gate=registration.native_edges(raw)
    image=pefile.PE(data=raw);at=lambda address,size:image.get_data(address-0x400000,size)
    need(at(0x46ddf1,13)==NEW,'Original new bootstrap caller differs')
    need(at(0xda19b4,22)==LOAD,'Original archive-load bootstrap caller differs')
    need(0x46ddfe+struct.unpack_from('<i',NEW,9)[0]==0xda12f0,'New bootstrap relative call differs')
    need(0xda19ca+struct.unpack_from('<i',LOAD,18)[0]==0xda12f0,'Load bootstrap relative call differs')
    md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    writes=[]
    for start,end in ((0x46db90,0x46ddf9),(0xda1840,0xda19c5)):
        writes.append([(i.address,i.bytes.hex()) for i in md.disasm(at(start,end-start),start) if X86_REG_EDI in i.regs_access()[1]])
    need(writes[0]==[(0x46dbb1,'33ff')],'New bootstrap EDI zero provenance differs')
    need(writes[1]==[(0xda185f,'8bf9'),(0xda18ce,'5f')],'Load bootstrap this provenance differs')
    need(at(0xda18ce,0x17)==bytes.fromhex('5f5e5d32c05b8b4c241c64890d0000000083c428c20400'),
         'Load early-exit EDI restore does not end before bootstrap call')
    return NEW,LOAD,gate


def prepare(game,output):
    game,output=Path(game).resolve(),Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New owned bootstrap output under Workbench/runs required')
    new,load,gate=native_edges(game.read_bytes())
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    source=wb.HERE/'native/SuperleagueBootstrapChecks.c'
    frozen=wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    selected=[game,source,Path(__file__),Path(registration.__file__),compiler,linker]
    selected.extend(frozen/('ram_'+name+'.c') for name in ('46db90','da1840','da12f0','d68b70','d69200'))
    pins={str(p):wb.digest(p) for p in selected};output.mkdir(parents=True,exist_ok=False)
    for name,raw in (('new-caller.bin',new),('load-caller.bin',load),('registration-caller.bin',gate)):
        (output/name).write_bytes(raw)
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    obj=output/'SuperleagueBootstrapChecks.obj';exe=output/'SuperleagueBootstrapChecks.exe'
    build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/Fo'+str(obj),source],output/'compile.log',env)
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE','/OUT:'+str(exe),obj,'kernel32.lib'],output/'link.log',env)
    log=build.run([exe,output/'new-caller.bin',output/'load-caller.bin',output/'registration-caller.bin'],output/'checks.log')
    checks=json.loads(log)
    need(checks['Status']=='PASS_RAW_BOOTSTRAP_CALLERS_AND_REGISTRATION_GATE_OWNED_X86_NOT_FM' and checks['Checks']==112,'Owned x86 caller checks differ')
    need(checks['NativeManagerLiteral']==0x1b1fab0 and checks['DA12F0Executed'] is False,'Original manager literal or test boundary differs')
    need(all(wb.digest(Path(p))==h for p,h in pins.items()),'Bootstrap source/executable/compiler changed')
    report=dict(schema=1,status='PASS_TWO_ORIGINAL_BOOTSTRAP_CALLERS_AND_GATE_X86_NOT_RUNTIME_GROUP_MAP',input_pins=pins,checks=checks,
                original_new=dict(address='0x0046DDF1',bytes=new.hex(),edi_zero_instruction='0x0046DBB1',manager_literal='0x01B1FAB0',first_stack_argument=0,second=1),
                original_load=dict(address='0x00DA19B4',bytes=load.hex(),entry_this_to_edi='0x00DA185F',first_stack_argument=1,second_low_byte='archive_version>=100',second_high_bytes='EAX upper bytes preserved;do not invent their meaning'),
                registration='Original DA17DD gate executes for first byte0 on new caller,skips first byte1 on rgman archive-load caller',
                scope='Two observed direct caller paths only;original DA12F0 body/resolver/allocators not executed',
                limits=['No live master-group map or generation/lifetime reader','No hook installation/global create-reset-load-seeding-callup suppression','Owned callback records ABI only;not native initialization or archive-consumption proof'],
                installed=False,game_started=False,game_memory_access=False,suppression_ready=False)
    wb.dump_new(output/'RESULT.json',report);return report


def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--game',required=True);parser.add_argument('--output',required=True)
    args=parser.parse_args();result=prepare(args.game,args.output)
    print(json.dumps(dict(status=result['status'],checks=result['checks']['Checks'],suppression_ready=False)))


if __name__=='__main__':main()
