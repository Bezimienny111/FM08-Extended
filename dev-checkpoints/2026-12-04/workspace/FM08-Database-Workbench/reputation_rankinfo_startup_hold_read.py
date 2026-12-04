"""Bounded pinned startup-hold reads. No calls, writes, debugger or suspension."""
import argparse,ctypes as c,json,re,shutil,struct,sys
from ctypes import wintypes as w
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import binding

def capture(package,pid,output):
    out=Path(output).resolve();assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    package=Path(package).resolve();d,n,module,build,symbols,branches=binding(package)
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    out.mkdir();shutil.copyfile(__file__,out/'reader.py')
    mapping=(build.parent/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    reader=PrivateReadOnly(pid,module,n['CandidateNativeSha256'])
    try:
        def addr(name,obj):
            hits=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9A-Fa-f]+)\s+(?:f\s+)?'+re.escape(obj)+r'\s*$',mapping,re.M)
            assert len(hits)==1,(name,obj)
            return reader.base+int(hits[0],16)-0x10000000
        controls={}
        for key in ('fm08_reputation_rankinfo_control','fm08_uefa_private_modern_load_control','fm08_uefa_annual_boundary_control'):
            raw=reader.read(reader.exports[key],64);(out/(key+'.bin')).write_bytes(raw);controls[key]=list(struct.unpack('<16i',raw))
        owner=reader.u32(reader.base+symbols['owner']);raw=reader.read(owner,48);(out/'owner.bin').write_bytes(raw)
        status=reader.read(addr('_status','Fm08UefaRuntime.obj'),76)
        result=dict(Pid=pid,NativeBase=reader.base,Count=controls,Owner=list(struct.unpack('<10iQ',raw)),
                    RuntimeStatus=list(struct.unpack('<19i',status)),Date=reader.u32(0x1B1EE14),Token=reader.u32(0x1911160))
        (out/'setup.bin').write_bytes(reader.read(addr('_setup','Fm08UefaRuntime.obj'),64))
        k=c.WinDLL('kernel32');nt=c.WinDLL('ntdll')
        k.OpenThread.argtypes=[w.DWORD,w.BOOL,w.DWORD];k.OpenThread.restype=w.HANDLE
        k.CreateToolhelp32Snapshot.argtypes=[w.DWORD,w.DWORD];k.CreateToolhelp32Snapshot.restype=w.HANDLE;k.CloseHandle.argtypes=[w.HANDLE]
        class TE(c.Structure):
            _fields_=[('size',w.DWORD),('usage',w.DWORD),('id',w.DWORD),('pid',w.DWORD),('base',w.LONG),('delta',w.LONG),('flags',w.DWORD)]
        class TBI(c.Structure):
            _fields_=[('status',w.LONG),('teb',c.c_void_p),('pid',c.c_void_p),('tid',c.c_void_p),('affinity',c.c_size_t),('priority',w.LONG),('basepriority',w.LONG)]
        k.Thread32First.argtypes=[w.HANDLE,c.POINTER(TE)];k.Thread32Next.argtypes=[w.HANDLE,c.POINTER(TE)]
        nt.NtQueryInformationThread.argtypes=[w.HANDLE,w.ULONG,c.c_void_p,w.ULONG,c.c_void_p]
        snapshot=k.CreateToolhelp32Snapshot(4,0);rows=[]
        assert snapshot not in (None,c.c_void_p(-1).value)
        try:
            t=TE();t.size=c.sizeof(t);more=k.Thread32First(snapshot,c.byref(t))
            while more:
                if t.pid==pid:
                    handle=k.OpenThread(0x40,False,t.id)
                    if handle:
                        try:
                            info=TBI();code=nt.NtQueryInformationThread(handle,0,c.byref(info),c.sizeof(info),None)
                            row=dict(Thread=t.id,Query=code,Teb64=info.teb)
                            if code==0:
                                candidates=[info.teb+0x2000]
                                try:candidates.insert(0,info.teb+struct.unpack('<i',reader.read(info.teb+0x180C,4))[0])
                                except OSError:pass
                                for teb in dict.fromkeys(candidates):
                                    if not 0<teb<0xFFFFFFFF:continue
                                    try:tib=struct.unpack('<7I',reader.read(teb,28))
                                    except OSError:continue
                                    if tib[6]!=teb or not 0<tib[2]<tib[1]<=0xFFFFFFFF or tib[1]-tib[2]>2*1024*1024:continue
                                    stack=reader.large(tib[2],tib[1]-tib[2]);(out/f'thread-{t.id}-stack.bin').write_bytes(stack)
                                    hits=[]
                                    for off in range(0,len(stack)-3,4):
                                        value=struct.unpack_from('<I',stack,off)[0]
                                        if 0xD60000<=value<0xDC0000 or reader.base<=value<reader.base+0x300000:hits.append([tib[2]+off,value])
                                    row.update(Teb32=teb,StackLow=tib[2],StackHigh=tib[1],Hits=hits);break
                            rows.append(row)
                        finally:k.CloseHandle(handle)
                more=k.Thread32Next(snapshot,c.byref(t))
        finally:k.CloseHandle(snapshot)
        result['Threads']=rows
        for key,values in controls.items():assert reader.read(reader.exports[key],64)==struct.pack('<16i',*values),'Control moved during read'
        assert reader.read(owner,48)==raw,'Owner moved during read'
        result.update(GameWrites=0,EngineCalls=0,SuspendCalls=0,RemoteReads=reader.reads,RemoteBytes=reader.bytes_read,
                      InputPins={str(p):wb.digest(p) for p in (Path(__file__),package/'uefa-deployment.json',build,build.parent/'Fm08UefaDraw.map',module,package/'FmLauncher.dll')})
        journals=sorted((package/'journals').glob('owner-*.log'),key=lambda p:p.stat().st_mtime,reverse=True)
        if journals:shutil.copyfile(journals[0],out/'owner.log')
        wb.dump_new(out/'RESULT.json',result)
        print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins','Threads')}))
    finally:reader.close()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',required=True);p.add_argument('--pid',type=int,required=True);p.add_argument('--output',required=True)
    a=p.parse_args();capture(a.package,a.pid,a.output)
