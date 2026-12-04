"""One passive, hash/map-bound picker diagnostic snapshot; no calls or writes."""
import argparse
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import struct
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

ROOT=Path(r'J:\FM08dev')
BUILDS={
    'a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22': 'native-draw-20261123-092615910','5d6ffcf9948e618ede4a8e41de1fee8f83bbb2808fab411ca6f24364ff5749f4':'native-draw-20261122-194718762', '9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1':'native-draw-20261122-201955722'}
EVENTS=['InfoEntered','InfoStock','InfoModern','PrepareInvalid','IncomingInvalid','NativeInfoReturnedZero',
        'InfoSuccess','ModernStreamEntered','StreamContextRejected','StreamSelectedRejected','NativeStageReturnedZero',
        'StreamCompleted','OneEntered','OneFailed','RoundLabelAlias','HeaderNameAlias','EchoRejected','RulesEntered',
        'Reserved18','ProvenNonOverlappingNativeInput','Reserved20','Reserved21','Reserved22','Reserved23']

def capture(pid,module):
    digest=hashlib.sha256(module.read_bytes()).hexdigest()
    if digest not in BUILDS:raise ValueError('Unknown diagnostic module; derive/pin its own map first')
    build=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117'/BUILDS[digest]
    if hashlib.sha256((build/'Fm08UefaDraw.dll').read_bytes()).hexdigest()!=digest:raise ValueError('Build differs')
    mapping=(build/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    def symbol(name):
        found=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9a-fA-F]+)\s+.*$',mapping,re.M)
        if len(found)!=1:raise ValueError('Missing/ambiguous symbol '+name)
        return int(found[0],16)-0x10000000
    reader=PrivateReadOnly(pid,module,digest)
    try:
        packed=reader.u32(DATE)
        events=struct.unpack('<24i',reader.read(reader.base+symbol('_fm08_uefa_picker_transport_events'),96))
        last=struct.unpack('<4i',reader.read(reader.base+symbol('_fm08_uefa_picker_transport_last_info'),16))
        result={'Status':'PASSIVE_PICKER_REQUEST_DIAGNOSTICS_REQUIRES_REVIEW','Pid':pid,'Module':str(module),
                'ModuleSha256':digest,'PackedDate':packed,'Events':dict(zip(EVENTS,events)),
                'LastInfo':dict(zip(['PrepareMode','ViewCompetitionUid','IncomingStage','NativeStage'],last)),
                'PrepareInvalid':reader.u32(reader.base+symbol('_fm08_uefa_picker_native_invalid_requests')),
                'PrepareStock':reader.u32(reader.base+symbol('_fm08_uefa_picker_native_legacy_requests')),
                'StatusHeader':struct.unpack('<19i',reader.read(reader.base+symbol('_status'),76)),
                'RemoteWrites':0,'RemoteCalls':0,'Suspended':False,
                'Limit':'Counters indicate server serialization boundaries, not proof of correct client presentation.'}
        if packed!=reader.u32(DATE):raise ValueError('Date changed during read; retain paused state')
        out=ROOT/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'/('picker-diagnostics-'+datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
        out.mkdir();(out/'RESULT.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
        print(json.dumps({'Evidence':str(out/'RESULT.json'),**result}))
    finally:reader.close()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pid',type=int,required=True);p.add_argument('--module',type=Path,required=True)
    a=p.parse_args();capture(a.pid,a.module)
