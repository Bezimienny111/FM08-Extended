"""Bounded passive current-menu source read, never game calls or writes."""
import argparse
from datetime import datetime
import json
from pathlib import Path
import struct
from private_readonly_process import PrivateReadOnly

ROOT=Path(r'J:\FM08dev')
MODULE=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-110001345/Fm08UefaDraw.dll'
DIGEST='5ca2fabde5eb8323a03a7dc3fff4df35cbd031000d19722821b01840bcb5fdd4'

def capture(pid):
    reader=PrivateReadOnly(pid,MODULE,DIGEST)
    try:
        load=reader.read(reader.exports['fm08_uefa_private_modern_load_control'],64)
        state=struct.unpack('<16I',load)
        assert state[0]==5 and state[2]==7 and state[4]==0 and state[6] and state[7]
        header=reader.read(0x019152E0,16)
        data=struct.unpack_from('<I',header,4)[0];count=struct.unpack_from('<h',header,8)[0]
        assert data and 0<count<128
        found=[]
        for pointer in struct.unpack('<'+'I'*count,reader.read(data,4*count)):
            bucket=reader.read(pointer,40);nation,continent=struct.unpack_from('<II',bucket,16)
            if nation or not continent:continue
            c=reader.read(continent,28)
            if struct.unpack_from('<I',c)[0]!=0x015CA6EC or struct.unpack_from('<i',c,20)[0]!=3:continue
            items=struct.unpack_from('<I',bucket,8)[0];n=bucket[12];assert items and 0<n<128
            rows=[]
            for row_pointer in struct.unpack('<'+'I'*n,reader.read(items,4*n)):
                row=reader.read(row_pointer,20);comp=struct.unpack_from('<I',row)[0]
                raw=reader.read(comp,0xF0);vt=struct.unpack_from('<I',raw)[0]
                assert vt in (0x015F6D4C,0x0160D61C)
                rows.append({'Uid':struct.unpack_from('<i',raw,20)[0],'Comp':hex(comp),
                             'Vtable':hex(vt),'Kind':raw[0xE9],'Stages':raw[0xD4],'GroupedChildren':row[16]})
            found.append(rows)
        assert len(found)==1
        rows=found[0];assert len(rows)==5 and {x['Uid'] for x in rows}=={1301394,1301396,1301398,1301397,99000001}
        inert=next(x for x in rows if x['Uid']==1301398)
        assert inert['Vtable']=='0x15f6d4c' and inert['Kind']==4 and inert['Stages']==0
        assert reader.read(0x019152E0,16)==header and reader.read(reader.exports['fm08_uefa_private_modern_load_control'],64)==load
        events=struct.unpack('<8I',reader.read(reader.exports['fm08_uefa_menu_events'],32))
        result={'Status':'RUNTIME_FIVE_SOURCE_OBJECTS_RETAINED_WITH_INERT_INTERTOTO_NOT_VISUAL_PROOF',
                'Pid':pid,'ModuleSha256':DIGEST,'Epoch':state[6],'Token':state[7],
                'EuropeUid':3,'SourceCompetitions':rows,'MenuEvents':events,
                'ReadCalls':reader.reads,'ReadBytes':reader.bytes_read,'RemoteCalls':0,'RemoteWrites':0}
        out=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'/('menu-source-live-'+datetime.now().strftime('%Y%m%d-%H%M%S%f'))
        out.mkdir();(out/'RESULT.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));print(out)
    finally:reader.close()

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--pid',type=int,required=True)
    capture(parser.parse_args().pid)
