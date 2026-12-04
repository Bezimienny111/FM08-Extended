"""Passive, pinned snapshot of the June 5 annual-boundary hold; no process writes."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import struct
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

root = Path(r'J:\FM08dev')
folder = root/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'/('annual-june05-hold-'+datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
folder.mkdir()
r = PrivateReadOnly(17524, root/'UEFA_Private_20261121_151945484291/Fm08UefaDraw.dll', 'f2ee2f7b554dadb34814d01650fba1c2d7221d6262bdf98a81b7a0ce37c6bef2')
try:
    packed = r.u32(DATE)
    a = r.exports['fm08_uefa_annual_boundary_control']
    annual = r.read(a, 140964)
    header = struct.unpack_from('<16i', annual)
    assert annual[:64] == r.read(a,64), 'Annual header changed during snapshot'
    blobs = {'annual.bin': annual,
             'capture.bin': r.large(r.exports['fm08_uefa_private_modern_capture'],8235508),
             'status.bin': r.read(r.base+0x153E628,76)}
    owner = r.u32(r.base+0x156E430)
    blobs['finance.bin'] = r.large(r.u32(owner+132),8163136)
    for name, data in blobs.items():
        (folder/name).write_bytes(data)
    archive = annual[64436:64436+50416]
    ah = struct.unpack_from('<4i',archive)
    assert ah[0:3] == (1,50416,2007) and 0 < ah[3] <= 1800
    matches=[]
    for i in range(ah[3]):
        row=struct.unpack_from('<7I',archive,16+i*28)
        matches.append(dict(zip(('Cup','Season','Stage','Home','Away','Date','Goals'),row)))
    (folder/'archive-matches.json').write_text(json.dumps(matches,indent=2),encoding='utf-8')
    result={'Status':'PASSIVE_ANNUAL_HOLD_CAPTURE_NOT_FIXED','Pid':17524,'PackedDate':packed,
            'AnnualHeader':header,'ArchiveHeader':ah,'NativeStatus':struct.unpack('<19i',blobs['status.bin']),
            'Files':{n:{'Bytes':len(v),'Sha256':hashlib.sha256(v).hexdigest()} for n,v in blobs.items()},
            'ProcessWrites':False,'RemoteCalls':False,'Evidence':str(folder)}
    (folder/'RESULT.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    (folder.parent/'ACTIVE_ANNUAL_JUNE05_HOLD.txt').write_text(str(folder/'RESULT.json'),encoding='utf-8')
    print(json.dumps(result,indent=2))
finally:
    r.close()
