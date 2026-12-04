import copy
import unittest
import movement_compound as mc
import batch_plan as bp
import test_loan_fixture as loans

class CompoundMovementTests(unittest.TestCase):
    def action(self):
        a=loans.LoanPreflightTests().action();a.update(owner_target_uid=915,effective_date_fm='2007-07-01');return a
    def test_transfer_then_explicit_loan_and_sale_loan_back(self):
        p=loans.LoanPreflightTests().preview();a=self.action();before=copy.deepcopy(p)
        self.assertEqual(mc.preflight(p,a)['owner_uid'],915);self.assertEqual(p,before)
        a['target_uid']=654;self.assertEqual(mc.preflight(p,a)['playing_uid'],654)
    def test_new_owner_and_borrower_must_differ(self):
        a=self.action();a['target_uid']=915
        with self.assertRaises(ValueError):mc.preflight(loans.LoanPreflightTests().preview(),a)
    def test_chronology_expiry_and_no_implicit_fields(self):
        for key,value in [('start_date_fm','2007-06-30'),('end_date_fm','2011-01-01'),('can_recall',None),('effective_date_fm','20070701')]:
            a=self.action();a[key]=value
            with self.assertRaises(ValueError):mc.preflight(loans.LoanPreflightTests().preview(),a)
        a=self.action();a.pop('fee_to_buy_raw')
        with self.assertRaises(ValueError):mc.preflight(loans.LoanPreflightTests().preview(),a)
    def test_same_new_loan_uid_cannot_be_allocated_twice_in_one_package(self):
        a=dict(self.action(),operation='transfer-loan',depends_on=[])
        b=dict(loans.LoanPreflightTests().action(),operation='loan',depends_on=[],action_id='other-loan',uid=456)
        with self.assertRaises(ValueError):bp.ordered_actions([a,b])

    def test_baseline_loan_future_retirement_and_wrong_owner_refuse(self):
        for field in ['all_loans','future_transfers','retirement','review_reasons']:
            p=loans.LoanPreflightTests().preview();p[field]=[{'unresolved':True}]
            with self.assertRaises(ValueError):mc.preflight(p,self.action())
        a=self.action();a['expected_owner_uid']=602
        with self.assertRaises(ValueError):mc.preflight(loans.LoanPreflightTests().preview(),a)



class BaselineLoanMovementTests(unittest.TestCase):
    def fixture(self,operation='loan-return-transfer'):
        p=loans.LoanPreflightTests().preview()
        p['all_loans']=[dict(LoanRecordIndex='2',LoanRecordUID='-1',StartDateFM='2007-01-01')]
        p['active_loans']=p['all_loans'].copy()
        a=dict(action_id='explicit-baseline-loan',uid=123,expected_owner_uid=654,expected_loan_record_index=2,
               expected_loan_uid=-1,return_date_fm='2007-07-01',effective_date_fm='2007-07-15')
        if operation=='loan-return-transfer':a['target_uid']=915
        return p,a

    def test_return_transfer_preserves_source_and_existing_contract(self):
        p,a=self.fixture();original=copy.deepcopy(p)
        r=mc.preflight_return(p,a,'loan-return-transfer')
        self.assertEqual((r['owner_uid'],r['playing_uid']),(915,915));self.assertEqual(p,original)
        self.assertEqual(r['contract_terms'],'PRESERVE_EXISTING_SOURCE_CONTRACT')

    def test_return_release_is_active_free_state_not_retirement(self):
        p,a=self.fixture('loan-return-release');original=copy.deepcopy(p)
        r=mc.preflight_return(p,a,'loan-return-release')
        self.assertEqual(r['owner_uid'],-1);self.assertFalse(r['new_person']);self.assertEqual(p,original)
        projected=bp.projected_after(p,dict(a,operation='loan-return-release'))
        self.assertEqual(projected['employment'],'FREE_ACTIVE');self.assertEqual(projected['loan_change'],'REMOVE_EXACT_BASELINE_ROW')

    def test_wrong_loan_row_uid_multiple_loans_and_unverified_source_refuse(self):
        p,a=self.fixture()
        for key,value in (('expected_loan_record_index',3),('expected_loan_uid',123456),('expected_owner_uid',602)):
            with self.assertRaises(ValueError):mc.preflight_return(p,dict(a,**{key:value}),'loan-return-transfer')
        for field in ('review_reasons','retirement','future_transfers'):
            p,a=self.fixture();p[field]=[{'unresolved':True}]
            with self.assertRaises(ValueError):mc.preflight_return(p,a,'loan-return-transfer')
        p,a=self.fixture();p['all_loans']*=2
        with self.assertRaises(ValueError):mc.preflight_return(p,a,'loan-return-transfer')

    def test_date_order_start_expiry_and_explicit_schema_refuse(self):
        for key,value in (('return_date_fm','2007-07-16'),('return_date_fm','2006-12-31'),('effective_date_fm','2011-07-01'),('return_date_fm','20070701'),('expected_loan_record_index',True),('target_uid',654)):
            p,a=self.fixture()
            with self.assertRaises(ValueError):mc.preflight_return(p,dict(a,**{key:value}),'loan-return-transfer')
        p,a=self.fixture();a.pop('return_date_fm')
        with self.assertRaises(ValueError):mc.preflight_return(p,a,'loan-return-transfer')

    def test_return_release_does_not_require_unexpired_contract_but_still_dates(self):
        p,a=self.fixture('loan-return-release');p['ownership']['ContractEndDateFM']='2007-06-30'
        self.assertEqual(mc.preflight_return(p,a,'loan-return-release')['owner_uid'],-1)
        a['return_date_fm']='2007-08-01'
        with self.assertRaises(ValueError):mc.preflight_return(p,a,'loan-return-release')

    def test_same_uid_cannot_be_represented_as_two_independent_operations(self):
        p,a=self.fixture();action=dict(a,operation='loan-return-transfer',depends_on=[])
        ordinary=dict(action,operation='release',action_id='conflicting-release')
        with self.assertRaises(ValueError):bp.ordered_actions([action,ordinary])


