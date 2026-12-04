import struct
import unittest
import zlib
import conversion_native as native
import database_inspect


class NativeTransformTests(unittest.TestCase):
    def fixture(self,extended=False,occupied=False):
        comp,rounds=native.helpers();records=[]
        for index,uid in enumerate([1301394,1301396,1301397,1301398]+([99000001] if extended else [])):
            raw=bytearray(68);raw[1]=index+1;struct.pack_into('<ii',raw,60,index,uid)
            if occupied and uid==99000001:raw[2]=99
            records.append(bytes(raw))
        stage_count=199 if extended else 185
        stage=struct.pack('<i',stage_count)+b''.join(struct.pack('<Bii',0,i,i+1) for i in range(stage_count))
        def packed(rows):return database_inspect.HEADER_802+zlib.compress(b'prefix'+struct.pack('<i',len(rows))+b''.join(rows)+b'middle'+stage+b'protected-tail')
        return {'client_db.dat':packed([comp.client_mirror_of_server_record(r) for r in records]),'server_db.dat':packed(records)}

    def test_append_inverse_and_golden_expanded_output(self):
        original=self.fixture();reference=self.fixture(True);out,proof=native.transform(original,4,reference,5)
        self.assertTrue(all(r['inverse_expanded_exact'] and r['reference_expanded_exact'] for r in proof['files'].values()))
        self.assertEqual(original,self.fixture());self.assertEqual(native.body(out['client_db.dat']),native.body(reference['client_db.dat']))
        reverse=dict(reversed(list(original.items())))
        self.assertEqual(native.transform(reverse,4,reference,5)[0],out)

    def test_exact_existing_ext_is_byte_unchanged(self):
        source=self.fixture(True);out,proof=native.transform(source,5,source,5)
        self.assertEqual(out,source);self.assertTrue(all(not r['added_conference'] and r['added_stage_aliases']==0 for r in proof['files'].values()))

    def test_occupied_uid_and_bad_boundaries_refused(self):
        with self.assertRaises(ValueError):native.transform(self.fixture(True,True),5,self.fixture(True),5)
        with self.assertRaises(ValueError):native.edits(b'012345',[(1,3,b'a'),(2,1,b'b')])
        with self.assertRaises(ValueError):native.transform(self.fixture(),5,self.fixture(True),5)


if __name__=='__main__':unittest.main()
