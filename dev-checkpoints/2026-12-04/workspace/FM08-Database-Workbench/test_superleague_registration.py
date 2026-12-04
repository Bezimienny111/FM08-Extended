"""Exact executable/operand refusal checks;no game,output directory or PE rewrite."""
import hashlib
from pathlib import Path
import unittest
from unittest.mock import patch
import pefile
import superleague_registration as sr


class NativeRegistrationEdges(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw=(sr.wb.ROOT/'fm.exe').read_bytes()
        cls.pe=pefile.PE(data=cls.raw)

    def test_exact_original_edges(self):
        self.assertEqual(sr.native_edges(self.raw),(sr.DISPATCH,sr.CALLER))

    def test_actual_laa_header_only_candidate_is_not_admitted(self):
        raw=bytearray(self.raw);at=self.pe.DOS_HEADER.e_lfanew+22;raw[at]|=0x20
        with self.assertRaisesRegex(ValueError,'Exact original'):
            sr.native_edges(bytes(raw))

    def test_empty_or_foreign_exe(self):
        for raw in (b'',b'MZ'+b'\0'*256):
            with self.subTest(size=len(raw)),self.assertRaisesRegex(ValueError,'Exact original'):
                sr.native_edges(raw)

    def test_independent_operand_and_abi_guards(self):
        # Deliberately admit each owned in-memory mutation ONLY to reach the next guard.
        # Production GAME constant and all on-disk executable bytes remain unchanged.
        cases=[(0xd64281,'dispatcher'),(0x15f4bc8,'suffix'),(0xd631bd,'cleanup'),
               (0xd631d1,'cleanup'),(0xda17dd,'caller'),(0xda1837,'frame/cleanup'),
               (0xda1305,'frame/cleanup')]
        for va,message in cases:
            raw=bytearray(self.raw);raw[self.pe.get_offset_from_rva(va-0x400000)]^=1;raw=bytes(raw)
            with self.subTest(va=hex(va)),patch.object(sr,'GAME',hashlib.sha256(raw).hexdigest()),self.assertRaisesRegex(ValueError,message):
                sr.native_edges(raw)

    def test_refuse_existing_output_before_any_read(self):
        with self.assertRaisesRegex(ValueError,'New owned'):
            sr.prepare(Path('missing-exe'),sr.wb.HERE/'runs')

    def test_refuse_outside_owned_runs_before_any_read(self):
        with self.assertRaisesRegex(ValueError,'New owned'):
            sr.prepare(Path('missing-exe'),sr.wb.ROOT/'unadmitted-registration-output')


if __name__=='__main__':unittest.main()
