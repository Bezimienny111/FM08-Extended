"""Read-only capture of the pinned autosave name/close lifecycle failure."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import struct
from private_readonly_process import PrivateReadOnly

ROOT=Path(__file__).resolve().parents[3]
PACKAGE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/Reputation_X50_20261126_133751_725419'
OUT=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'/('autosave-name-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
OUT.mkdir()
r=PrivateReadOnly(14112,PACKAGE/'native/Fm08UefaDraw.dll','a7b4d790f988f4ea82e5bed41f667c41d4f3427ea895c429ccd643997ea38b50')
def u(b,at=0):return struct.unpack_from('<I',b,at)[0]
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
try:
    site=0x01094196
    jump=r.read(site,8)
    assert jump[0]==0xe9
    code=site+5+struct.unpack_from('<i',jump,1)[0]
    prefix=r.read(code,9)
    assert prefix[:4]==bytes.fromhex('9c60833d') and prefix[8]==1
    state=u(prefix,4)-12
    header=r.read(state,24)
    assert u(header)==0 and u(header,8)==0 and 0<u(header,4)<=2048
    entry_size=4152
    raw=r.large(state+24,u(header,4)*entry_size)
    rows=[]
    for index in range(u(header,4)):
        b=raw[index*entry_size:(index+1)*entry_size]
        def text(at,off):
            n=u(b,at)
            assert n<1024
            return b[off:off+n*2].decode('utf-16-le')
        # Close records intentionally have no string references/captured strings.
        row=dict(Index=index,Kind=u(b),ThreadId=u(b,4),Context=u(b,12),Mode=u(b,16),Phase=u(b,20),
            SourceReference=u(b,24),TargetReference=u(b,28),Result=u(b,32),ArchiveOrFile=u(b,36),
            NativeToken=u(b,40),PackedDate=u(b,44),
            Source=text(48,56) if u(b,48)<1024 else None,
            Target=text(52,2104) if u(b,52)<1024 else None,RawHex=b.hex())
        rows.append(row)
    assert r.read(state,24)==header
    ref=r.u32(0x01911238)
    name=r.read(ref,32)
    assert ref==0x0125b300 and name.startswith(b'auto save\0')
    pending_files=list((PACKAGE/'journals/saves').glob('*-prepared-*.pending'))
    assert len(pending_files)==1
    pending=pending_files[0]
    shutil.copy2(pending,OUT/'prepared.pending')
    source=ROOT/'Dane/games/auto save.fm'
    source_hash=sha(source)
    copy=OUT/'auto-save-preserved.fm'
    shutil.copy2(source,copy)
    assert sha(source)==sha(copy)==source_hash
    (OUT/'probes.bin').write_bytes(header+raw)
    result=dict(Status='READ_ONLY_AUTOSAVE_NAME_FAILURE_CAPTURED_NOT_RECOVERED',PID=14112,
        NativeModuleSHA256='a7b4d790f988f4ea82e5bed41f667c41d4f3427ea895c429ccd643997ea38b50',
        EXESHA256='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d',
        ProbeState=state,HeaderHex=header.hex(),Events=rows,SaveNameReference=ref,SaveNameBytes=name.hex(),
        PreparedJournalOriginal=str(pending),PreparedJournalSHA256=sha(pending),
        OriginalSave=str(source),OriginalSaveSHA256=source_hash,PreservedSave=str(copy),SaveBytes=copy.stat().st_size,
        CurrentDateRaw=r.read(0x1b1ee14,4).hex(),RemoteWrites=0,RemoteCalls=0,OriginalFilesModified=False)
    (OUT/'RESULT.json').write_text(json.dumps(result,ensure_ascii=True,indent=2),encoding='utf-8')
    print(json.dumps({'Evidence':str(OUT),'Events':[{k:v for k,v in x.items() if k!='RawHex'} for x in rows]},ensure_ascii=True))
finally:r.close()
