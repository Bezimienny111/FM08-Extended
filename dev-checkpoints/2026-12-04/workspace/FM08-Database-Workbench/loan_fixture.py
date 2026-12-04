"""Isolated create/update/return loan probes. Existing ownership is preserved."""
from contextlib import closing
from datetime import date
import json
from pathlib import Path
import sqlite3
import relation_index as ri
import transfer_fixture as tf
import workbench as wb


def preflight(preview,action,operation):
    if preview['review_reasons'] or preview['retirement']:raise ValueError('Identity/owner/retirement needs review')
    if preview['ownership']['Status']!='TYPED_OWNER_ONE_CONTRACT' or int(preview['ownership']['OwnerTeamUIDVerified'])!=action['expected_owner_uid']:raise ValueError('Expected owner differs')
    if len(preview['roster_memberships'])!=1 or int(preview['roster_memberships'][0]['TeamUID'])!=action['expected_owner_uid']:raise ValueError('Loan roster layout needs review')
    if operation in ('loan','loan-update'):
        required={'action_id','uid','expected_owner_uid','target_uid','start_date_fm','end_date_fm','can_recall','squad_number','wage_contribution','fee_to_buy_raw'}
        required|={'loan_record_uid'} if operation=='loan' else {'expected_loan_uid','expected_loan_record_index'}
        if set(action)!=required:raise ValueError('Explicit full loan terms required')
        if operation=='loan':
            if preview['all_loans']:raise ValueError('Existing loan requires explicit revision')
            if type(action['loan_record_uid']) is not int or not 1800000000<=action['loan_record_uid']<=2099999999:raise ValueError('Invalid new loan record UID')
        else:
            if type(action['expected_loan_record_index']) is not int or action['expected_loan_record_index']<0:raise ValueError('Invalid expected loan row')
            if type(action['expected_loan_uid']) is not int or not (-1<=action['expected_loan_uid']<2147483647) or action['expected_loan_uid']==0:raise ValueError('Invalid expected loan UID')
            loans=preview['all_loans']
            if len(loans)!=1 or int(loans[0]['LoanRecordIndex'])!=action['expected_loan_record_index'] or int(loans[0]['LoanRecordUID'])!=action['expected_loan_uid']:raise ValueError('Expected update loan row differs')
        if type(action['target_uid']) is not int or not 0<action['target_uid']<2147483647:raise ValueError('Invalid borrower UID')
        if action['target_uid']==action['expected_owner_uid']:raise ValueError('Borrower equals owner')
        if type(action['can_recall']) is not bool:raise ValueError('Recall decision must be explicit')
        for field,low,high in [('squad_number',1,99),('wage_contribution',0,100)]:
            if type(action[field]) is not int or not low<=action[field]<=high:raise ValueError('Invalid loan field '+field)
        if type(action['fee_to_buy_raw']) is not int or (action['fee_to_buy_raw']!=-1 and action['fee_to_buy_raw']<=0):raise ValueError('Invalid buy option raw value')
        start,end=date.fromisoformat(action['start_date_fm']),date.fromisoformat(action['end_date_fm'])
        if start>end or start.year<1900 or end.year>2100:raise ValueError('Invalid FM loan dates')
        expiry=preview['ownership']['ContractEndDateFM']
        if not expiry or end>date.fromisoformat(expiry):raise ValueError('Loan outlasts owner contract')
        if any(start<=date.fromisoformat(f['EffectiveDateFM'])<=end for f in preview['future_transfers']):raise ValueError('Loan overlaps a future owner transfer')
    elif operation=='loan-return':
        required={'action_id','uid','expected_owner_uid','expected_loan_record_index','expected_loan_uid','effective_date_fm'}
        if set(action)!=required:raise ValueError('Explicit return identity required')
        if type(action['expected_loan_record_index']) is not int or action['expected_loan_record_index']<0:raise ValueError('Invalid loan row index')
        if type(action['expected_loan_uid']) is not int or not (-1<=action['expected_loan_uid']<2147483647) or action['expected_loan_uid']==0:raise ValueError('Invalid loan record UID')
        loans=preview['all_loans']
        if len(loans)!=1 or int(loans[0]['LoanRecordIndex'])!=action['expected_loan_record_index'] or int(loans[0]['LoanRecordUID'])!=action['expected_loan_uid']:raise ValueError('Expected loan row differs')
        when=date.fromisoformat(action['effective_date_fm'])
        if when<date.fromisoformat(loans[0]['StartDateFM']):raise ValueError('Return precedes loan start; cancellation decision required')
    else:raise ValueError('Unsupported loan operation')


def execute(index,actions,new_run,operation):
    if operation not in ('loan','loan-update','loan-return') or not actions:raise ValueError('Explicit supported operation and actions required')
    with closing(sqlite3.connect(Path(index).resolve().as_uri()+'?mode=ro',uri=True)) as conn:meta=dict(conn.execute('SELECT key,value FROM metadata'))
    proof=json.loads((Path(meta['export'])/'provenance.json').read_text(encoding='utf-8'))
    seen=set();ids=set()
    for action in actions:
        if not isinstance(action.get('action_id'),str) or not action['action_id'].strip():raise ValueError('Explicit action identity required')
        if action['uid'] in seen or action['action_id'] in ids:raise ValueError('Duplicate loan action')
        seen.add(action['uid']);ids.add(action['action_id'])
        for field in ('uid','expected_owner_uid'):
            if type(action[field]) is not int or not 0<action[field]<2147483647:raise ValueError('Invalid player/owner UID')
    requests=[(a['uid'],a['start_date_fm'] if operation in ('loan','loan-update') else a['effective_date_fm']) for a in actions]
    for action,preview in zip(actions,ri.inspect_many(index,requests)):preflight(preview,action,operation)
    return tf.run_preflighted(Path(proof['source']),proof['files'],actions,new_run,operation)
