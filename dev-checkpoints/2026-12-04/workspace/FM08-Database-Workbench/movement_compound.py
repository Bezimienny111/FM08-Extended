"""Explicit existing PLAYER relation sequences; projected states are comparison-only."""
import copy
from datetime import date
import transfer_fixture as tf
import loan_fixture as lf
import release_fixture as rf

FIELDS={'action_id','uid','expected_owner_uid','owner_target_uid','target_uid','effective_date_fm',
        'loan_record_uid','start_date_fm','end_date_fm','can_recall','squad_number','wage_contribution','fee_to_buy_raw'}
LOAN_FIELDS={'action_id','uid','target_uid','loan_record_uid','start_date_fm','end_date_fm',
             'can_recall','squad_number','wage_contribution','fee_to_buy_raw'}

def preflight(preview,a):
    if not isinstance(a,dict) or set(a)!=FIELDS:raise ValueError('Exact explicit transfer-plus-loan fields required')
    transfer={k:a[k] for k in ('action_id','uid','expected_owner_uid','effective_date_fm')}
    transfer['target_uid']=a['owner_target_uid'];tf.validate_actions([transfer]);tf.preflight(preview,transfer)
    for key in ('effective_date_fm','start_date_fm','end_date_fm'):
        if not isinstance(a[key],str) or date.fromisoformat(a[key]).isoformat()!=a[key]:raise ValueError('Canonical explicit FM date required')
    if date.fromisoformat(a['effective_date_fm'])>date.fromisoformat(a['start_date_fm']):raise ValueError('Loan starts before transfer')
    if type(a['owner_target_uid']) is not int or a['owner_target_uid']==a['target_uid']:raise ValueError('New owner and borrower must be distinct')
    # Projected state, never presented as an observed native contract/roster.
    projected=copy.deepcopy(preview)
    projected['ownership']['OwnerTeamUIDVerified']=str(a['owner_target_uid'])
    projected['roster_memberships']=[dict(TeamUID=str(a['owner_target_uid']))]
    loan={k:a[k] for k in LOAN_FIELDS};loan['expected_owner_uid']=a['owner_target_uid']
    lf.preflight(projected,loan,'loan')
    return dict(owner_uid=a['owner_target_uid'],playing_uid=a['target_uid'],contract_terms='PRESERVE_EXISTING_SOURCE_CONTRACT',new_person=False)


RETURN_OPERATIONS={'loan-return-transfer','loan-return-release'}
RETURN_FIELDS={'action_id','uid','expected_owner_uid','expected_loan_record_index','expected_loan_uid','return_date_fm','effective_date_fm'}


def preflight_return(preview,a,operation):
    required=RETURN_FIELDS|({'target_uid'} if operation=='loan-return-transfer' else set())
    if operation not in RETURN_OPERATIONS or not isinstance(a,dict) or set(a)!=required:
        raise ValueError('Exact explicit loan-return ownership fields required')
    for key in ('return_date_fm','effective_date_fm'):
        if not isinstance(a[key],str) or date.fromisoformat(a[key]).isoformat()!=a[key]:raise ValueError('Canonical explicit FM date required')
    if date.fromisoformat(a['return_date_fm'])>date.fromisoformat(a['effective_date_fm']):raise ValueError('Ownership changes before loan return')
    ownership={k:a[k] for k in ('action_id','uid','expected_owner_uid','effective_date_fm')}
    if operation=='loan-return-transfer':
        ownership['target_uid']=a['target_uid'];tf.validate_actions([ownership])
    else:rf.validate_actions([ownership])
    returned={k:a[k] for k in ('action_id','uid','expected_owner_uid','expected_loan_record_index','expected_loan_uid')}
    returned['effective_date_fm']=a['return_date_fm'];lf.preflight(preview,returned,'loan-return')
    # All native source guards run first; only then derive a loan-free comparison state.
    projected=copy.deepcopy(preview);projected['all_loans']=[]
    if 'active_loans' in projected:projected['active_loans']=[]
    if operation=='loan-return-transfer':tf.preflight(projected,ownership)
    else:rf.preflight(projected,ownership)
    target=a['target_uid'] if operation=='loan-return-transfer' else -1
    return dict(owner_uid=target,playing_uid=target,loan_change='REMOVE_EXACT_BASELINE_ROW',
                contract_terms='PRESERVE_EXISTING_SOURCE_CONTRACT' if target>0 else 'EXPLICIT_RELEASE_EXISTING_CONTRACT',new_person=False)


def preflight_return_transfer_loan(preview,a):
    required=FIELDS|RETURN_FIELDS
    if not isinstance(a,dict) or set(a)!=required:raise ValueError('Exact explicit return-transfer-new-loan fields required')
    returned={k:a[k]for k in RETURN_FIELDS};returned['target_uid']=a['owner_target_uid']
    preflight_return(preview,returned,'loan-return-transfer')
    projected=copy.deepcopy(preview);projected['all_loans']=[]
    if 'active_loans'in projected:projected['active_loans']=[]
    result=preflight(projected,{k:a[k]for k in FIELDS})
    result['loan_change']='REMOVE_EXACT_BASELINE_ROW_AND_ADD_NEW_EXPLICIT_TERMS'
    return result


def preflight_return_loan(preview,a):
    required=LOAN_FIELDS|{'expected_owner_uid','expected_loan_record_index','expected_loan_uid','return_date_fm'}
    if not isinstance(a,dict) or set(a)!=required:raise ValueError('Exact explicit return-new-loan fields required')
    for key in ('uid','expected_owner_uid'):
        if type(a[key]) is not int or not 0<a[key]<2147483647:raise ValueError('Explicit PLAYER and owner UID required')
    if int(preview.get('player',{}).get('UID',-1))!=a['uid']:raise ValueError('Source PLAYER UID differs')
    for key in ('return_date_fm','start_date_fm','end_date_fm'):
        if not isinstance(a[key],str) or date.fromisoformat(a[key]).isoformat()!=a[key]:raise ValueError('Canonical explicit FM date required')
    if date.fromisoformat(a['return_date_fm'])>date.fromisoformat(a['start_date_fm']):raise ValueError('New loan starts before return')
    if a['loan_record_uid']==a['expected_loan_uid']:raise ValueError('New loan requires a distinct record UID')
    returned={k:a[k] for k in ('action_id','uid','expected_owner_uid','expected_loan_record_index','expected_loan_uid')}
    returned['effective_date_fm']=a['return_date_fm'];lf.preflight(preview,returned,'loan-return')
    projected=copy.deepcopy(preview);projected['all_loans']=[]
    if 'active_loans' in projected:projected['active_loans']=[]
    loan={k:a[k] for k in LOAN_FIELDS};loan['expected_owner_uid']=a['expected_owner_uid']
    lf.preflight(projected,loan,'loan')
    return dict(owner_uid=a['expected_owner_uid'],playing_uid=a['target_uid'],
                loan_change='REMOVE_EXACT_BASELINE_ROW_AND_ADD_NEW_EXPLICIT_TERMS',
                contract_terms='PRESERVE_EXISTING_SOURCE_CONTRACT',new_person=False)
