"""Passive pinned readback after loading the separately recovered autosave."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import pefile
from private_readonly_process import PrivateReadOnly

ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
BUILD=BASE/'autosave-fix-20261126T145745933422Z'
PACKAGE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/AutosaveFix_X50_20261126_145904_429385'
MODULE=PACKAGE/'native/Fm08UefaDraw.dll'
NATIVE=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261125-132710231'
OUT=BASE/('autosave-recovery-load-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
OUT.mkdir()
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
assert sha(MODULE)=='a7b4d790f988f4ea82e5bed41f667c41d4f3427ea895c429ccd643997ea38b50'
assert sha(NATIVE/'Fm08UefaDraw.map')=='48f7ffbd6e9425c4de1326194631ba243ba3e9c4c979d22854b547aecff9d77d'
mapping=(NATIVE/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
pe=pefile.PE(str(MODULE),fast_load=True)
def symbol(name,obj):
    hits=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9a-fA-F]+)\s+.*'+re.escape(obj)+r'\s*$',mapping,re.MULTILINE)
    assert len(hits)==1
    return int(hits[0],16)-pe.OPTIONAL_HEADER.ImageBase
r=PrivateReadOnly(5252,MODULE,sha(MODULE))
try:
    load=r.read(r.exports['fm08_uefa_private_modern_load_control'],64)
    owner=r.u32(r.base+symbol('_owner','Fm08UefaPrivateModernOwner.obj'))
    finance_address=r.u32(owner+132)
    finance=r.large(finance_address,8163136)
    qualifying=r.read(r.base+symbol('_qualifying','Fm08UefaRuntime.obj'),25964)
    cards=r.read(r.base+symbol('_cards','Fm08UefaRuntime.obj'),21624)
    date=r.u32(0x1b1ee14)
    expected_date=int(sys.argv[1]) if len(sys.argv)>1 else 131596468
    assert date==expected_date
    assert load==r.read(r.exports['fm08_uefa_private_modern_load_control'],64)
    assert finance==r.large(finance_address,8163136)
    for name,data in [('finance',finance),('qualifying',qualifying),('cards',cards),('load-header',load)]:
        (OUT/(name+'.bin')).write_bytes(data)
    (OUT/'RESULT.json').write_text(json.dumps(dict(Status='PASSIVE_RECOVERED_B_SNAPSHOT_PENDING_COMPARISON',
        PID=5252,PackedDate=date,LoadHeader=struct.unpack('<16I',load),RemoteWrites=0,RemoteCalls=0)),encoding='utf-8')
finally:r.close()
test=OUT/'readback';test.mkdir()
prior=BUILD/'ModernSaveLoadBarrierChecks'
for file in ['FmLauncher.dll','FmLauncher.Tests.runtimeconfig.json']:
    shutil.copy2(prior/file,test/file)
rsp=(prior/'test.rsp').read_text(encoding='utf-8-sig').replace(str(prior),str(test)).replace('ModernSaveLoadBarrierChecks','ModernSaveReadback20261122')
(test/'test.rsp').write_text(rsp,encoding='utf-8')
csc=next(Path('C:/Program Files/dotnet/sdk').glob('*/Roslyn/bincore/csc.dll'))
for name,args in [('build',['dotnet',str(csc),'@'+str(test/'test.rsp')]),
                  ('readback',['dotnet',str(test/'FmLauncher.Tests.dll'),str(ROOT/'Dane/games/UEFA_X50_RECOVERED_B.fm'),str(PACKAGE/'uefa-deployment.json'),str(OUT),str(OUT/'authenticated')])]:
    with (OUT/(name+'.log')).open('xb') as f:
        ret=subprocess.run(args,stdout=f,stderr=subprocess.STDOUT)
    if ret.returncode:raise RuntimeError((OUT/(name+'.log')).read_text(encoding='utf-8-sig',errors='replace'))
print(str(OUT),flush=True)
