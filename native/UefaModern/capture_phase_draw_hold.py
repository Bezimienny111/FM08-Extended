"""Passive, pinned-image snapshot of a held UEFA draw; never calls/writes game code."""
import argparse
import ctypes as c
import hashlib
import json
import re
import struct
from datetime import datetime
from pathlib import Path
from read_annual_inputs import Reader

ROOT = Path(r'J:\FM08dev')
RESEARCH = ROOT / 'FmLauncher/data/research/UEFA_MODERN_PORT_20261117'
RUNTIME = ROOT / 'UEFA_Private_20261119_201620562377'

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pid', type=int, required=True)
    parser.add_argument('--module', type=Path, required=True)
    parser.add_argument('--sha256', required=True)
    parser.add_argument('--map', type=Path, required=True)
    args = parser.parse_args()
    module = args.module.resolve()
    reader = Reader(args.pid)
    try:
        assert hashlib.sha256(module.read_bytes()).hexdigest() == args.sha256
        ps = c.WinDLL('psapi', use_last_error=True)
        ps.EnumProcessModulesEx.argtypes = [c.c_void_p,c.c_void_p,c.c_ulong,c.POINTER(c.c_ulong),c.c_ulong]
        ps.GetModuleFileNameExW.argtypes = [c.c_void_p,c.c_void_p,c.c_wchar_p,c.c_ulong]
        handle = reader.k.OpenProcess(0x410, False, args.pid)
        assert handle
        try:
            modules = (c.c_void_p * 2048)(); used = c.c_ulong()
            assert ps.EnumProcessModulesEx(handle, modules, c.sizeof(modules), c.byref(used), 3)
            found = []
            for mod in modules[:used.value // c.sizeof(c.c_void_p)]:
                path = c.create_unicode_buffer(32768)
                if ps.GetModuleFileNameExW(handle, mod, path, len(path)) and path.value.lower() == str(module).lower():
                    found.append(mod)
            assert len(found) == 1
            base = found[0]
        finally:
            reader.k.CloseHandle(handle)
        mapping = args.map.read_text()
        def address(symbol):
            match = re.search(r'^\s*\w+:\w+\s+' + re.escape(symbol) + r'\s+([0-9a-fA-F]{8})\b', mapping, re.M)
            assert match, symbol
            return base + int(match[1],16) - 0x10000000
        out = RESEARCH / ('phase-draw-hold-' + datetime.now().strftime('%Y%m%d-%H%M%S%f'))
        out.mkdir()
        sizes = {'_annual_phase_input':1748,'_annual_phase_plans':3312,'_status':76,'_qualifying':25964}
        raw = {}
        for symbol, size in sizes.items():
            raw[symbol] = reader.read(address(symbol),size)
            (out / (symbol[1:] + '.bin')).write_bytes(raw[symbol])
        teams = [[dict(zip(('Uid','Nation','CoefficientMilli','TieOrder'),struct.unpack_from('<4i',raw['_annual_phase_input'],8+(cup*36+i)*16))) for i in range(36)] for cup in range(3)]
        report = {'Evidence':'ACTUAL_FM_PASSIVE_READ_ONLY','Pid':args.pid,'Module':str(module),'ModuleSha256':args.sha256,'Base':base,
                  'NativeDate':reader.u32(0x1B1EE14),'Status':list(struct.unpack('<19I',raw['_status'])),
                  'QualifyingHeader':list(struct.unpack_from('<27I',raw['_qualifying'])),
                  'Attempted':reader.u32(address('_annual_phase_draw_attempted')),
                  'Active':reader.u32(address('_annual_phases_active')),
                  'Teams':teams,'FileHashes':{k:hashlib.sha256(v).hexdigest() for k,v in raw.items()},
                  'Limits':'No game calls, RNG calls, writes, thread suspension, or exact failed-RNG replay claims.'}
        assert reader.read(address('_annual_phase_input'),1748) == raw['_annual_phase_input']
        assert reader.read(address('_qualifying'),25964) == raw['_qualifying']
        (out / 'RESULT.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
        print(json.dumps({'Output':str(out),'Date':report['NativeDate'],'Attempted':report['Attempted'],'Active':report['Active'],'CompletedMask':hex(report['QualifyingHeader'][25]),'Nations':[{str(n):sum(t['Nation']==n for t in cup) for n in sorted({t['Nation'] for t in cup})} for cup in teams]}))
    finally:
        reader.close()

if __name__ == '__main__':
    main()
