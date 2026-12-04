import struct
import unittest
import reputation_observer_read as r

def fixture(count=1):
    raw=bytearray(r.STATE_BYTES);struct.pack_into('<9I',raw,0,1,r.STATE_BYTES,1,1,0,count,0,0,0)
    for n in range(max(1,count-r.CAPACITY+1),count+1):
        at=r.HEADER+((n-1)%r.CAPACITY)*r.EVENT_BYTES
        struct.pack_into('<23I',raw,at,n,1,0x07d70100,7,0x7e245b,0x12345678,1800400001,0,0,0,0xffffffff,4500,5000,0xabcd1388,2,0x7e245b,0xabcd1388,*([0]*6))
    return raw

class Checks(unittest.TestCase):
    def test_exact_attempt(self):
        data=r.decode(fixture());self.assertTrue(data['complete_capture'])
        self.assertEqual(data['events'][0]['delta'],500);self.assertEqual(data['events'][0]['signed60'],-1)
    def test_empty(self):self.assertEqual(r.decode(fixture(0))['events'],[])
    def test_wrap(self):
        data=r.decode(fixture(r.CAPACITY+2));self.assertEqual(data['overwritten'],2)
        self.assertEqual(data['events'][0]['sequence'],3);self.assertFalse(data['complete_capture'])
    def test_drops(self):
        raw=fixture();struct.pack_into('<I',raw,24,1);self.assertFalse(r.decode(raw)['complete_capture'])
    def test_torn(self):
        raw=fixture();struct.pack_into('<I',raw,r.HEADER,0)
        with self.assertRaises(ValueError):r.decode(raw)
    def test_generation(self):
        raw=fixture();struct.pack_into('<I',raw,r.HEADER+4,2)
        with self.assertRaises(ValueError):r.decode(raw)
    def test_busy_or_disabled(self):
        for offset in (8,16):
            raw=fixture();struct.pack_into('<I',raw,offset,0 if offset==8 else 1)
            with self.assertRaises(ValueError):r.decode(raw)
    def test_word_scope(self):
        raw=fixture();struct.pack_into('<I',raw,r.HEADER+48,70000)
        with self.assertRaises(ValueError):r.decode(raw)
    def test_invalid_stack(self):
        raw=fixture();struct.pack_into('<I',raw,r.HEADER+56,9)
        with self.assertRaises(ValueError):r.decode(raw)
    def test_truncated(self):
        with self.assertRaises(ValueError):r.decode(fixture()[:-1])

if __name__=='__main__':unittest.main()
