import struct,unittest
from datetime import date
from pathlib import Path
from reputation_ranking_round_read import qualifying_header

class SeasonReadbackTests(unittest.TestCase):
    def test_retained_graph_across_new_calendar_year(self):
        graph=(Path(__file__).parent/'runs/reputation-diagnostic-replay-sep04-20261202-a/native/qualifying.bin').read_bytes()
        self.assertEqual(qualifying_header(graph,date(2007,9,4))[2],2007)
        self.assertEqual(qualifying_header(graph,date(2008,5,23))[2],2007)
        with self.assertRaisesRegex(ValueError,'season/header'):qualifying_header(graph,date(2009,5,23))
        with self.assertRaisesRegex(ValueError,'season/header'):qualifying_header(graph,date(2006,9,4))

    def test_wrong_abi_and_size(self):
        graph=bytearray(25964);struct.pack_into('<3i',graph,0,2,25964,2007)
        for offset,value in ((0,1),(4,25963)):
            bad=bytearray(graph);struct.pack_into('<i',bad,offset,value)
            with self.assertRaisesRegex(ValueError,'season/header'):qualifying_header(bad,date(2008,5,23))
        with self.assertRaisesRegex(ValueError,'season/header'):qualifying_header(graph[:10],date(2008,5,23))

if __name__=='__main__':unittest.main()
