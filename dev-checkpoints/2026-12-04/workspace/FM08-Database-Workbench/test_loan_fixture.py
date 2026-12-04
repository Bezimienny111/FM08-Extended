import unittest
import loan_fixture as lf


class LoanPreflightTests(unittest.TestCase):
    def preview(self):return dict(review_reasons=[],retirement=[],all_loans=[],future_transfers=[],roster_memberships=[dict(TeamUID='654')],ownership=dict(Status='TYPED_OWNER_ONE_CONTRACT',OwnerTeamUIDVerified='654',ContractEndDateFM='2010-06-30'))
    def action(self):return dict(action_id='fixture-only',uid=123,expected_owner_uid=654,target_uid=1139,loan_record_uid=1860010001,start_date_fm='2007-07-01',end_date_fm='2008-06-30',can_recall=True,squad_number=21,wage_contribution=100,fee_to_buy_raw=-1)
    def test_create_terms_and_contract(self):
        a=self.action();lf.preflight(self.preview(),a,'loan')
        a['end_date_fm']='2011-06-30'
        with self.assertRaises(ValueError):lf.preflight(self.preview(),a,'loan')
        a=self.action();a['can_recall']=None
        with self.assertRaises(ValueError):lf.preflight(self.preview(),a,'loan')
    def test_existing_or_future_overlap(self):
        p=self.preview();p['all_loans']=[dict(existing=True)]
        with self.assertRaises(ValueError):lf.preflight(p,self.action(),'loan')
        p=self.preview();p['future_transfers']=[dict(EffectiveDateFM='2008-01-01')]
        with self.assertRaises(ValueError):lf.preflight(p,self.action(),'loan')
    def test_return_identity_and_order(self):
        p=self.preview();p['all_loans']=[dict(LoanRecordIndex='2',LoanRecordUID='-1',StartDateFM='2007-07-01')]
        a=dict(action_id='return-fixture',uid=123,expected_owner_uid=654,expected_loan_record_index=2,expected_loan_uid=-1,effective_date_fm='2008-07-01')
        lf.preflight(p,a,'loan-return')
        a['expected_loan_record_index']=3
        with self.assertRaises(ValueError):lf.preflight(p,a,'loan-return')
        a['expected_loan_record_index']=2;a['effective_date_fm']='2006-07-01'
        with self.assertRaises(ValueError):lf.preflight(p,a,'loan-return')

    def test_update_keeps_record_identity(self):
        p=self.preview();p['all_loans']=[dict(LoanRecordIndex='6807',LoanRecordUID='1860010001')]
        a=self.action();a.pop('loan_record_uid');a.update(expected_loan_record_index=6807,expected_loan_uid=1860010001)
        lf.preflight(p,a,'loan-update')
        a['expected_loan_record_index']=6806
        with self.assertRaises(ValueError):lf.preflight(p,a,'loan-update')
        a['expected_loan_record_index']=6807;a['expected_loan_uid']=-1
        with self.assertRaises(ValueError):lf.preflight(p,a,'loan-update')


if __name__=='__main__':unittest.main()
