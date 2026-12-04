import copy
import unittest
import batch_plan as bp
import movement_compound as mc
import movement_timeline as mt
import transfer_team_gate as tg
import test_loan_fixture as fixtureloans
import test_movement_timeline as fixturetimeline


class BaselineReloanTests(unittest.TestCase):
    def fixture(self):
        p=fixtureloans.LoanPreflightTests().preview();p['player']={'UID':'123'}
        p['all_loans']=[dict(LoanRecordIndex='2',LoanRecordUID='-1',StartDateFM='2007-01-01')]
        p['active_loans']=copy.deepcopy(p['all_loans'])
        a=fixtureloans.LoanPreflightTests().action()
        a.update(expected_loan_record_index=2,expected_loan_uid=-1,return_date_fm='2007-07-01',start_date_fm='2007-07-15',target_uid=915)
        return p,a

    def test_return_and_new_loan_preserve_owner_source_and_contract(self):
        p,a=self.fixture();original=copy.deepcopy(p)
        r=mc.preflight_return_loan(p,a)
        self.assertEqual((r['owner_uid'],r['playing_uid']),(654,915));self.assertEqual(p,original)
        a=dict(a,operation='loan-return-loan',depends_on=[])
        bp.preflight(p,a);after=bp.projected_after(p,a)
        self.assertEqual((after['contract_owner_uid'],after['playing_club_uid']),(654,915))
        self.assertEqual(after['employment'],'EXISTING_CONTRACT_PRESERVED')

    def test_dates_identity_and_missing_terms_refuse(self):
        for field,value in [('return_date_fm','2007-07-16'),('return_date_fm','2006-12-31'),('start_date_fm','20070715'),
                            ('end_date_fm','2011-06-30'),('expected_loan_uid',1),('expected_loan_record_index',True),
                            ('uid',124),('expected_owner_uid',True),('target_uid',654),('can_recall',None)]:
            p,a=self.fixture()
            with self.subTest(field=field,value=value),self.assertRaises(ValueError):
                mc.preflight_return_loan(p,dict(a,**{field:value}))
        p,a=self.fixture();a.pop('end_date_fm')
        with self.assertRaises(ValueError):mc.preflight_return_loan(p,a)

    def test_multiple_loans_review_retirement_and_future_overlap_refuse(self):
        for mutate in [lambda p:p['all_loans'].extend(copy.deepcopy(p['all_loans'])),
                       lambda p:p['review_reasons'].append('unknown owner'),
                       lambda p:p['retirement'].append('retired'),
                       lambda p:p['future_transfers'].append(dict(EffectiveDateFM='2007-08-01'))]:
            p,a=self.fixture();mutate(p)
            with self.assertRaises(ValueError):mc.preflight_return_loan(p,a)

    def test_distinct_new_loan_identity_even_when_same_borrower(self):
        p,a=self.fixture();p['all_loans'][0]['LoanRecordUID']=str(a['loan_record_uid'])
        a['expected_loan_uid']=a['loan_record_uid']
        with self.assertRaises(ValueError):mc.preflight_return_loan(p,a)
        p,a=self.fixture();a['target_uid']=1139
        self.assertEqual(mc.preflight_return_loan(p,a)['playing_uid'],1139)

    def test_destination_gate_and_duplicate_record_uid_still_apply(self):
        p,a=self.fixture();a=dict(a,operation='loan-return-loan',depends_on=[])
        self.assertEqual(tg.destinations([a]),[dict(action_id=a['action_id'],field='target_uid',role='BORROWER_TEAM_TARGET',team_uid=915)])
        self.assertEqual(bp.ordered_actions([a]),[a])
        b=dict(fixtureloans.LoanPreflightTests().action(),action_id='other',uid=124,operation='loan',depends_on=[])
        with self.assertRaises(ValueError):bp.ordered_actions([a,b])
        with self.assertRaises(ValueError):bp.ordered_actions([a,dict(a,action_id='second-action')])

    def test_timeline_preserves_two_source_events_and_both_date_bindings(self):
        t=fixturetimeline.TimelineTests();p,_=self.fixture()
        initial=dict(owner_uid=654,playing_uid=1139,loan=dict(borrower_uid=1139,record_index=2,record_uid=-1))
        events=[t.event('return','endOfLoan',1139,654),t.event('newloan','loan',654,915,'2026-08-01')]
        result=t.reduce(events,initial);original=copy.deepcopy(p)
        dates={'2026-07-15':'2007-07-15','2026-08-01':'2007-08-01'}
        terms=dict(loan_record_uid=1860010903,end_date_fm='2008-06-30',can_recall=True,squad_number=21,wage_contribution=50,fee_to_buy_raw=-1)
        a=mt.snapshot_proposal(result,p,dates,terms)['native_action']
        self.assertIsNotNone(a);self.assertEqual(a['operation'],'loan-return-loan')
        self.assertNotIn('owner_target_uid',a);self.assertNotIn('effective_date_fm',a)
        self.assertEqual((a['return_date_fm'],a['start_date_fm']),tuple(dates.values()))
        self.assertEqual(len(result['source_events']),2);self.assertEqual(p,original)
        for missing in dates:
            self.assertEqual(mt.snapshot_proposal(result,p,{k:v for k,v in dates.items()if k!=missing},terms)['status'],'REVIEW_EXPLICIT_FM_DATE_REQUIRED')


if __name__=='__main__':unittest.main()
