import copy
import hashlib
import struct
import unittest
import manager_plan as mp


class ManagerPlanTests(unittest.TestCase):
    def fixture(self):
        teams=[];heads=[];records={}
        for i,(uid,team) in enumerate(((1000,602),(2000,654),(3000,1139),(4000,1736))):
            index=10+i;raw=bytearray(220);struct.pack_into('<i',raw,50,5+i);raw[54]=16
            struct.pack_into('<HH',raw,55,0,2006);raw[77]=1
            struct.pack_into('<i',raw,104,index);struct.pack_into('<i',raw,113,300)
            struct.pack_into('<HH',raw,117,180,2010)
            start=1000+i*300;con=start+78
            heads.append(dict(Uid=uid,PersonIndex=index,PersonType=1,OwnerTeamIndex=5+i,Role=16,ContractBytes=65,
                              RecordStart=start,RecordFooter=start+212,OwnerOffset=start+50,RecordSha256=hashlib.sha256(raw).hexdigest(),
                              Profile=dict(Record=dict(ContractOffset=con,WeeklyWage=300),CurrentAbility=80,PotentialAbility=100,Attributes={'Decisions':12})))
            teams.append(dict(TeamUid=team,TeamIndex=5+i,ManagerPersonIndex=index,Staff=[]));records[uid]=bytes(raw)
        confidence=dict(Rows=[dict(PersonIndex=11,Ordinal=0,Offset=100,RawHex='test-preserved-row')])
        report=dict(Teams=teams,Heads=heads,Confidence=confidence)
        action=dict(action_id='manager-a',uid=1000,expected_owner_uid=602,target_uid=654,expected_target_manager_uid=2000,
                    expected_weekly_wage_raw=300,expected_joined_date_fm='2006-01-01',expected_end_date_fm='2010-06-30',
                    weekly_wage_raw=400,joined_date_fm='2007-07-01',end_date_fm='2011-06-30',displaced_action='RELEASE_CONTRACT')
        return report,records,action

    def test_explicit_move_and_displaced_confidence_plan_no_creation(self):
        report,records,a=self.fixture();before=copy.deepcopy(report);raw=records.copy()
        plan=mp.draft(report,records,[a]);m=plan['moves'][0]
        self.assertEqual((m['origin_head_after'],m['target_head_after']),(-1,10))
        self.assertEqual(m['displaced_before']['uid'],2000)
        self.assertEqual(len(m['confidence_rows_to_remove']),1)
        self.assertEqual(m['expected_after']['weekly_wage_raw'],400)
        self.assertFalse(plan['native_write_ready']);self.assertEqual(report,before);self.assertEqual(records,raw)

    def test_prestate_and_unsupported_profile_refused(self):
        report,records,a=self.fixture()
        for key,value in (('expected_target_manager_uid',3000),('expected_weekly_wage_raw',301),('expected_joined_date_fm','2007-01-01')):
            bad=dict(a,**{key:value})
            with self.assertRaises(ValueError):mp.draft(report,records,[bad])
        for key,value in (('PersonType',2),('Role',20),('ContractBytes',0),('OwnerTeamIndex',9)):
            bad=copy.deepcopy(report);bad['Heads'][0][key]=value
            with self.assertRaises(ValueError):mp.draft(bad,records,[a])

    def test_uid_dates_wages_and_decision_schema_refuse(self):
        _,_,a=self.fixture()
        for k,v in (('uid',True),('end_date_fm','2000-01-01'),('joined_date_fm','2007-7-1'),('weekly_wage_raw',-1),('displaced_action','AUTO')):
            with self.assertRaises(ValueError):mp.validate([dict(a,**{k:v})])
        bad=a.copy();bad.pop('expected_end_date_fm')
        with self.assertRaises(ValueError):mp.validate([bad])

    def test_person_namespace_and_team_composition_refuse(self):
        report,records,a=self.fixture()
        for uid in (1000,2000):
            with self.assertRaises(ValueError):mp.draft(report,records,[a],[uid])
        b=dict(a,action_id='b',uid=3000,expected_owner_uid=1139,target_uid=1736,expected_target_manager_uid=4000)
        self.assertEqual(len(mp.draft(report,records,[a,b])['moves']),2)
        b['expected_owner_uid']=654
        with self.assertRaises(ValueError):mp.draft(report,records,[a,b])
        b=dict(a,action_id='b',uid=2000,expected_owner_uid=654,target_uid=1736,expected_target_manager_uid=4000)
        with self.assertRaises(ValueError):mp.validate([a,b])


if __name__=='__main__':unittest.main()
