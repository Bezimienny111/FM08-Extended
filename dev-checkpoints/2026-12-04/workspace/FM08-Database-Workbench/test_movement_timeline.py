import unittest
import movement_timeline as mt


class TimelineTests(unittest.TestCase):
    def initial(self):return dict(owner_uid=654,playing_uid=654,loan=None)
    def event(self,key,kind,source,target,when='2026-07-15',sequence=None,upcoming=False):
        return dict(action_id=key,event_key='tm-player:'+key,kind=kind,from_uid=source,to_uid=target,date_real=when,sequence=sequence,upcoming=upcoming)
    def reduce(self,events,initial=None):return mt.reduce_player(123,initial or self.initial(),events,'2026-07-01','2026-11-30')
    def preview(self):return dict(review_reasons=[],retirement=[],future_transfers=[],all_loans=[])
    def test_loan_return_then_transfer_collapses_to_final_owner(self):
        events=[self.event('loan','loan',654,1139),self.event('return','endOfLoan',1139,654,'2026-08-01'),self.event('transfer','transfer',654,915,'2026-09-01')]
        r=self.reduce(events);self.assertEqual(r['final'],dict(owner_uid=915,playing_uid=915,loan=None));self.assertEqual(len(r['trace']),3)
        proposal=mt.snapshot_proposal(r,self.preview(),{'2026-09-01':'2007-09-01'})
        self.assertEqual(proposal['native_action']['operation'],'transfer');self.assertEqual(proposal['native_action']['expected_owner_uid'],654)
        self.assertEqual(proposal['native_action']['target_uid'],915);self.assertFalse(proposal['native_history_import'])
    def test_permanent_chain_sorts_dates_not_event_ids(self):
        r=self.reduce([self.event('aaa','freeTransfer',1139,915,'2026-09-01'),self.event('zzz','transfer',654,1139)])
        self.assertEqual([t['action_id'] for t in r['trace']],['zzz','aaa']);self.assertEqual(r['final']['owner_uid'],915)
    def test_same_day_infers_only_unique_state_compatible_order(self):
        initial=dict(owner_uid=654,playing_uid=1139,loan=dict(borrower_uid=1139,record_index=9,record_uid=-1))
        r=self.reduce([self.event('transfer','transfer',654,915),self.event('return','endOfLoan',1139,654)],initial)
        self.assertEqual([t['action_id'] for t in r['trace']],['return','transfer']);self.assertEqual(r['final']['owner_uid'],915)
        from test_loan_fixture import LoanPreflightTests
        p=LoanPreflightTests().preview();p['all_loans']=[dict(LoanRecordIndex='9',LoanRecordUID='-1',StartDateFM='2007-01-01')]
        action=mt.snapshot_proposal(r,p,{'2026-07-15':'2007-07-15'})['native_action']
        self.assertEqual(action['operation'],'loan-return-transfer');self.assertEqual(action['expected_loan_record_index'],9)
        self.assertEqual(action['return_date_fm'],action['effective_date_fm'])
    def test_ambiguous_same_day_never_picks_id_order(self):
        r=self.reduce([self.event('a','transfer',654,1139),self.event('b','transfer',654,915)])
        self.assertIsNone(r['final']);self.assertEqual(r['review'][0]['reason'],'Ambiguous same-day order')
    def test_explicit_same_day_sequence_and_invalid_mixed_order(self):
        events=[self.event('loan','loan',654,1139,sequence=0),self.event('return','endOfLoan',1139,654,sequence=1),self.event('transfer','transfer',654,915,sequence=2)]
        self.assertEqual(self.reduce(list(reversed(events)))['final']['owner_uid'],915)
        events[1]['sequence']=None;self.assertIsNone(self.reduce(events)['final'])
    def test_pending_overdue_future_and_historical_are_not_applied(self):
        events=[self.event('pending','transfer',654,1139,upcoming=True),self.event('future','transfer',654,915,'2027-01-01'),self.event('old','transfer',1139,654,'2026-06-01')]
        r=self.reduce(events);self.assertEqual(r['final'],self.initial());self.assertEqual(len(r['pending']),2);self.assertEqual(len(r['historical']),1)
        self.assertEqual(mt.snapshot_proposal(r,self.preview(),{})['status'],'NO_NATIVE_RELATION_CHANGE')
    def test_wrong_owner_and_ownership_during_loan_require_review(self):
        self.assertIsNone(self.reduce([self.event('bad','transfer',1139,915)])['final'])
        r=self.reduce([self.event('loan','loan',654,1139),self.event('buy','transfer',654,915,'2026-08-01')])
        self.assertIsNone(r['final']);self.assertIn('loan-disposition',r['review'][0]['details'][0]['reason'])
    def test_missing_date_omission_and_event_revisions_block(self):
        e=self.event('undated','transfer',654,1139);e['date_real']=None;self.assertIsNone(self.reduce([e])['final'])
        e=self.event('missing','transfer',654,None);e['review_reason']='source_omission_is_not_a_cancellation_or_retirement'
        self.assertIsNone(self.reduce([e])['final'])
        a=self.event('one','transfer',654,1139);b=self.event('two','transfer',654,915);b['event_key']=a['event_key']
        self.assertIsNone(self.reduce([a,b])['final'])
    def test_release_is_active_free_state_and_free_rehire_needs_contract(self):
        r=self.reduce([self.event('release','transfer',654,None)]);self.assertEqual(r['final'],dict(owner_uid=None,playing_uid=None,loan=None))
        self.assertEqual(mt.snapshot_proposal(r,self.preview(),{'2026-07-15':'2007-07-15'})['native_action']['operation'],'release')
        r=self.reduce([self.event('release','transfer',654,None),self.event('rehire','freeTransfer',None,915,'2026-08-01')])
        self.assertEqual(r['final']['owner_uid'],915);self.assertEqual(mt.snapshot_proposal(r,self.preview(),{})['status'],'REVIEW_NEW_CONTRACT_TERMS_REQUIRED')
    def test_explicit_dates_no_automatic_shift_and_unsupported_kinds(self):
        r=self.reduce([self.event('transfer','transfer',654,915)])
        self.assertEqual(mt.snapshot_proposal(r,self.preview(),{})['status'],'REVIEW_EXPLICIT_FM_DATE_REQUIRED')
        with self.assertRaises(ValueError):mt.snapshot_proposal(r,self.preview(),{'2026-07-15':'2007-07-15','2026-08-01':'2007-06-01'})
        for kind in ('internal','cancelled','retirement'):
            self.assertIsNone(self.reduce([self.event(kind,kind,654,915)])['final'])
    def test_final_loan_with_explicit_terms_compiles_owner_change_once(self):
        from test_loan_fixture import LoanPreflightTests
        terms=dict(loan_record_uid=1860010601,end_date_fm='2008-06-30',can_recall=True,squad_number=21,wage_contribution=100,fee_to_buy_raw=-1)
        events=[self.event('transfer','transfer',654,915),self.event('loan','loan',915,654,'2026-08-01')]
        r=self.reduce(events);mapping={'2026-07-15':'2007-07-15','2026-08-01':'2007-08-01'};p=LoanPreflightTests().preview()
        self.assertEqual(mt.snapshot_proposal(r,p,mapping)['status'],'REVIEW_ACTIVE_LOAN_TERMS_REQUIRED')
        a=mt.snapshot_proposal(r,p,mapping,terms)['native_action']
        self.assertEqual((a['operation'],a['expected_owner_uid'],a['owner_target_uid'],a['target_uid']),('transfer-loan',654,915,654))
        self.assertEqual(len(r['source_events']),2)
        self.assertEqual(mt.snapshot_proposal(r,p,{'2026-08-01':'2007-08-01'},terms)['status'],'REVIEW_EXPLICIT_FM_DATE_REQUIRED')
    def test_final_loan_same_owner_uses_existing_loan_operation(self):
        from test_loan_fixture import LoanPreflightTests
        r=self.reduce([self.event('loan','loan',654,1139)])
        terms=dict(loan_record_uid=1860010601,end_date_fm='2008-06-30',can_recall=False,squad_number=21,wage_contribution=0,fee_to_buy_raw=-1)
        self.assertEqual(mt.snapshot_proposal(r,LoanPreflightTests().preview(),{'2026-07-15':'2007-07-15'},terms)['native_action']['operation'],'loan')

    def test_baseline_loan_return_then_release_and_both_date_bindings(self):
        from test_loan_fixture import LoanPreflightTests
        initial=dict(owner_uid=654,playing_uid=1139,loan=dict(borrower_uid=1139,record_index=42,record_uid=-1))
        events=[self.event('return','endOfLoan',1139,654),self.event('release','transfer',654,None,'2026-08-01')]
        result=self.reduce(events,initial);p=LoanPreflightTests().preview()
        p['all_loans']=[dict(LoanRecordIndex='42',LoanRecordUID='-1',StartDateFM='2007-01-01')]
        dates={'2026-07-15':'2007-07-15','2026-08-01':'2007-08-01'}
        action=mt.snapshot_proposal(result,p,dates)['native_action']
        self.assertEqual(action['operation'],'loan-return-release');self.assertNotIn('target_uid',action)
        self.assertEqual(action['return_date_fm'],'2007-07-15');self.assertEqual(action['effective_date_fm'],'2007-08-01')
        for absent in dates:
            mapping={k:v for k,v in dates.items() if k!=absent}
            self.assertEqual(mt.snapshot_proposal(result,p,mapping)['status'],'REVIEW_EXPLICIT_FM_DATE_REQUIRED')
        self.assertEqual(len(result['source_events']),2)

    def test_club_mapping_never_guesses_free_agent(self):
        m=dict(entries={'515':dict(kind='FREE_AGENT',uid=None,evidence='TEST_EXPLICIT_MAPPING')})
        self.assertIsNone(mt.mapped_club(m,'515'))
        with self.assertRaises(ValueError):mt.mapped_club(dict(entries={}),515)
        m['entries']['515']['kind']='CLUB'
        with self.assertRaises(ValueError):mt.mapped_club(m,515)
    def test_return_retains_native_record_identity(self):
        initial=dict(owner_uid=654,playing_uid=1139,loan=dict(borrower_uid=1139,record_index=42,record_uid=-1))
        r=self.reduce([self.event('return','endOfLoan',1139,654)],initial);p=self.preview();p['all_loans']=[dict(row=42)]
        a=mt.snapshot_proposal(r,p,{'2026-07-15':'2007-07-15'})['native_action']
        self.assertEqual(a['operation'],'loan-return');self.assertEqual(a['expected_loan_record_index'],42);self.assertEqual(a['expected_loan_uid'],-1)


    def test_baseline_return_transfer_and_new_loan_compiles_with_all_three_dates(self):
        from test_loan_fixture import LoanPreflightTests
        initial=dict(owner_uid=654,playing_uid=1139,loan=dict(borrower_uid=1139,record_index=2,record_uid=-1))
        events=[self.event('return','endOfLoan',1139,654),self.event('transfer','transfer',654,915,'2026-08-01'),
                self.event('newloan','loan',915,654,'2026-08-02')]
        result=self.reduce(events,initial);p=LoanPreflightTests().preview()
        p['all_loans']=[dict(LoanRecordIndex='2',LoanRecordUID='-1',StartDateFM='2007-01-01')]
        original=[dict(x)for x in p['all_loans']]
        dates={'2026-07-15':'2007-07-15','2026-08-01':'2007-08-01','2026-08-02':'2007-08-02'}
        terms=dict(loan_record_uid=1860010901,end_date_fm='2008-06-30',can_recall=True,squad_number=21,wage_contribution=50,fee_to_buy_raw=-1)
        proposal=mt.snapshot_proposal(result,p,dates,terms);a=proposal['native_action']
        self.assertIsNotNone(a);self.assertEqual(a['operation'],'loan-return-transfer-loan')
        self.assertEqual((a['expected_owner_uid'],a['owner_target_uid'],a['target_uid']),(654,915,654))
        self.assertEqual((a['expected_loan_record_index'],a['expected_loan_uid']),(2,-1))
        self.assertEqual((a['return_date_fm'],a['effective_date_fm'],a['start_date_fm']),tuple(dates.values()))
        self.assertEqual(p['all_loans'],original);self.assertEqual(len(result['source_events']),3)
        for missing in dates:
            self.assertEqual(mt.snapshot_proposal(result,p,{k:v for k,v in dates.items()if k!=missing},terms)['status'],'REVIEW_EXPLICIT_FM_DATE_REQUIRED')
        self.assertEqual(mt.snapshot_proposal(result,p,dates)['status'],'REVIEW_ACTIVE_LOAN_TERMS_REQUIRED')


if __name__=='__main__':unittest.main()
