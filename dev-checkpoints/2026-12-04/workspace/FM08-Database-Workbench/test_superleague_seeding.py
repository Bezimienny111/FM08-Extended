import hashlib
import unittest
from pathlib import Path
from unittest.mock import patch
import pefile
import superleague_seeding as seeding


class OriginalSeeding(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw=(seeding.wb.ROOT/'fm.exe').read_bytes()

    def test_exact_195_byte_payload(self):
        body=seeding.native_edges(self.raw)
        self.assertEqual(len(body),195)
        self.assertEqual(hashlib.sha256(body).hexdigest(),seeding.RAW_SHA)

    def test_foreign_or_laa_not_normalized(self):
        raw=bytearray(self.raw);pe=pefile.PE(data=self.raw,fast_load=True)
        raw[pe.DOS_HEADER.e_lfanew+22]|=0x20
        for data in (b'',b'MZ'+b'\0'*256,bytes(raw)):
            with self.subTest(length=len(data)),self.assertRaisesRegex(ValueError,'Exact original'):
                seeding.native_edges(data)

    def test_independent_body_pin(self):
        raw=bytearray(self.raw);pe=pefile.PE(data=self.raw,fast_load=True)
        raw[pe.get_offset_from_rva(0xe47d30-0x400000)]^=1;raw=bytes(raw)
        with patch.object(seeding.registration,'GAME',hashlib.sha256(raw).hexdigest()),self.assertRaisesRegex(ValueError,'bodies differ'):
            seeding.native_edges(raw)

    def test_existing_output_refused_before_input(self):
        with self.assertRaisesRegex(ValueError,'New owned seeding output'):
            seeding.prepare(Path('missing'),seeding.wb.HERE/'runs')

    def test_unowned_output_refused_before_input(self):
        with self.assertRaisesRegex(ValueError,'New owned seeding output'):
            seeding.prepare(Path('missing'),seeding.wb.ROOT/'not-a-seeding-output')


if __name__=='__main__':unittest.main()
