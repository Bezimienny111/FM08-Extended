"""Read the exact passive getter trace export;never call an export or patch FM."""
import argparse,json,re,struct,sys
from pathlib import Path
import pefile
import workbench as wb
from reputation_rankinfo_trace_decode import BYTES,decode

def binding(build,module):
    build=Path(build).resolve();module=Path(module).resolve();report=json.loads((build/'BUILD.json').read_text(encoding='utf-8-sig'))
    if report['Status']!='PASSIVE_GETTER_TRACE_PRIVATE_NATIVE_COMPILED_NOT_PACKAGED_OR_FM_PROVEN':raise ValueError('Exact getter-trace build required')
    if wb.digest(module)!=report['CandidateNativeSha256'] or any(wb.digest(Path(p))!=h for p,h in report['Inputs'].items()):raise ValueError('Trace module/build inputs differ')
    if wb.digest(build/'PrivateInstallRankInfoTrace.c')!=report['GeneratedInstallerSha256']:raise ValueError('Generated installer differs')
    pe=pefile.PE(str(module));exports={s.name.decode():s.address for s in pe.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
    mapping=(build/'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    def rva(name):
        rows=re.findall(r'^\s*\S+\s+_'+re.escape(name)+r'\s+([0-9A-Fa-f]+)\s+.*$',mapping,re.M)
        if len(rows)!=1:raise ValueError('Ambiguous mapped symbol '+name)
        return int(rows[0],16)-pe.OPTIONAL_HEADER.ImageBase
    symbols={name:rva(name) for name in ('fm08_rankinfo_query_trace','fm08_rankinfo_query_trace_install_result','fm08_rank_query_trace_entry')}
    for name in ('fm08_rankinfo_query_trace','fm08_rankinfo_query_trace_install_result'):
        if symbols[name]!=exports[name] or symbols[name]!=report['Exports'][name]:raise ValueError('Export/map/build binding differs')
    return report,exports,symbols

def capture(build,module,output,pid=None):
    build=Path(build).resolve();module=Path(module).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    report,exports,symbols=binding(build,module)
    paths=[Path(__file__),Path(__file__).with_name('reputation_rankinfo_trace_decode.py'),build/'BUILD.json',build/'Fm08UefaDraw.map',build/'PrivateInstallRankInfoTrace.c',module]
    pins={str(p):wb.digest(p) for p in paths}
    if pid is None:
        output.mkdir(exist_ok=False)
        result=dict(Status='PASS_EXACT_TRACE_NATIVE_EXPORT_MAP_BINDING_NO_PROCESS_ACCESS',Symbols=symbols,ModuleSha256=wb.digest(module),InputPins=pins,
            ProcessAccess=False,EngineCalls=0,GameWrites=0,Installed=False)
        wb.dump_new(output/'RESULT.json',result)
        return result
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    reader=PrivateReadOnly(pid,module,report['CandidateNativeSha256'])
    try:
        addr=reader.exports['fm08_rankinfo_query_trace'];status=reader.exports['fm08_rankinfo_query_trace_install_result']
        if addr!=reader.base+symbols['fm08_rankinfo_query_trace'] or status!=reader.base+symbols['fm08_rankinfo_query_trace_install_result']:raise ValueError('Live export/map differ')
        if reader.u32(status)!=1:raise ValueError('Getter observer was not installed at startup')
        code=reader.read(0xD73AE0,5)
        if code[0]!=0xE9 or 0xD73AE5+struct.unpack_from('<i',code,1)[0]!=reader.base+symbols['fm08_rank_query_trace_entry']:raise ValueError('Actual getter branch differs')
        date=reader.u32(DATE);header=reader.read(addr,80)
        if struct.unpack_from('<I',header,20)[0]:raise ValueError('Observer is writing;retry same process when stable')
        load_addr=reader.exports['fm08_uefa_private_modern_load_control'];control=reader.read(load_addr,64)
        raw=reader.large(addr,BYTES);decoded=decode(raw)
        if reader.read(addr,80)!=header or raw[:80]!=header or reader.read(load_addr,64)!=control or reader.u32(DATE)!=date:raise ValueError('Trace/load frame changed;retry same process')
        decoded.update(Pid=pid,PackedDate=date,ModuleSha256=report['CandidateNativeSha256'],CurrentLoadFrame=list(struct.unpack('<16I',control)),
            OriginalBranchDestination=reader.base+symbols['fm08_rank_query_trace_entry'],RemoteReads=reader.reads,RemoteBytes=reader.bytes_read,GameWrites=0,EngineCalls=0,InputPins=pins)
        for row in decoded['Rows']:
            row['RawVtableMatchesOriginalActualComp']=row['Raw']['raw_vtable']==0x15F6D4C
    finally:reader.close()
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Pinned inputs changed')
    output.mkdir(exist_ok=False);(output/'trace.bin').write_bytes(raw);wb.dump_new(output/'RESULT.json',decoded)
    return {k:v for k,v in decoded.items() if k not in ('InputPins','Rows','Limits')}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--build',type=Path,required=True);p.add_argument('--module',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);p.add_argument('--pid',type=int);a=p.parse_args()
    result=capture(a.build,a.module,a.output,a.pid)
    print(json.dumps({k:v for k,v in result.items() if k!='InputPins'}))
