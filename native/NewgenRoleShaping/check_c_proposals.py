"""Compare the pure C proposal to Python, then original owned x86 normalizer.

No game access, native installer invocation, file deletion or source overwrite.
Candidate order is explicitly sorted by attribute index (policy experiment V2).
"""
from datetime import datetime,timezone
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
from policy_model import PolicyModel,RandomStream,ROLE_POSITIONS

ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'FmLauncher/data/research/NEWGEN_POSITIONAL_SHAPING_20261125'
OUT=BASE/('c-proposals-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))


def main():
    game_sha=hashlib.sha256((ROOT/'fm.exe').read_bytes()).hexdigest()
    assert game_sha=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    policy=PolicyModel(ROOT)
    for role in policy.roles:policy.roles[role]=dict(sorted(policy.roles[role].items()))
    # Python3.12+ sum(float) uses compensated summation; the C V2 contract is
    # explicit serial binary64 arithmetic. Near-equal donor errors can otherwise
    # select different donors although both satisfy Q bounds. Keep the older
    # model/evidence immutable and make this experiment's operation order clear.
    def ordered(values):
        value=0.0
        for item in values:value=value+item
        return value
    def serial_score(raw,v,ca):
        target=30+ca/4;total=ordered(v);count=sum(x>0 for x in v)
        if total<=0 or count==0:raise ValueError('No positive cost')
        h=3.75*total/count;numerator=ordered(w*x for w,x in zip(v,raw));correction=0.0
        for w,x in zip(v,raw):
            q=.2*w*(x-target)
            correction=correction+(max(q-h,0)+min(q+h,0))
        return (numerator+3.75*correction)/total
    policy.budget.score=serial_score
    cases=json.loads((BASE/'comparison-20261125_085858309810/cases.json').read_text(encoding='utf-8-sig'))
    OUT.mkdir();msvc=Path('V:/SDK/VS/VC/Tools/MSVC/14.41.34120');sdk=Path('C:/Program Files (x86)/Windows Kits/10')
    env=dict(os.environ)
    env['INCLUDE']=';'.join(str(p) for p in [msvc/'include',sdk/'Include/10.0.22621.0/ucrt',sdk/'Include/10.0.22621.0/shared',sdk/'Include/10.0.22621.0/um'])
    env['LIB']=';'.join(str(p) for p in [msvc/'lib/x86',sdk/'Lib/10.0.22621.0/ucrt/x86',sdk/'Lib/10.0.22621.0/um/x86'])
    source=Path(__file__).parent/'PositionalShaping.c';test=ROOT/'FmLauncher/tests/UefaStateEnvelope.Checks/NativeNewgenProposalBatch.c'
    args=[msvc/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/fp:strict','/D_CRT_SECURE_NO_WARNINGS','/Fo'+str(OUT)+'\\',
        '/Fe'+str(OUT/'Batch.exe'),source,test,'/link','/INCREMENTAL:NO']
    build=subprocess.run([str(x) for x in args],env=env,capture_output=True)
    (OUT/'build.log').write_bytes(build.stdout+build.stderr)
    if build.returncode:raise RuntimeError(build.stdout.decode(errors='replace'))
    matrix=b''.join(bytes(x) for x in policy.matrix)
    payload=bytearray(b'NGP1'+struct.pack('<I',len(cases))+matrix+bytes(policy.positions));expected=[]
    for index,row in enumerate(cases):
        role=row['role'];raw=row['native_original'];ca,pa=row['ca'],row['pa']
        seed=hashlib.sha256(f'C_POLICY_V2/{index}/{role}'.encode()).digest()
        proposed,receipt=policy.reshape(raw,ca,pa,role,seed);expected.append((proposed,receipt))
        rng=RandomStream(seed);words=[rng.below(0x100000000) for _ in range(4096)]
        natural=ROLE_POSITIONS[role];importance=[255]*80
        for j,v in policy.roles[role].items():importance[j]=v
        payload+=struct.pack('<HHI',ca,pa,len(natural))+bytes(natural).ljust(25,b'\0')+bytes(importance)+bytes(raw)+struct.pack('<I',len(words))+struct.pack('<4096I',*words)
    (OUT/'input.bin').write_bytes(payload)
    r=subprocess.run([str(OUT/'Batch.exe'),str(OUT/'input.bin'),str(OUT/'output.bin')],capture_output=True)
    (OUT/'checks.log').write_bytes(r.stdout+r.stderr)
    if r.returncode:raise RuntimeError('C batch failed '+str(r.returncode))
    output=(OUT/'output.bin').read_bytes();assert len(output)==8+len(cases)*124 and output[:8]==payload[:8]
    accepted=0;details=[];native_payload=bytearray(b'NGN1'+struct.pack('<I',len(cases))+matrix)
    for index,(row,(wanted,ref)) in enumerate(zip(cases,expected)):
        at=8+index*124;before,after,error,selected,donors,calls,status=struct.unpack_from('<3d3Ii',output,at)
        proposed=list(output[at+40:at+120]);consumed=struct.unpack_from('<I',output,at+120)[0]
        assert proposed==wanted,(index,ref,status,proposed,wanted)
        assert (status==1)==(ref['status']=='ACCEPTED_MODEL_ONLY') and calls==consumed
        assert proposed[:25]==row['native_original'][:25] and proposed[50:52]==row['native_original'][50:52]
        if status==1:
            accepted+=1;assert abs(before-ref['before_Q'])<1e-9 and abs(after-ref['after_Q'])<1e-9 and error<=.01 and 1<=selected<=2
        details.append({'Index':index,'Role':row['role'],'Status':status,'Selected':selected,'Donors':donors,'RandomWords':calls,'QError':error})
        native_payload+=struct.pack('<HHI80B',row['ca'],row['pa'],index,*proposed)
    # The original x86 probe is already compiled and pinned by the retained
    # comparison. This executes it in its own fixture, never in the real FM.
    probe_root=Path((BASE/'CURRENT_NATIVE_PROBE.txt').read_text(encoding='utf-8-sig').strip())
    probes=list(probe_root.glob('*.exe'))
    if len(probes)!=1:raise ValueError('Expected one retained native probe')
    probe_proof=json.loads((probe_root/'BUILD.json').read_text(encoding='utf-8-sig'))
    assert hashlib.sha256(probes[0].read_bytes()).hexdigest()==probe_proof['ExecutableSha256']
    assert hashlib.sha256(Path(probe_proof['Source']).read_bytes()).hexdigest()==probe_proof['SourceSha256']
    (OUT/'native-input.bin').write_bytes(native_payload)
    nr=subprocess.run([str(probes[0]),str(ROOT/'fm.exe'),str(OUT/'native-input.bin'),str(OUT/'native-output.bin')],capture_output=True)
    (OUT/'native.log').write_bytes(nr.stdout+nr.stderr)
    if nr.returncode:raise RuntimeError('Original normalizer probe failed '+str(nr.returncode))
    raw_native=(OUT/'native-output.bin').read_bytes()
    assert raw_native[:8]==b'NGO1'+struct.pack('<I',len(cases)) and len(raw_native)==8+2096*len(cases)
    for index,(row,(wanted,ref)) in enumerate(zip(cases,expected)):
        chunk=raw_native[8+2096*index:8+2096*(index+1)]
        assert struct.unpack_from('<4I',chunk)==(index,1,row['ca'],row['pa'])
        assert list(chunk[16:96])==list(chunk[96:176])==wanted,('Native iterator changed proposal',index,ref)
        details[index]['NativeTwoCallsUnchanged']=True
    (OUT/'DETAILS.json').write_text(json.dumps(details,indent=2)+'\n',encoding='utf-8')
    proof=dict(Status='C_PYTHON_PROFILE_EXACT_TWO_ORIGINAL_X86_NORMALIZATIONS_UNCHANGED_NOT_FM',Cases=len(cases),Accepted=accepted,Unchanged=len(cases)-accepted,
        Sources={str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in [source,source.with_suffix('.h'),test,Path(__file__)]},
        Probe=str(probes[0]),ProbeSHA256=probe_proof['ExecutableSha256'],ExeSHA256=game_sha,NativeOutputBytes=len(raw_native),AttributeOrder='Sorted internal index; explicit serial binary64 sums; independent private SHA stream; experimentV2',
        RuntimeMutation=False)
    (OUT/'RESULT.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'Output':str(OUT),**{k:v for k,v in proof.items() if k!='Sources'}}))


if __name__=='__main__':main()
