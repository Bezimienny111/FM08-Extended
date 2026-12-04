"""Passive selector readout; no calls/writes/attach/suspend/close in FM."""
from pathlib import Path
from datetime import datetime
import argparse
import hashlib
import json
import struct
import ctypes as c
from ctypes import wintypes as w

from private_readonly_process import PrivateReadOnly, ModuleEntry
from read_annual_inputs import Reader


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--package', type=Path)
    source.add_argument('--classic-record', type=Path)
    args = parser.parse_args()
    if args.classic_record:
        record = json.loads(args.classic_record.read_text(encoding='utf-8-sig'))
        if record['Selection']['Mode'] != 'CLASSIC' or record['UefaModuleInstalled']:
            raise ValueError('Explicit CLASSIC trial record required')
        package = args.classic_record.resolve().parent
        installed = {'ProcessId': record['Pid'], 'installed': record['Filter'],
                     'Mode': 'CLASSIC', 'XmlPaths': record['Selection']['XmlPaths']}
        memory = Reader(record['Pid'])
        if memory.path.resolve() != Path(record['Game']).resolve():
            memory.close()
            raise ValueError('Observed executable is not the owned original game')
    else:
        package = args.package.resolve()
        manifest = json.loads((package / 'private-deployment.json').read_text(encoding='utf-8-sig'))
        records = list(package.glob('database-filter-installed-*.json'))
        if len(records) != 1:
            raise ValueError('One exact fresh-session installation record required')
        installed = json.loads(records[0].read_text(encoding='utf-8-sig'))
        memory = PrivateReadOnly(installed['ProcessId'], Path(manifest['Module']['Path']), manifest['Module']['Sha256'])
    receipt = installed['installed']
    pid, state, code = installed['ProcessId'], receipt['DataAddress'], receipt['CodeAddress']
    try:
        classic_modules = None
        if args.classic_record:
            resources = Path(record['OriginalResources'])
            if hashlib.sha256(resources.read_bytes()).hexdigest() != record['OriginalResourcesSha256'].lower():
                raise ValueError('Original competition resources changed')
            k = memory.k
            k.CreateToolhelp32Snapshot.argtypes = [w.DWORD, w.DWORD]
            k.CreateToolhelp32Snapshot.restype = w.HANDLE
            k.Module32FirstW.argtypes = [w.HANDLE, c.POINTER(ModuleEntry)]
            k.Module32NextW.argtypes = [w.HANDLE, c.POINTER(ModuleEntry)]
            snapshot = k.CreateToolhelp32Snapshot(0x18, pid)
            if snapshot in (None, c.c_void_p(-1).value):
                raise c.WinError(c.get_last_error())
            classic_modules = []
            try:
                row = ModuleEntry()
                row.size = c.sizeof(row)
                more = k.Module32FirstW(snapshot, c.byref(row))
                while more:
                    classic_modules.append(row.path)
                    more = k.Module32NextW(snapshot, c.byref(row))
            finally:
                k.CloseHandle(snapshot)
            if any(Path(path).name.lower() == 'fm08uefadraw.dll' for path in classic_modules):
                raise ValueError('Modern UEFA module is loaded in CLASSIC trial')
        calls = []
        for site, target in ((0x5073D4, code), (0x507410, code + 0x1000)):
            raw = memory.read(site, 5)
            actual = (site + 5 + struct.unpack_from('<i', raw, 1)[0]) & 0xffffffff
            if raw[0] != 0xe8 or actual != target:
                raise ValueError('Fresh selector call differs from its installation record')
            calls.append({'Site': hex(site), 'Target': hex(target), 'Bytes': raw.hex()})
        before = memory.read(state, 64)
        fields = struct.unpack('<16I', before)
        size = fields[1]
        if fields[0] != 1 or not 8192 <= size <= 270336 or fields[2] > 128 or fields[3] != state + 4096:
            raise ValueError('Unsupported selector observation layout')
        data = memory.read(state, size)
        after = memory.read(state, 64)
        if before != after or data[:64] != before:
            raise ValueError('Selector observation changed during passive sampling; retry same process')
        if fields[12] > 1023:
            raise ValueError('Unbounded path diagnostic')
        path = data[64:64 + fields[12] * 2].decode('utf-16-le')
        immutable = bytearray(data)
        immutable[16:4096] = bytes(4096 - 16)
        digest = hashlib.sha256(immutable).hexdigest()
        if digest.lower() != receipt['CatalogPayloadSha256'].lower():
            raise ValueError('Native compatible path list differs from its verified installation')
        out = package / ('selector-read-' + datetime.now().strftime('%Y%m%d_%H%M%S%f'))
        out.mkdir()
        (out / 'state.bin').write_bytes(data)
        report = {
            'Status': 'READ_ONLY_SELECTOR_OBSERVATION_NOT_AUTOMATIC_UI_ACCEPTANCE',
            'Pid': pid, 'Mode': installed['Mode'], 'Calls': calls,
            'ConfiguredPaths': installed['XmlPaths'], 'NativeCompatiblePaths': fields[2],
            'EnumerationCalls': fields[4], 'LastInputCount': fields[5],
            'Kept': fields[6], 'Rejected': fields[7], 'LayoutError': fields[8],
            'BorrowedListAddress': hex(fields[9]), 'LastVariantTypePointer': hex(fields[10]),
            'LastPropertyListVtable': hex(fields[11]), 'LastInspectedPath': path,
            'LastVariantPointer': hex(fields[13]), 'LastStringVtable': hex(fields[14]),
            'PathResolutionStage': fields[15],
            'ClassicLoadedModules': classic_modules,
            'CatalogPayloadSha256': digest, 'NativeWrites': 0, 'NativeCalls': 0,
            'Limit': 'Stable diagnostic snapshot and pinned whitelist only; no completion seal. Combine with returned New Game/selection UI before accepting filtering; borrowed addresses are never dereferenced here.'
        }
        (out / 'RESULT.json').write_bytes(json.dumps(report, indent=2).encode('utf-8'))
        print(out)
        print(json.dumps(report, indent=2))
    finally:
        memory.close()


if __name__ == '__main__':
    main()
