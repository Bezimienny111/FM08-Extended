import struct,unittest
import reputation_refusal_read as r

class RefusalDecode(unittest.TestCase):
    def fixture(self):
        b=bytearray(r.BYTES);struct.pack_into('<12I',b,0,1,r.BYTES,1,1,0,0,0,0,0,1,0,0)
        struct.pack_into('<20I',b,r.HEADER,1,3,33,1,131530998,8,0xc5ea7b,0x10000,0x15a9e0c,0xffffffff,7,8,*range(8))
        return b
    def test_negative_uid_is_diagnostic_not_admitted(self):
        v=r.decode(self.fixture(),[11,22,33,44,55]);self.assertEqual(v['Rows'][0]['RawUidSigned'],-1);self.assertTrue(v['CompleteRefusalRetention'])
    def test_malformed_refused(self):
        for offset,value in [(0,2),(4,1),(16,1),(36,0),(r.HEADER,2),(r.HEADER+8,44),(r.HEADER+44,9)]:
            b=self.fixture();struct.pack_into('<I',b,offset,value)
            with self.subTest(offset=offset),self.assertRaises(ValueError):r.decode(b,[11,22,33,44,55])
    def test_missing_bytes_and_sites_refused(self):
        with self.assertRaises(ValueError):r.decode(self.fixture()[:-1],[11,22,33,44,55])
        with self.assertRaises(ValueError):r.decode(self.fixture(),[11]*5)

if __name__=='__main__':unittest.main()
