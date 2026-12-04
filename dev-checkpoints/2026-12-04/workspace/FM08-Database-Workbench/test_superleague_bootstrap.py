"""Original bootstrap caller and output-boundary refusals; no FM process access."""
import hashlib
from pathlib import Path
import unittest
from unittest.mock import patch
import pefile
import superleague_bootstrap as sb


class BootstrapEdges(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw=(sb.wb.ROOT/'fm.exe').read_bytes()
        cls.pe=pefile.PE(data=cls.raw)

    def test_exact_original_callers(self):
        self.assertEqual(sb.native_edges(self.raw),(sb.NEW,sb.LOAD,sb.registration.CALLER))

    def test_foreign_or_empty_image(self):
        for raw in (b'',b'MZ'+b'\0'*256):
            with self.subTest(size=len(raw)),self.assertRaisesRegex(ValueError,'Exact original'):
                sb.native_edges(raw)

    def test_laa_header_change_is_not_normalized(self):
        raw=bytearray(self.raw);raw[self.pe.DOS_HEADER.e_lfanew+22]|=0x20
        with self.assertRaisesRegex(ValueError,'Exact original'):
            sb.native_edges(bytes(raw))

    def test_callers_provenance_and_early_exit_independent_guards(self):
        # Admit ONLY an in-memory owned mutation to exercise the subsequent guard.
        for va,message in ((0x46ddf1,'new bootstrap'),(0xda19b4,'archive-load'),
                           (0x46dbb1,'EDI zero'),(0xda185f,'this provenance'),
                           (0xda18e2,'early-exit')):
            raw=bytearray(self.raw);raw[self.pe.get_offset_from_rva(va-0x400000)]^=1;raw=bytes(raw)
            with self.subTest(va=hex(va)),patch.object(sb.registration,'GAME',hashlib.sha256(raw).hexdigest()),self.assertRaisesRegex(ValueError,message):
                sb.native_edges(raw)

    def test_existing_output_refuses_before_input_read(self):
        with self.assertRaisesRegex(ValueError,'New owned'):
            sb.prepare(Path('missing-exe'),sb.wb.HERE/'runs')

    def test_outside_output_refuses_before_input_read(self):
        with self.assertRaisesRegex(ValueError,'New owned'):
            sb.prepare(Path('missing-exe'),sb.wb.ROOT/'unadmitted-bootstrap-output')


if __name__=='__main__':unittest.main()
