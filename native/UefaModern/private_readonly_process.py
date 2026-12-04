"""Pinned private FM module reads only; no injection, calls, suspend or writes."""
import ctypes as c
from ctypes import wintypes as w
import hashlib
from pathlib import Path
import pefile
from read_annual_inputs import Reader


class ModuleEntry(c.Structure):
    _fields_ = [("size", w.DWORD), ("id", w.DWORD), ("pid", w.DWORD),
                ("global_use", w.DWORD), ("process_use", w.DWORD),
                ("base", c.POINTER(c.c_byte)), ("bytes", w.DWORD),
                ("handle", w.HMODULE), ("name", w.WCHAR * 256), ("path", w.WCHAR * 260)]


class PrivateReadOnly(Reader):
    def __init__(self, pid, module_path, module_sha256):
        self.reads = self.bytes_read = 0
        super().__init__(pid)
        try:
            module = Path(module_path).resolve()
            if hashlib.sha256(module.read_bytes()).hexdigest() != module_sha256.lower():
                raise ValueError("Module source digest mismatch")
            k = self.k
            k.CreateToolhelp32Snapshot.argtypes = [w.DWORD, w.DWORD]
            k.CreateToolhelp32Snapshot.restype = w.HANDLE
            k.Module32FirstW.argtypes = [w.HANDLE, c.POINTER(ModuleEntry)]
            k.Module32NextW.argtypes = [w.HANDLE, c.POINTER(ModuleEntry)]
            snapshot = k.CreateToolhelp32Snapshot(0x18, pid)
            if snapshot in (None, c.c_void_p(-1).value):
                raise c.WinError(c.get_last_error())
            self.base = None
            try:
                row = ModuleEntry()
                row.size = c.sizeof(row)
                more = k.Module32FirstW(snapshot, c.byref(row))
                while more:
                    if Path(row.path).resolve() == module:
                        self.base = c.cast(row.base, c.c_void_p).value
                        break
                    more = k.Module32NextW(snapshot, c.byref(row))
            finally:
                k.CloseHandle(snapshot)
            if self.base is None:
                raise ValueError("Pinned module is not loaded in selected process")
            image = pefile.PE(str(module))
            self.exports = {x.name.decode(): self.base + x.address
                            for x in image.DIRECTORY_ENTRY_EXPORT.symbols if x.name}
            if self.read(self.base, 2) != b"MZ":
                raise ValueError("Loaded module header mismatch")
        except Exception:
            self.close()
            raise

    def read(self, address, size):
        data = super().read(address, size)
        self.reads += 1
        self.bytes_read += len(data)
        return data

    def large(self, address, size):
        if not 1 <= size <= 16_000_000:
            raise ValueError("Bounded private snapshot required")
        return b"".join(self.read(address + offset, min(3_000_000, size - offset))
                        for offset in range(0, size, 3_000_000))
