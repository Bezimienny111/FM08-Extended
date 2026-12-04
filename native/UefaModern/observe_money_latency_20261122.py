"""Bounded passive money-header observer. Never calls/writes/suspends FM code."""
import argparse
import ctypes as c
from ctypes import wintypes as w
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import struct
import time

from private_readonly_process import PrivateReadOnly


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--pid',type=int,required=True)
    p.add_argument('--controller-pid',type=int,required=True)
    p.add_argument('--module',type=Path,required=True)
    p.add_argument('--seconds',type=int,default=1200)
    p.add_argument('--stop-date',default='2009-05-23')
    a=p.parse_args(); assert 1<=a.seconds<=1800
    sha=hashlib.sha256(a.module.read_bytes()).hexdigest()
    assert sha in {
        '77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34',
        '2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761',
        'd4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0',
        # Picker-only native delta; same exported money ABI1/131348 header.
        '9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1','a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22',
    }
    year,month,day=map(int,a.stop_date.split('-'))
    target_date=datetime(year,month,day).date()
    stop=(year<<16)+(target_date-datetime(year,1,1).date()).days
    root=Path('J:/FM08dev/FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120')
    out=root/('money-latency-'+datetime.now().strftime('%Y%m%d-%H%M%S-%f'));out.mkdir()
    (root/'ACTIVE_MONEY_LATENCY_OBSERVER.txt').write_text(str(out),encoding='utf-8')
    r=PrivateReadOnly(a.pid,a.module,sha); k=r.k
    k.GetProcessTimes.argtypes=[w.HANDLE,c.POINTER(w.FILETIME),c.POINTER(w.FILETIME),c.POINTER(w.FILETIME),c.POINTER(w.FILETIME)]
    k.GetProcessTimes.restype=w.BOOL
    controller=k.OpenProcess(0x1000,False,a.controller_pid)
    if not controller: r.close();raise c.WinError(c.get_last_error())
    def cpu(handle):
        values=[w.FILETIME() for _ in range(4)]
        if not k.GetProcessTimes(handle,*(c.byref(x) for x in values)):raise c.WinError(c.get_last_error())
        return sum((x.dwHighDateTime<<32)|x.dwLowDateTime for x in values[2:])/10_000_000
    started=time.monotonic();previous=None;events=[];settled=None;terminal='OBSERVATION_TIMEOUT_NOT_PROCESS_TERMINAL'
    print(json.dumps({'Status':'STARTED_READ_ONLY','Evidence':str(out),'Pid':a.pid,'ControllerPid':a.controller_pid}),flush=True)
    try:
        with (out/'observations.jsonl').open('x',encoding='utf-8') as stream:
            while time.monotonic()-started<a.seconds:
                head=r.read(r.exports['fm08_uefa_private_money'],80)
                packed=r.u32(0x1B1EE14)
                if head!=r.read(r.exports['fm08_uefa_private_money'],80):
                    time.sleep(1);continue
                h=struct.unpack('<20i',head);assert h[:2]==(1,131348)
                key=(packed,*h)
                if key!=previous:
                    record={'Utc':datetime.now(timezone.utc).isoformat(),'ElapsedSeconds':round(time.monotonic()-started,3),
                        'Date':packed,'MoneyHeader':h,'ControllerCpuSeconds':cpu(controller),'FmCpuSeconds':cpu(r.handle)}
                    events.append(record);stream.write(json.dumps(record)+'\n');stream.flush();previous=key
                    print(json.dumps({k:v for k,v in record.items() if k!='MoneyHeader'},default=str)+' '+str(h[3:8])+f' command{h[18]} kind{h[11]} cup{h[12]}',flush=True)
                if packed>=stop and h[3]==0:
                    settled=settled or time.monotonic()
                    if time.monotonic()-settled>=5:
                        terminal='TARGET_DATE_REACHED_AND_NATIVE_MONEY_RELEASED';break
                else:settled=None
                time.sleep(1)
    except OSError as e:
        terminal='READ_FAILED_PROCESS_STATE_NOT_INFERRED';events.append({'ReadError':str(e)})
    finally:
        r.close();k.CloseHandle(controller)
        report={'Status':terminal,'Pid':a.pid,'ControllerPid':a.controller_pid,'ModuleSha256':sha,
            'ObservationSeconds':round(time.monotonic()-started,3),'ChangedSamples':len(events),
            'ResolutionSeconds':1,'RemoteWrites':0,'RemoteCalls':0,'ProcessSuspendOrResume':False,
            'Limit':'Only observed intervals; one-second sampling and scheduling affect timing. No A/B baseline or leak claim.'}
        (out/'RESULT.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8');print(json.dumps(report),flush=True)


if __name__=='__main__':main()