class ReturnTransferLoanTests(unittest.TestCase):
    def fixture(self):
        p,a=BaselineLoanMovementTests().fixture()
        a['owner_target_uid']=a.pop('target_uid')
        a.update(target_uid=654,loan_record_uid=1860010901,start_date_fm='2007-08-01',end_date_fm='2008-06-30',
                 can_recall=True,squad_number=21,wage_contribution=50,fee_to_buy_raw=-1)
        return p,a

    def test_return_transfer_new_loan_preserves_baseline_and_contract(self):
        p,a=self.fixture();original=copy.deepcopy(p)
        result=mc.preflight_return_transfer_loan(p,a)
        self.assertEqual((result['owner_uid'],result['playing_uid']),(915,654));self.assertEqual(p,original)
        after=bp.projected_after(p,dict(a,operation='loan-return-transfer-loan'))
        self.assertEqual((after['contract_owner_uid'],after['playing_club_uid']),(915,654))
        self.assertEqual(after['loan_change'],'REMOVE_EXACT_BASELINE_ROW_AND_ADD_NEW_EXPLICIT_TERMS')

    def test_all_dates_old_identity_expiry_and_explicit_new_terms(self):
        for key,value in (('return_date_fm','2007-07-16'),('start_date_fm','2007-07-14'),
                          ('end_date_fm','2011-06-30'),('expected_loan_uid',999),
                          ('expected_loan_record_index',True),('target_uid',915),('can_recall',None)):
            p,a=self.fixture()
            with self.assertRaises(ValueError):mc.preflight_return_transfer_loan(p,dict(a,**{key:value}))
        p,a=self.fixture();a.pop('end_date_fm')
        with self.assertRaises(ValueError):mc.preflight_return_transfer_loan(p,a)
        p,a=self.fixture();p['all_loans']*=2
        with self.assertRaises(ValueError):mc.preflight_return_transfer_loan(p,a)

    def test_new_record_uid_shared_pool_and_two_actions_same_person_refuse(self):
        p,a=self.fixture();action=dict(a,operation='loan-return-transfer-loan',depends_on=[])
        other=dict(loans.LoanPreflightTests().action(),operation='loan',depends_on=[],uid=456,action_id='other',loan_record_uid=a['loan_record_uid'])
        with self.assertRaisesRegex(ValueError,'loan record UID'):bp.ordered_actions([action,other])
        other=dict(action,action_id='second-edit')
        with self.assertRaisesRegex(ValueError,'chronological'):bp.ordered_actions([action,other])

if __name__=='__main__':unittest.main()
