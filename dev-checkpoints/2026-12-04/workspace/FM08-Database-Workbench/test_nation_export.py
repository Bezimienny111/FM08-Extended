from pathlib import Path
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import domestic_refs
import nation_export


class NationReferenceTests(unittest.TestCase):
    def verify(self,rows,body):
        readers=SimpleNamespace(language_tables=lambda data:({'nation':[{'uid':765,'names':['England']},{'uid':776,'names':['Italy']}]},0))
        with patch.object(Path,'read_bytes',return_value=b'archive'),patch.object(nation_export.audit,'language_blocks',return_value=iter([(8,b'data')])),patch.object(nation_export.audit,'load_pure',return_value=readers),patch.object(nation_export.audit,'native_body',return_value=body):
            return nation_export.verify_rows(rows,Path('unused-source'))

    def rows(self):return [dict(Index=i,Uid=uid,Name=name,ClientFooterOffset=i*8,ServerFooterOffset=i*8) for i,uid,name in [(0,765,'England'),(1,776,'Italy')]]

    def test_uid_and_index_use_raw_footers_not_label_order(self):
        body=struct.pack('<iiii',0,765,1,776)
        self.assertEqual(self.verify(self.rows(),body)[1]['EnglishNames'],['Italy'])
        for bad in (struct.pack('<iiii',0,776,1,765),body[:-1]):
            with self.assertRaises(ValueError):self.verify(self.rows(),bad)

    def test_duplicate_or_incomplete_nation_is_refused(self):
        rows=self.rows();body=struct.pack('<iiii',0,765,1,776)
        for bad in (rows[:1],[rows[0],rows[0]],list(reversed(rows))):
            with self.assertRaises(ValueError):self.verify(bad,body)

    def test_comp_country_is_local_index_not_uid(self):
        raw=bytearray(54);struct.pack_into('<i',raw,24,150)
        self.assertEqual(domestic_refs.comp_country(raw,{150:dict(Uid=776)}),776)
        with self.assertRaises(ValueError):domestic_refs.comp_country(raw,{776:dict(Uid=776)})
        struct.pack_into('<i',raw,24,-1);self.assertIsNone(domestic_refs.comp_country(raw,{}))
        with self.assertRaises(ValueError):domestic_refs.comp_country(raw[:-1],{})


if __name__=='__main__':unittest.main()
