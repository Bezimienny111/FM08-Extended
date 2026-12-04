import copy
import unittest
import struct
import retirement_fixture as r


class RetirementTests(unittest.TestCase):
    def action(self,owner=654):return dict(action_id='retire',uid=10,expected_owner_uid=owner,expected_retirement_date_fm=None,effective_date_fm='2007-01-01')
    def preview(self):return dict(player={'UID':'10'},ownership=dict(Status='TYPED_OWNER_ONE_CONTRACT',OwnerTeamUIDVerified='654'),roster_memberships=[dict(TeamUID='654')],retirement=[],all_loans=[{'fixture':'selected loan to cancel'}],future_transfers=[{'fixture':'selected future to cancel'}])
    def test_owned_and_free_with_selected_ties(self):
        r.preflight(self.preview(),self.action())
        p=self.preview();p['ownership']['Status']='TYPED_FREE_PLAYER';p['roster_memberships']=[]
        r.preflight(p,self.action(-1))
    def test_ambiguous_owner_roster_and_stale_retirement_refused(self):
        for case in ('owner','roster','retirement'):
            p=self.preview()
            if case=='owner':p['ownership']['Status']='REVIEW_MULTIPLE_CONTRACTS'
            elif case=='roster':p['roster_memberships'].append(dict(TeamUID='100'))
            else:p['retirement']=[dict(RetirementDateFM='2008-01-01')]
            with self.assertRaises(ValueError):r.preflight(p,self.action())
    def test_expected_retirement_update_and_other_rows_preserved(self):
        rows=[dict(PersonUID='5',RetirementDateFM='2007-01-01'),dict(PersonUID='10',RetirementDateFM='2008-01-01')];a=self.action();a['expected_retirement_date_fm']='2008-01-01'
        out=r.expected_rows(rows,[a]);self.assertEqual(out,[rows[0],dict(PersonUID='10',RetirementDateFM='2007-01-01')]);self.assertEqual(rows[1]['RetirementDateFM'],'2008-01-01')
        with self.assertRaises(ValueError):r.expected_rows(rows,[self.action()])
    def test_boundary_schema(self):
        a=self.action()
        for bad in [dict(a,uid=True),dict(a,expected_owner_uid=0),dict(a,effective_date_fm='2200-01-01'),dict(a,expected_retirement_date_fm=True),dict(a,create_person=True)]:
            with self.assertRaises(ValueError):r.validate(bad)
    def test_complete_raw_retirement_preserves_unselected_and_appends(self):
        raw=bytearray(bytes.fromhex('2400d8076d000000ffffffff')+struct.pack('<i',1)+b'\0'+b'\0'*18)
        struct.pack_into('<iHHBii',raw,17,5,20,2008,1,0,-1);raw[-1]=7
        result=r.retirement_bytes(bytes(raw),[self.action()])
        self.assertEqual(result[17:35],bytes(raw[17:35]));self.assertEqual(len(result),len(raw)+18)
        self.assertEqual(struct.unpack_from('<iHHBii',result,35),(10,0,2007,1,1,-1))
        self.assertEqual(struct.unpack_from('<i',result,12)[0],2)
    def test_future_cancellation_preserves_raw_bytes_and_renumbers(self):
        rows=[]
        for i,person in enumerate([1,2]):
            row=bytearray(range(35));struct.pack_into('<i',row,1,person);struct.pack_into('<i',row,27,i);rows.append(bytes(row))
        old=struct.pack('<i',2)+b''.join(rows);out=r.future_bytes(old,{1});expected=bytearray(rows[1]);struct.pack_into('<i',expected,27,0)
        self.assertEqual(out,struct.pack('<i',1)+expected)
        with self.assertRaises(ValueError):r.future_bytes(old[:-1],{1})
    def test_repeated_empty_slots_preserved_but_real_duplicate_refused(self):
        raw=bytearray(bytes.fromhex('2400d8076d000000ffffffff')+struct.pack('<i',2)+b'\0'+b'\0'*36)
        for i in range(2):struct.pack_into('<iHHBii',raw,17+18*i,-1,0,2007,1,i,-1)
        result=r.retirement_bytes(bytes(raw),[self.action()]);self.assertEqual(result[17:53],bytes(raw[17:53]))
        for i in range(2):struct.pack_into('<i',raw,17+18*i,5)
        with self.assertRaisesRegex(ValueError,'Duplicate retirement'):r.retirement_bytes(bytes(raw),[self.action()])


if __name__=='__main__':unittest.main()
