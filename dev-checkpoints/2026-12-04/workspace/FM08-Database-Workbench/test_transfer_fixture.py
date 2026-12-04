import copy
import unittest
import transfer_fixture as tf


class BeforeStateTests(unittest.TestCase):
    def action(self):return dict(action_id='fixture-only',uid=123,expected_owner_uid=654,target_uid=1139,effective_date_fm='2007-07-01')
    def preview(self):return dict(review_reasons=[],all_loans=[],future_transfers=[],retirement=[],roster_memberships=[dict(TeamUID='654')],ownership=dict(Status='TYPED_OWNER_ONE_CONTRACT',OwnerTeamUIDVerified='654',ContractEndDateFM='2010-06-30'))
    def test_expected_owner_and_contract(self):
        action=self.action();tf.validate_actions([action]);tf.preflight(self.preview(),action)
        action['expected_owner_uid']=842
        with self.assertRaises(ValueError):tf.preflight(self.preview(),action)
        p=self.preview();p['ownership']['ContractEndDateFM']='2006-06-30'
        with self.assertRaises(ValueError):tf.preflight(p,self.action())
    def test_preserve_loan_future_retirement(self):
        for key in ('all_loans','future_transfers','retirement','review_reasons'):
            p=self.preview();p[key]=['existing relation']
            with self.assertRaises(ValueError):tf.preflight(p,self.action())
    def test_roster_conflict(self):
        p=self.preview();p['roster_memberships'].append(dict(TeamUID='842'))
        with self.assertRaises(ValueError):tf.preflight(p,self.action())
    def test_batch_identity_and_types(self):
        a=self.action()
        with self.assertRaises(ValueError):tf.validate_actions([a,dict(a)])
        a['uid']=True
        with self.assertRaises(ValueError):tf.validate_actions([a])
        a=self.action();a['target_uid']=a['expected_owner_uid']
        with self.assertRaises(ValueError):tf.validate_actions([a])


if __name__=='__main__':unittest.main()
