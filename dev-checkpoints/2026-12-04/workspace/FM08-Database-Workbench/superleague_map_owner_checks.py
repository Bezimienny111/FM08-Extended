"""Captured group values -> owned x86 owner checks. Output is never a runtime payload."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import runtime_pair_checks as build
import workbench as wb

SNAPSHOT_STATUS='PASS_STABLE_BOUNDED_MASTER_GROUP_SNAPSHOT_NOT_RUNTIME_ADMISSION'
LIVE_STATUS='PASS_PASSIVE_MASTER_GROUP_DECODER_IN_EXISTING_UEFA_WORLD_NOT_SUPERLEAGUE_ACCEPTANCE'


def need(condition,message):
    if not condition:raise ValueError(message)


def encode_test_values(snapshot):
    need(isinstance(snapshot,dict) and type(snapshot.get('schema')) is int and snapshot.get('schema')==1 and snapshot.get('status')==SNAPSHOT_STATUS and
         snapshot.get('policy_installed') is False and snapshot.get('global_suppression_ready') is False,
         'Diagnostic snapshot schema/status required')
    world=snapshot.get('world_identity');epoch=snapshot.get('generation');rows=snapshot.get('groups')
    need(isinstance(world,str) and len(world)==64 and all(c in '0123456789abcdef' for c in world) and int(world,16)>0,
         'Nonzero diagnostic world tag required')
    need(type(epoch) is int and 0<epoch<=0xffffffff and isinstance(rows,list) and 0<len(rows)<=127,
         'Bounded snapshot epoch/group count required')
    pointers=set();nations=set();shared=set();packed=[]
    for i,row in enumerate(rows):
        need(isinstance(row,dict),'Typed snapshot row required')
        pointer,kind=row.get('pointer'),row.get('kind')
        need(type(row.get('ordinal')) is int and row.get('ordinal')==i and type(pointer) is int and 0x10000<=pointer<=0xffffffff and
             type(kind) is int and 0<=kind<=10 and pointer not in pointers,'Unique ordered native group values required')
        pointers.add(pointer);nation=0
        if kind==9:
            nation=row.get('nation',{}).get('uid') if isinstance(row.get('nation'),dict) else None
            need(type(nation) is int and 0<nation<=0x7fffffff and nation not in nations,'Unique positive country UID required')
            nations.add(nation)
        else:
            need(row.get('nation') is None and kind not in shared,'Unique shared group kind required');shared.add(kind)
        packed.append(struct.pack('<III',pointer,kind,nation))
    need(set(range(9)).issubset(shared) and nations,'Complete shared groups and at least one country required')
    return b'SGMTEST1'+struct.pack('<II',len(rows),epoch)+bytes.fromhex(world)+b''.join(packed)


def checked_input(delivery_path):
    delivery_path=Path(delivery_path).resolve();delivery=json.loads(delivery_path.read_text(encoding='utf-8-sig'))
    need(delivery.get('status')=='PASS_PASSIVE61_GROUPS_IN_CURRENT_UEFA_WORLD_LOGICAL_RTTI_GUARD_NOT_SUPERLEAGUE_ADMISSION',
         'Reviewed passive group-map delivery required')
    pins=delivery.get('input_pins')
    need(isinstance(pins,dict) and pins and all(wb.digest(Path(p))==h for p,h in pins.items()),'Group-map producer pins differ')
    live_path=Path(delivery['live_report']).resolve()
    need(wb.digest(live_path)==delivery['live_report_sha256'],'Passive snapshot file differs')
    live=json.loads(live_path.read_text(encoding='utf-8-sig'))
    need(live.get('Status')==LIVE_STATUS and live.get('RemoteCalls')==0 and live.get('RemoteWrites')==0 and
         live.get('SuperleagueRuntimeAdmitted') is False,'Passive diagnostic scope differs')
    need(all(wb.digest(Path(p))==h for p,h in live['InputPins'].items()),'Passive capture input pins differ')
    tag=hashlib.sha256(json.dumps(live['WorldIdentityInputs'],sort_keys=True,separators=(',',':')).encode()).hexdigest()
    need(tag==live['Snapshot']['world_identity'],'Passive world tag differs from declared inputs')
    raw=encode_test_values(live['Snapshot'])
    need(len(live['Snapshot']['groups'])==delivery['live_groups'] and
         live['Snapshot']['generation']==delivery['live_generation'],'Passive delivery count/epoch differs')
    return raw,dict(delivery=str(delivery_path),delivery_sha256=wb.digest(delivery_path),live_report=str(live_path),
                   live_report_sha256=wb.digest(live_path),snapshot=live['Snapshot'])


def prepare(delivery_path,output):
    output=Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,
         'New owned map-owner output under Workbench/runs required')
    raw,inputs=checked_input(delivery_path);output.mkdir(parents=True,exist_ok=False)
    fixture=output/'captured-values.TESTONLY.bin';fixture.write_bytes(raw)
    names=('SuperleagueRegistration.h','SuperleagueRegistration.c','SuperleagueRegistrationOwner.h',
           'SuperleagueRegistrationOwner.c','SuperleagueMapOwnerChecks.c')
    sources=[wb.HERE/'native'/name for name in names]
    compiler=build.MSVC/'bin/Hostx64/x86/cl.exe';linker=build.MSVC/'bin/Hostx64/x86/link.exe'
    pins={str(p):wb.digest(p) for p in [*sources,Path(__file__),compiler,linker,fixture]}
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in sources:
        if source.suffix!='.c':continue
        obj=output/(source.stem+'.obj')
        build.run([compiler,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
                   '/I'+str(wb.HERE/'native'),'/Fo'+str(obj),source],output/(source.stem+'.build.log'),env);objects.append(obj)
    exe=output/'SuperleagueMapOwnerChecks.exe'
    build.run([linker,'/NOLOGO','/MACHINE:X86','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE',
               '/OUT:'+str(exe),*objects,'kernel32.lib'],output/'link.log',env)
    result=json.loads(build.run([exe,fixture],output/'checks.log'))
    countries=sum(x['kind']==9 for x in inputs['snapshot']['groups'])
    need(result.get('Status')=='PASS_CAPTURED_GROUP_VALUES_TO_OWNED_REGISTRATION_OWNER_NOT_FM' and
         result.get('Groups')==len(inputs['snapshot']['groups']) and result.get('CandidateHostCountries')==countries and
         result.get('Callbacks')==countries*3 and result.get('ObservedNativeEpoch')==inputs['snapshot']['generation'] and
         result.get('ScopedGroupLeases')==countries*len(inputs['snapshot']['groups']) and
         result.get('InitialOwnedGeneration')==1 and result.get('CapturedPointersDereferenced') is False,
         'Native captured-map owner checks differ')
    need(all(wb.digest(Path(p))==h for p,h in pins.items()),'Map-owner input/source changed during checks')
    need(checked_input(delivery_path)[0]==raw,'Passive evidence changed during checks')
    report=dict(schema=1,status='PASS_CAPTURED_MASTER_VALUES_TO_OWNED_REGISTRATION_OWNER_TEST_ONLY_NOT_DEPLOYABLE',
                inputs=inputs,input_pins=pins,checks=result,executable_sha256=wb.digest(exe),
                game_started=False,game_memory_access=False,captured_pointers_dereferenced=False,deployable=False,
                limits=['Captured addresses are numeric data in a separate process,never remote callbacks',
                        'All country host candidates tested;no actual superleague host selected/approved',
                        'Observed FM epoch and owner-generated generation are separate namespaces',
                        'No FM lifecycle hooks,refusal transport or global competition suppression'])
    wb.dump_new(output/'RESULT.json',report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--delivery',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.delivery,a.output);print(json.dumps(dict(status=r['status'],checks=r['checks']['Checks'],groups=r['checks']['Groups'],candidate_hosts=r['checks']['CandidateHostCountries'])))
