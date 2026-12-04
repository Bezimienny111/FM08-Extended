import struct
import unittest
import name_snapshot as names


class NameSnapshotTests(unittest.TestCase):
    def table(self,text='Pascal',index=0):
        suffix=bytearray(17);struct.pack_into('<H',suffix,2,2);struct.pack_into('<2i',suffix,9,index,1234)
        return struct.pack('<i',1)+b'\0'+struct.pack('<i',len(text))+text.encode('utf-16-le')+suffix

    def test_independent_name_record_and_counter(self):
        row=names.decode_table(self.table())[0]
        self.assertEqual((row['text'],row['uid'],row['references']),('Pascal',1234,2))
        self.assertEqual(names.decode_table(self.table('Żółć'))[0]['text'],'Żółć')

    def test_truncated_wrong_index_and_extra_suffix_refused(self):
        for raw in [self.table()[:-1],self.table(index=1),self.table()+b'x']:
            with self.assertRaises(ValueError):names.decode_table(raw)

    def test_explicit_fields_unique_uid_and_text_bounds(self):
        names.requests_check([dict(uid=4,first_name='Pascal',common_name='')])
        for rows in [[dict(uid=True)],[dict(uid=4),dict(uid=4)],[dict(uid=4,last_name='')],
                     [dict(uid=4,first_name='a\0b')],[dict(uid=4,first_name='x'*121)],[dict(uid=4,ca=100)],
                     [dict(uid=4,common_name=' ')],[dict(uid=4,first_name='a\x85b')],[dict(uid=4,first_name='\U0001f600'*61)]]:
            with self.assertRaises(ValueError):names.requests_check(rows)


if __name__=='__main__':unittest.main()
