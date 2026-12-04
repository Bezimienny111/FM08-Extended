import copy
import hashlib
from pathlib import Path
import struct
import unittest
from unittest.mock import patch
import manager_snapshot as ms


class ManagerSnapshotTests(unittest.TestCase):
    def test_uid_and_range_boundaries(self):
        ms.validate([602,1139]);self.assertEqual(ms.merged([(3,6),(0,4),(10,11),(3,6)]),[(0,6),(10,11)])
        for values in ([],[True],[602,602],[0],['602']):
            with self.assertRaises(ValueError):ms.validate(values)
        with self.assertRaises(ValueError):ms.merged([(4,3)])

    def fixture(self):
        p=bytearray(1200);s=bytearray(240);struct.pack_into('<i',p,0,100)
        struct.pack_into('<i',p,20,10);p[24]=1;struct.pack_into('<2h',p,31,85,100)
        struct.pack_into('<iBHH',p,50,5,16,0,2007);struct.pack_into('<2i',p,90,10,1000);p[1100]=15
        s[100]=10;struct.pack_into('<i',s,123,10);s[150]=1;struct.pack_into('<i',s,151,12);struct.pack_into('<2i',s,190,5,602)
        record=dict(Id=1000,PersonIndex=10,PersonOffset=20,RecordLength=78,OwnerOffset=50,ClubIndex=5,ClubRoleRaw=16,ContractBytes=0)
        head=dict(Uid=1000,PersonIndex=10,PersonType=1,RecordStart=20,RecordFooter=90,OwnerOffset=50,OwnerTeamIndex=5,Role=16,ContractBytes=0,RecordSha256=hashlib.sha256(p[20:98]).hexdigest(),JoinedDateFM='2007-01-01',AttributeOffsets={'Man Management':1100},Profile=dict(Record=record,CurrentAbility=85,PotentialAbility=100,Attributes={'Man Management':15}))
        team=dict(TeamUid=602,TeamIndex=5,RecordStart=100,RecordFooter=190,ManagerOffset=123,ManagerPersonIndex=10,StaffOffset=150,Staff=[12])
        struct.pack_into('<i',s,200,1);struct.pack_into('<i',s,205,10);struct.pack_into('<2i',s,213,0,-1)
        confidence=dict(Header=200,Count=1,End=221,Sha256=hashlib.sha256(s[200:221]).hexdigest(),Rows=[dict(Offset=204,PersonIndex=10,Ordinal=0,RawHex=s[204:221].hex())])
        report=dict(Status='READ_ONLY_SCOPED_MANAGER_FRAMES_AND_SUPPORTED_PROFILES',Teams=[team],Heads=[head],PersonHeaderCount=100,Confidence=confidence)
        def reads(path,ranges):
            data=p if Path(path).name=='people_db.dat' else s
            return iter((at,bytes(data[at:end])) for at,end in ranges)
        return report,reads

    def test_independent_head_profile_and_attribute_bytes(self):
        report,reads=self.fixture()
        with patch.object(ms.ns,'read_ranges',side_effect=reads):r=ms.verify(Path('unused'),report,[602])
        self.assertEqual((r['heads'],r['supported_type1_profiles'],r['attributes_checked'],r['assignment_reviews']),(1,1,1,[]))

    def test_stale_slot_person_uid_and_attribute_rejected(self):
        report,reads=self.fixture()
        for kind in ('slot','uid','attribute','count'):
            bad=copy.deepcopy(report)
            if kind=='slot':bad['Teams'][0]['ManagerPersonIndex']=11
            elif kind=='uid':bad['Heads'][0]['Uid']=999
            elif kind=='count':bad['PersonHeaderCount']=99
            else:bad['Heads'][0]['Profile']['Attributes']['Man Management']=16
            with patch.object(ms.ns,'read_ranges',side_effect=reads):
                with self.assertRaises(ValueError):ms.verify(Path('unused'),bad,[602])

    def test_confidence_raw_bytes_and_identity_rejected(self):
        report,reads=self.fixture()
        for field,value in (('PersonIndex',11),('Ordinal',1),('Offset',205),('RawHex','00'*17)):
            bad=copy.deepcopy(report);bad['Confidence']['Rows'][0][field]=value
            with patch.object(ms.ns,'read_ranges',side_effect=reads):
                with self.assertRaises(ValueError):ms.verify(Path('unused'),bad,[602])


if __name__=='__main__':unittest.main()
