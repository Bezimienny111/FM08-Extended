"""Bounded passive lookup of the verified SEASON_SUMMARY_PANEL; no calls/writes."""
import argparse
import ctypes as c
from ctypes import wintypes as w
from datetime import datetime
import json
from pathlib import Path
import struct
import time

from read_annual_inputs import Reader

ROOT=Path(r'J:\FM08dev')
VT=struct.pack('<I',0x0156E9A4)

class Region(c.Structure):
    _fields_=[('base',c.c_void_p),('allocation',c.c_void_p),('allocation_protect',w.DWORD),
              ('size',c.c_size_t),('state',w.DWORD),('protect',w.DWORD),('kind',w.DWORD)]

def capture(pid):
    reader=Reader(pid)
    k=reader.k
    k.VirtualQueryEx.argtypes=[c.c_void_p,c.c_void_p,c.POINTER(Region),c.c_size_t]
    k.VirtualQueryEx.restype=c.c_size_t
    query=k.OpenProcess(0x410,False,pid) # QUERY_INFORMATION + VM_READ, no writes/thread control
    if not query:
        reader.close()
        raise c.WinError(c.get_last_error())
    out=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'/('summary-panel-'+datetime.now().strftime('%H%M%S%f'))
    out.mkdir()
    scanned=0;address=0;regions=0;matches=[];errors=[];started=time.monotonic()
    def u32(data,at):return struct.unpack_from('<I',data,at)[0]
    try:
        while address<0x80000000 and scanned<512*1024*1024 and time.monotonic()-started<12:
            region=Region()
            if not k.VirtualQueryEx(query,address,c.byref(region),c.sizeof(region)):break
            base=region.base or 0;size=region.size
            if size<=0 or base+size<=address:break
            address=base+size
            if region.state!=0x1000 or region.kind!=0x20000 or region.protect&0x100 or not region.protect&0xCC:continue
            regions+=1
            for offset in range(0,size,4*1024*1024):
                count=min(4*1024*1024,size-offset)
                if scanned+count>512*1024*1024:break
                try:data=reader.read(base+offset,count)
                except (OSError,ValueError):continue
                scanned+=count;at=0
                while True:
                    at=data.find(VT,at)
                    if at<0:break
                    pointer=base+offset+at;at+=4
                    if pointer%4:continue
                    try:
                        panel=reader.read(pointer,0xA8)
                        if u32(panel,0x10)!=0x0156E990:continue
                        nation=u32(panel,0x88);summary=u32(panel,0x90)
                        if not nation or not summary:continue
                        country=reader.read(nation,0x20)
                        if u32(country,0)!=0x015AA73C:continue
                        state=reader.read(summary,0x3C);year=struct.unpack_from('<h',state)[0]
                        if not 1900<=year<=2200 or u32(state,4)!=nation or u32(state,0x2C)!=0x0161099C:continue
                        count=struct.unpack_from('<h',state,0x34)[0];capacity=struct.unpack_from('<h',state,0x38)[0]
                        if not 0<=count<=512 or capacity<count:continue
                        rows=[];items=reader.read(u32(state,0x30),count*4) if count else b''
                        for i in range(count):
                            entry=reader.read(u32(items,i*4),12);team=u32(entry,0);comp=u32(entry,4)
                            rows.append({'TeamUid':reader.u32(team+0x14) if team else 0,
                                         'CompetitionUid':reader.u32(comp+0x14) if comp else 0,
                                         'Reason':struct.unpack_from('<b',entry,8)[0]})
                        if state!=reader.read(summary,0x3C) or panel!=reader.read(pointer,0xA8):continue
                        item={'Panel':pointer,'NationUid':u32(country,0x14),'Summary':summary,'NativeYear':year,
                              'FirstYear':struct.unpack_from('<h',panel,0x94)[0],
                              'LastYear':struct.unpack_from('<h',panel,0x96)[0],
                              # +98 is a native byte flag, NOT the selected season.
                              # Selected year is the short at summary+0 above.
                              'HeaderFlag98':panel[0x98],'Rows':rows}
                        matches.append(item)
                        (out/f'panel-{pointer:08x}.bin').write_bytes(panel)
                        (out/f'summary-{summary:08x}.bin').write_bytes(state)
                    except (OSError,ValueError,struct.error) as error:errors.append(str(error)[:100])
                if time.monotonic()-started>=12:break
        result={'Status':'PASSIVE_PANEL_CANDIDATES_REQUIRE_REVIEW','Pid':pid,'Matches':matches,
                'Regions':regions,'ScannedBytes':scanned,'Seconds':time.monotonic()-started,
                'CompleteAddressScan':address>=0x80000000,'Errors':errors[:12],
                'RemoteWrites':0,'RemoteCalls':0,'SuspendOrInputActions':0}
        (out/'RESULT.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));print(out)
    finally:
        k.CloseHandle(query);reader.close()

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--pid',type=int,required=True)
    capture(parser.parse_args().pid)
