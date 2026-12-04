from io import BytesIO
import unittest
from unittest.mock import patch
import manager_delta as md
import verify_release_fixture as vr


class ManagerDeltaTests(unittest.TestCase):
    def check(self,old,new,edits):
        class MemoryStream:
            def __init__(self,key):self.stream=BytesIO(old if key=='source' else new)
            def read(self,n):return self.stream.read(n)
            def close(self):self.stream.close()
        with patch.object(md,'NativeStream',MemoryStream):return md.replace_exact('source','fixture',edits)

    def test_variable_contract_removal_and_later_source_offsets(self):
        self.assertEqual(self.check(b'AAcontractBBwageCC',b'AABBpayCC',[(2,8,b''),(12,4,b'pay')]),2)

    def test_unknown_byte_and_unplanned_suffix_refused(self):
        for output in (b'ZABBpayCC',b'AABBpayCX',b'AABBpayCCextra',b'AABBoopsCC'):
            with self.assertRaises(ValueError):self.check(b'AAcontractBBwageCC',output,[(2,8,b''),(12,4,b'pay')])

    def test_composed_variable_person_and_later_player_field(self):
        class MemoryStream:
            def __init__(self,key):self.stream=BytesIO(b'AAmanagerBBcaCC' if key=='source' else b'AAfreeBBpaCC')
            def read(self,n):return self.stream.read(n)
            def close(self):self.stream.close()
        with patch.object(vr,'NativeStream',MemoryStream):
            self.assertEqual(vr.verify_people('source','fixture',[],[(11,b'pa')],[(2,7,b'free')]),3)

    def test_composed_replacement_rejects_unknown_bytes_and_overlap(self):
        for output,edits in [(b'ZAfreeBBpaCC',[(2,7,b'free')]),(b'AAfreeBBpaCX',[(2,7,b'free')]),
                             (b'AAfreeBBpaCC',[(2,7,b'free'),(8,2,b'XX')])]:
            class MemoryStream:
                def __init__(self,key):self.stream=BytesIO(b'AAmanagerBBcaCC' if key=='source' else output)
                def read(self,n):return self.stream.read(n)
                def close(self):self.stream.close()
            with patch.object(vr,'NativeStream',MemoryStream):
                with self.assertRaises(ValueError):vr.verify_people('source','fixture',[],[(11,b'pa')],edits)

    def test_overlap_truncation_and_oversized_source_refused(self):
        for old,new,edits in ((b'abc',b'abc',[(1,2,b'bc'),(2,1,b'c')]),(b'ab',b'ab',[(1,3,b'b')]),(b'ab',b'ab',[(3,0,b'')])):
            with self.assertRaises(ValueError):self.check(old,new,edits)


if __name__=='__main__':unittest.main()
