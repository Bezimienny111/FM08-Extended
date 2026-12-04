import struct
import unittest
import relation_snapshot as rs


class RawOwnerTests(unittest.TestCase):
    def fixture(self):
        data=bytearray(320)
        def put(at,value):struct.pack_into('<i',data,at,value)
        put(16,17);data[20]=2;put(280,17);put(284,123)
        put(180,565);put(234,17);put(239,439);put(243,5880)
        row=dict(OwnerFieldOffset='180',ContractPayloadOffset='208',PersonStartOffset='16',PersonFooterOffset='280',
                 PersonIndex='17',PersonUID='123',OwnerTeamIndex='565',OwnerFamilyReference='439',WeeklyWageRaw='5880')
        return data,row

    def test_raw_owner_and_distinct_family(self):
        data,row=self.fixture();self.assertTrue(rs.verify_raw_owner(data,row))
        row['OwnerTeamIndex']='439'
        with self.assertRaises(ValueError):rs.verify_raw_owner(data,row)

    def test_wrong_person_and_bounds(self):
        data,row=self.fixture();row['PersonIndex']='18'
        with self.assertRaises(ValueError):rs.verify_raw_owner(data,row)
        row['PersonFooterOffset']='500'
        with self.assertRaises(ValueError):rs.verify_raw_owner(data,row)


if __name__=='__main__':unittest.main()
