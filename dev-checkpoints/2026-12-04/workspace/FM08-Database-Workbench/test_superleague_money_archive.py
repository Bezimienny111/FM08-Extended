import copy
from pathlib import Path
import unittest
import superleague_money_archive as archive
import workbench as wb


class ArchiveTests(unittest.TestCase):
    def setUp(self):
        run=wb.HERE/'runs/superleague-money-ledger-x86-20261130-a'
        self.partial=(run/'partial-year.bin').read_bytes();self.complete=(run/'complete-year.bin').read_bytes()
        self.world='01'+'00'*31;self.policy='02'+'00'*31;self.schedule='03'+'00'*31
        self.native=archive.native_pin(run/'partial-native-banks.bin')

    def data(self,years=None):return archive.envelope(self.native,years or [self.partial],self.world,self.policy,self.schedule)

    def test_independent_native_block_readback_partial_and_complete(self):
        for raw,count,total in [(self.partial,2,17734168),(self.complete,260,2917700000)]:
            row=archive.decode_year(raw,self.world,self.policy,self.schedule)
            self.assertEqual(row['returned_credits'],count);self.assertEqual(row['paid_gbp'],total)

    def test_roundtrip_is_exact_and_different_native_snapshot_refused(self):
        import json
        d=json.loads(json.dumps(self.data()))
        self.assertEqual(archive.validate(d,self.native,self.world,self.policy,self.schedule)[0]['returned_credits'],2)
        with self.assertRaises(ValueError):archive.validate(d,dict(self.native,sha256='f'*64),self.world,self.policy,self.schedule)

    def test_changed_quote_checksum_and_wrong_world_refused(self):
        d=self.data();d['years'][0]['sha256']='0'*64
        with self.assertRaises(ValueError):archive.validate(d,self.native,self.world,self.policy,self.schedule)
        with self.assertRaises(ValueError):archive.decode_year(self.partial,'04'+'00'*31,self.policy,self.schedule)

    def test_duplicate_history_and_incomplete_prior_year_refused(self):
        with self.assertRaises(ValueError):self.data([self.partial,self.partial])
        import struct
        second=bytearray(self.partial);struct.pack_into('<I',second,12,2008);struct.pack_into('<I',second,204,20080701)
        with self.assertRaises(ValueError):self.data([self.partial,bytes(second)])

    def test_complete_prior_season_retained_with_next_partial_season(self):
        import struct
        second=bytearray(self.partial);struct.pack_into('<I',second,12,2008);struct.pack_into('<I',second,204,20080701)
        d=self.data([self.complete,bytes(second)])
        result=archive.validate(d,self.native,self.world,self.policy,self.schedule)
        self.assertEqual([r['season'] for r in result],[2007,2008])
        self.assertEqual(d['returned_credits'],262)

    def test_resealed_invalid_amount_unfrozen_payload_or_counter_refused(self):
        import struct
        for offset,value in [(676,1),(200,20),(204,20070702),(204+4,20070801)]:
            raw=bytearray(self.partial);struct.pack_into('<I',raw,offset,value)
            with self.assertRaises(ValueError):archive.decode_year(bytes(raw),self.world,self.policy,self.schedule)
        d=copy.deepcopy(self.data());d['save_barrier_integrated']=True
        with self.assertRaises(ValueError):archive.validate(d,self.native,self.world,self.policy,self.schedule)


if __name__=='__main__':unittest.main()
