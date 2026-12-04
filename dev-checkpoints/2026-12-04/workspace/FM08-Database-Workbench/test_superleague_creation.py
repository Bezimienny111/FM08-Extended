"""Full original EXE/body and owned-output guards; no process access or EXE writes."""
import hashlib
from pathlib import Path
import unittest
from unittest.mock import patch
import pefile
import superleague_creation as creation


class CreationPath(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw=(creation.wb.ROOT/'fm.exe').read_bytes();cls.pe=pefile.PE(data=cls.raw,fast_load=True)

    def test_exact_native_body(self):
        raw=creation.native_path(self.raw)
        self.assertEqual(len(raw),510);self.assertEqual(hashlib.sha256(raw).hexdigest(),creation.RAW_SHA)

    def test_foreign_empty_and_laa_are_not_normalized(self):
        changed=bytearray(self.raw);changed[self.pe.DOS_HEADER.e_lfanew+22]|=0x20
        for raw in (b'',b'MZ'+b'\0'*256,bytes(changed)):
            with self.subTest(length=len(raw)),self.assertRaisesRegex(ValueError,'Exact original'):
                creation.native_path(raw)

    def test_body_has_independent_exact_digest_guard(self):
        raw=bytearray(self.raw);raw[self.pe.get_offset_from_rva(0xd68cd4-0x400000)]^=1;raw=bytes(raw)
        with patch.object(creation.registration,'GAME',hashlib.sha256(raw).hexdigest()),self.assertRaisesRegex(ValueError,'body differs'):
            creation.native_path(raw)

    def test_existing_output_refused_before_input_read(self):
        with self.assertRaisesRegex(ValueError,'New owned creation-check output'):
            creation.prepare(Path('missing-game'),creation.wb.HERE/'runs')

    def test_unowned_output_refused_before_input_read(self):
        with self.assertRaisesRegex(ValueError,'New owned creation-check output'):
            creation.prepare(Path('missing-game'),creation.wb.ROOT/'unadmitted-creation-output')


if __name__=='__main__':unittest.main()
