"""Offline ownership/playing-club timelines; no native writes or live collection."""
import argparse
import copy
from datetime import date
import itertools
import json
from pathlib import Path
import relation_index as ri
import uid_queue as uq
import workbench as wb
import movement_compound as mc
import loan_fixture as lf


def club_uid(value):return value is None or (type(value) is int and 0<value<2147483647)


def validate_state(state):
    if not isinstance(state,dict) or set(state)!={'owner_uid','playing_uid','loan'}:raise ValueError('Explicit owner/playing/loan state required')
    owner,playing,loan=state['owner_uid'],state['playing_uid'],state['loan']
    if not club_uid(owner) or not club_uid(playing):raise ValueError('Invalid state club identity')
    if loan is None:
        if playing!=owner:raise ValueError('Playing club differs without a loan')
    elif not isinstance(loan,dict) or owner is None or not club_uid(loan.get('borrower_uid')) or loan.get('borrower_uid') in (None,owner) or playing!=loan['borrower_uid']:
        raise ValueError('Inconsistent loan/owner/playing state')


def transition(state,event):
    """Source endpoints must describe the correct ownership or loan relationship."""
    state=copy.deepcopy(state);validate_state(state)
    source,target,kind=event['from_uid'],event['to_uid'],event['kind']
    if not club_uid(source) or not club_uid(target):raise ValueError('Invalid event club identity')
    if kind=='loan':
        if state['loan'] is not None or source!=state['owner_uid'] or source is None or target in (None,source):raise ValueError('Loan conflicts with owner or existing borrower')
        state.update(playing_uid=target,loan=dict(borrower_uid=target,source_action_id=event['action_id']))
    elif kind=='endOfLoan':
        if state['loan'] is None or source!=state['loan']['borrower_uid'] or target!=state['owner_uid']:raise ValueError('Return does not match current borrower and owner')
        state.update(playing_uid=state['owner_uid'],loan=None)
    elif kind in ('transfer','freeTransfer'):
        if state['loan'] is not None:raise ValueError('Ownership change during loan needs explicit loan-disposition decision')
        if source!=state['owner_uid'] or source==target:raise ValueError('Transfer source differs from current owner or has no ownership change')
        state.update(owner_uid=target,playing_uid=target,loan=None)
    else:raise ValueError('Unsupported movement kind; no internal/reserve or retirement inference')
    validate_state(state);return state


def reduce_player(uid,initial,events,baseline_real,cutoff_real):
    if type(uid) is not int or uid<=0:raise ValueError('Explicit player UID required')
    start,cutoff=date.fromisoformat(baseline_real),date.fromisoformat(cutoff_real)
    if start>cutoff:raise ValueError('Cutoff precedes baseline')
    validate_state(initial);state=copy.deepcopy(initial)
    historical=[];pending=[];review=[];due=[];seen=set();keys=set();trace=[]
    for event in events:
        if not isinstance(event.get('action_id'),str) or not event['action_id'] or event['action_id'] in seen:raise ValueError('Missing/duplicate source action')
        seen.add(event['action_id'])
        if event.get('event_key') in keys:review.append(dict(action_id=event['action_id'],reason='Multiple revisions of one event require review'))
        keys.add(event.get('event_key'))
        if not event.get('event_key'):review.append(dict(action_id=event['action_id'],reason='Missing source event identity'))
        if event.get('review_reason'):review.append(dict(action_id=event['action_id'],reason=event['review_reason']));continue
        if type(event.get('upcoming')) is not bool or not event.get('date_real'):
            review.append(dict(action_id=event['action_id'],reason='Missing effective date or explicit completion status'));continue
        try:when=date.fromisoformat(event['date_real'])
        except (TypeError,ValueError):review.append(dict(action_id=event['action_id'],reason='Invalid effective source date'));continue
        if event['upcoming'] or when>cutoff:pending.append(copy.deepcopy(event))
        elif when<=start:historical.append(copy.deepcopy(event))
        else:due.append(copy.deepcopy(event))
    if not review:
        for when,items in itertools.groupby(sorted(due,key=lambda e:e['date_real']),key=lambda e:e['date_real']):
            left=list(items)
            explicit=[e.get('sequence') for e in left]
            if any(s is not None for s in explicit):
                if any(type(s) is not int or s<0 for s in explicit) or len(set(explicit))!=len(explicit):
                    review.append(dict(date_real=when,reason='Same-day explicit sequence missing/duplicated/invalid'));break
                left.sort(key=lambda e:e['sequence'])
            while left:
                candidates=[];errors=[]
                for event in (left[:1] if any(s is not None for s in explicit) else left):
                    try:candidates.append((event,transition(state,event)))
                    except ValueError as e:errors.append(dict(action_id=event['action_id'],reason=str(e)))
                if len(candidates)!=1:
                    review.append(dict(date_real=when,reason='Ambiguous same-day order' if len(candidates)>1 else 'Movement sequence is inconsistent with current state',candidates=[e['action_id'] for e,_ in candidates],details=errors));break
                event,after=candidates[0]
                trace.append(dict(action_id=event['action_id'],event_key=event['event_key'],date_real=when,kind=event['kind'],before=copy.deepcopy(state),after=copy.deepcopy(after)))
                state=after;left.remove(event)
            if review:break
    return dict(uid=uid,status='REVIEW_REQUIRED_NO_NATIVE_PROPOSAL' if review else 'LOGICAL_FINAL_STATE_READY_NOT_OPERATION_APPROVAL',
                baseline_real_date=start.isoformat(),cutoff_real_date=cutoff.isoformat(),interval='(baseline,cutoff]',initial=copy.deepcopy(initial),
                final=state if not review else None,validated_prefix=state,trace=trace,historical=historical,pending=pending,review=review,
                source_events=copy.deepcopy(events),native_writes=0,person_creation=0,
                contract_terms='NOT_INFERRED_FROM_TRANSFER_FEE_OR_HISTORY',fm_date_mapping='NOT_AUTOMATICALLY_SHIFTED')


def mapped_club(mapping,tm):
    record=mapping['entries'].get(str(tm))
    if not isinstance(record,dict) or not isinstance(record.get('evidence'),str) or not record['evidence'].strip():raise ValueError('Missing reviewed club mapping '+str(tm))
    if record.get('kind')=='FREE_AGENT' and record.get('uid') is None:return None
    if record.get('kind')!='CLUB' or not club_uid(record.get('uid')) or record.get('uid') is None:raise ValueError('Invalid reviewed club mapping '+str(tm))
    return record['uid']


def from_preview(preview):
    if preview['review_reasons'] or preview['retirement']:raise ValueError('Baseline native identity/ownership requires review')
    owner=int(preview['ownership']['OwnerTeamUIDVerified'])
    if preview['ownership']['Status']=='TYPED_FREE_PLAYER':owner=None
    elif owner<=0:raise ValueError('Baseline owner is not verified')
    loans=preview['active_loans']
    if len(loans)>1:raise ValueError('Overlapping baseline loans')
    borrower=int(loans[0]['DestinationTeamUID']) if loans else None
    state=dict(owner_uid=owner,playing_uid=borrower if loans else owner,loan=dict(borrower_uid=borrower,record_index=int(loans[0]['LoanRecordIndex']),record_uid=int(loans[0]['LoanRecordUID'])) if loans else None)
    validate_state(state);return state


def validate_date_mapping(fm_dates):
    if not isinstance(fm_dates,dict):raise ValueError('Explicit real-to-FM date object required')
    mapped=[]
    for real,native in sorted(fm_dates.items()):
        if not isinstance(real,str) or not isinstance(native,str):raise ValueError('Explicit ISO date strings required')
        date.fromisoformat(real);value=date.fromisoformat(native)
        if not 1900<=value.year<=2100:raise ValueError('Unsupported explicit FM date')
        mapped.append(value)
    if mapped!=sorted(mapped):raise ValueError('Explicit FM dates invert source chronology')


def active_loan_proposal(result,preview,fm_dates,loan_terms):
    if loan_terms is None:return dict(status='REVIEW_ACTIVE_LOAN_TERMS_REQUIRED',native_action=None)
    required={'loan_record_uid','end_date_fm','can_recall','squad_number','wage_contribution','fee_to_buy_raw'}
    if not isinstance(loan_terms,dict) or set(loan_terms)!=required:raise ValueError('Exact explicit final loan terms required')
    initial,final=result['initial'],result['final'];trace=result['trace']
    baseline_return=None
    if initial['loan'] is not None:
        baseline_return=next((t for t in trace if t['kind']=='endOfLoan' and t['before']['loan']==initial['loan']),None)
        if baseline_return is None or len(preview['all_loans'])!=1:return dict(status='REVIEW_STORED_BASELINE_LOAN_DISPOSITION',native_action=None)
    elif preview['all_loans']:return dict(status='REVIEW_STORED_BASELINE_LOAN_DISPOSITION',native_action=None)
    if preview['review_reasons'] or preview['retirement'] or preview['future_transfers']:return dict(status='REVIEW_NATIVE_BASELINE_RELATIONS',native_action=None)
    if initial['owner_uid'] is None or any(t['before']['owner_uid'] is None and t['after']['owner_uid'] is not None for t in trace):return dict(status='REVIEW_NEW_CONTRACT_TERMS_REQUIRED',native_action=None)
    loan=next((t for t in reversed(trace) if t['action_id']==final['loan']['source_action_id'] and t['kind']=='loan'),None)
    if loan is None:raise ValueError('Final loan lacks its validated source event')
    changed=final['owner_uid']!=initial['owner_uid'];transfers=[t for t in trace if t['kind'] in ('transfer','freeTransfer')]
    if not changed and transfers:return dict(status='REVIEW_CONTRACT_HISTORY_CHANGE',native_action=None)
    transfer=transfers[-1] if changed and transfers else None
    if changed and transfer is None:raise ValueError('Changed loan owner lacks transfer event')
    validate_date_mapping(fm_dates)
    for event in [e for e in (baseline_return,transfer,loan) if e is not None]:
        if event['date_real'] not in fm_dates:return dict(status='REVIEW_EXPLICIT_FM_DATE_REQUIRED',native_action=None,missing_real_date=event['date_real'])
    action=dict(action_id='snapshot:'+str(result['uid'])+':'+uq.canonical(trace)[:16],operation='transfer-loan' if changed else 'loan',depends_on=[],
                uid=result['uid'],expected_owner_uid=initial['owner_uid'],target_uid=final['playing_uid'],start_date_fm=fm_dates[loan['date_real']],**copy.deepcopy(loan_terms))
    if changed:
        action.update(owner_target_uid=final['owner_uid'],effective_date_fm=fm_dates[transfer['date_real']])
        if baseline_return is not None:
            action.update(operation='loan-return-transfer-loan',expected_loan_record_index=initial['loan']['record_index'],
                          expected_loan_uid=initial['loan']['record_uid'],return_date_fm=fm_dates[baseline_return['date_real']])
            mc.preflight_return_transfer_loan(preview,{k:v for k,v in action.items()if k not in ('operation','depends_on')})
        else:mc.preflight(preview,{k:v for k,v in action.items() if k not in ('operation','depends_on')})
    elif baseline_return is not None:
        action.update(operation='loan-return-loan',expected_loan_record_index=initial['loan']['record_index'],
                      expected_loan_uid=initial['loan']['record_uid'],return_date_fm=fm_dates[baseline_return['date_real']])
        mc.preflight_return_loan(preview,{k:v for k,v in action.items()if k not in ('operation','depends_on')})
    else:lf.preflight(preview,{k:v for k,v in action.items() if k not in ('operation','depends_on')},'loan')
    return dict(status='TECHNICAL_PLAN_CANDIDATE_NOT_USER_APPROVAL',native_action=action,source_trace_sha256=uq.canonical(trace),
                contract_policy='EXISTING_TERMS_PRESERVED_ONLY_FOR_TECHNICAL_PLAN; REAL_OPERATION_APPROVAL_REQUIRED',native_history_import=False)


def snapshot_proposal(result,preview,fm_dates,loan_terms=None):
    """Collapse past movements to a current relation, never to invented contracts."""
    if result['status']!='LOGICAL_FINAL_STATE_READY_NOT_OPERATION_APPROVAL':return dict(status='BLOCKED_TIMELINE_REVIEW',native_action=None)
    if not result['trace']:return dict(status='NO_NATIVE_RELATION_CHANGE',native_action=None)
    initial,final=result['initial'],result['final'];uid=result['uid']
    if final['loan'] is not None:return active_loan_proposal(result,preview,fm_dates,loan_terms)
    if preview['review_reasons'] or preview['retirement'] or preview['future_transfers']:return dict(status='REVIEW_NATIVE_BASELINE_RELATIONS',native_action=None)
    if initial['owner_uid'] is None or any(t['before']['owner_uid'] is None and t['after']['owner_uid'] is not None for t in result['trace']):return dict(status='REVIEW_NEW_CONTRACT_TERMS_REQUIRED',native_action=None)
    returned=next((t for t in result['trace'] if t['kind']=='endOfLoan' and t['before']['loan'] and 'record_index' in t['before']['loan']),None)
    if initial['loan'] is not None:
        if final['owner_uid']!=initial['owner_uid']:
            if returned is None or len(preview['all_loans'])!=1:return dict(status='REVIEW_BASELINE_LOAN_IDENTITY',native_action=None)
            event=[t for t in result['trace'] if t['kind'] in ('transfer','freeTransfer')][-1]
            validate_date_mapping(fm_dates)
            for change in (returned,event):
                if change['date_real'] not in fm_dates:return dict(status='REVIEW_EXPLICIT_FM_DATE_REQUIRED',native_action=None,missing_real_date=change['date_real'])
            action=dict(action_id='snapshot:'+str(uid)+':'+uq.canonical(result['trace'])[:16],depends_on=[],
                        operation='loan-return-release' if final['owner_uid'] is None else 'loan-return-transfer',uid=uid,expected_owner_uid=initial['owner_uid'],
                        expected_loan_record_index=initial['loan']['record_index'],expected_loan_uid=initial['loan']['record_uid'],
                        return_date_fm=fm_dates[returned['date_real']],effective_date_fm=fm_dates[event['date_real']])
            if final['owner_uid'] is not None:action['target_uid']=final['owner_uid']
            mc.preflight_return(preview,{k:v for k,v in action.items() if k not in ('operation','depends_on')},action['operation'])
            return dict(status='TECHNICAL_PLAN_CANDIDATE_NOT_USER_APPROVAL',native_action=action,source_trace_sha256=uq.canonical(result['trace']),
                        contract_policy='EXPLICIT_BASELINE_LOAN_RETURN_THEN_EXISTING_CONTRACT_CHANGE',native_history_import=False)
        if returned is None or len(preview['all_loans'])!=1:return dict(status='REVIEW_BASELINE_LOAN_IDENTITY',native_action=None)
        event=returned;operation='loan-return'
    elif preview['all_loans']:return dict(status='REVIEW_STORED_BASELINE_LOANS',native_action=None)
    elif final['owner_uid']==initial['owner_uid']:
        return dict(status='REVIEW_CONTRACT_HISTORY_CHANGE' if any(t['kind'] in ('transfer','freeTransfer') for t in result['trace']) else 'NO_NATIVE_RELATION_CHANGE',native_action=None)
    else:
        event=[t for t in result['trace'] if t['kind'] in ('transfer','freeTransfer')][-1]
        operation='release' if final['owner_uid'] is None else 'transfer'
    validate_date_mapping(fm_dates)
    if event['date_real'] not in fm_dates:return dict(status='REVIEW_EXPLICIT_FM_DATE_REQUIRED',native_action=None,missing_real_date=event['date_real'])
    key='snapshot:'+str(uid)+':'+uq.canonical(result['trace'])[:16]
    action=dict(action_id=key,operation=operation,depends_on=[],uid=uid,expected_owner_uid=initial['owner_uid'],effective_date_fm=fm_dates[event['date_real']])
    if operation=='transfer':action['target_uid']=final['owner_uid']
    elif operation=='loan-return':action.update(expected_loan_record_index=initial['loan']['record_index'],expected_loan_uid=initial['loan']['record_uid'])
    return dict(status='TECHNICAL_PLAN_CANDIDATE_NOT_USER_APPROVAL',native_action=action,source_trace_sha256=uq.canonical(result['trace']),
                contract_policy='EXISTING_TERMS_PRESERVED_ONLY_FOR_TECHNICAL_PLAN; REAL_OPERATION_APPROVAL_REQUIRED',native_history_import=False)


def prepare(queue_path,index,club_map,baseline_real,cutoff_real,as_of_fm,output,fm_dates=None,loan_terms=None):
    queue_path,index,club_map,output=map(lambda p:Path(p).resolve(),(queue_path,index,club_map,output))
    paths=[queue_path,index,club_map]
    if fm_dates is not None:paths.append(Path(fm_dates).resolve())
    inputs={str(p):wb.digest(p) for p in paths}
    date_mapping=json.loads(paths[-1].read_text(encoding='utf-8')) if fm_dates is not None else {}
    validate_date_mapping(date_mapping)
    terms_mapping={}
    if loan_terms is not None:
        terms_path=Path(loan_terms).resolve();inputs[str(terms_path)]=wb.digest(terms_path);terms_mapping=json.loads(terms_path.read_text(encoding='utf-8'))
        if not isinstance(terms_mapping,dict) or any(not isinstance(k,str) or not k.isdigit() or str(int(k))!=k or int(k)<=0 for k in terms_mapping):raise ValueError('Final loan terms require explicit positive UID keys')
    queue=json.loads(queue_path.read_text(encoding='utf-8'));uq.validate_queue(queue)
    mapping=json.loads(club_map.read_text(encoding='utf-8'))
    if mapping.get('schema')!=1 or mapping.get('lineage')!=queue['lineage'] or not isinstance(mapping.get('entries'),dict):raise ValueError('Club mapping belongs to another schema/lineage')
    if date.fromisoformat(baseline_real)>date.fromisoformat(cutoff_real):raise ValueError('Invalid real interval')
    date.fromisoformat(as_of_fm)
    groups={};unresolved=[]
    for action in queue['actions']:
        if action['fm_uid'] is None:unresolved.append(dict(action_id=action['action_id'],status='NEEDS_EXPLICIT_UID',source_event=action['source_event']));continue
        uid=action['fm_uid'];raw=action['source_event']
        if action['source_bucket']=='review':raw=raw.get('after') or raw.get('before')
        event=dict(action_id=action['action_id'],event_key=str(raw['player_tm_id'])+':'+str(raw['event_id']),date_real=raw['date'],upcoming=raw['upcoming'],kind=raw['transfer_type'],sequence=None)
        if action['source_bucket']=='review':event['review_reason']=action['source_event'].get('reason','Source revision/omission requires review')
        try:event.update(from_uid=mapped_club(mapping,raw['from_tm_id']),to_uid=mapped_club(mapping,raw['to_tm_id']))
        except ValueError as e:event['review_reason']=str(e)
        event['source_event_sha256']=action['event_sha256'];groups.setdefault(uid,[]).append(event)
    if set(terms_mapping)-{str(uid) for uid in groups}:raise ValueError('Loan terms UID absent from resolved movement queue')
    previews=ri.inspect_many(index,[(uid,as_of_fm) for uid in groups],queue['index']['source_files']) if groups else []
    results=[]
    for (uid,events),preview in zip(groups.items(),previews):
        try:initial=from_preview(preview)
        except ValueError as e:results.append(dict(uid=uid,status='REVIEW_BASELINE',reason=str(e),source_events=events));continue
        result=reduce_player(uid,initial,events,baseline_real,cutoff_real)
        result['native_baseline']=preview;result['native_proposal']=snapshot_proposal(result,preview,date_mapping,terms_mapping.get(str(uid)));results.append(result)
    # UID selection does not approve ownership changes, dates or unknown contract terms.
    report=dict(schema=1,status='OFFLINE_MOVEMENT_TIMELINES_NOT_FM_IMPORT',lineage=queue['lineage'],queue=str(queue_path),queue_sha256=wb.digest(queue_path),
                relation_index=str(index),relation_index_sha256=wb.digest(index),club_map=str(club_map),club_map_sha256=wb.digest(club_map),
                input_pins=inputs,baseline_real_date=baseline_real,cutoff_real_date=cutoff_real,baseline_fm_date=as_of_fm,players=results,unresolved=unresolved,
                candidate_actions=[r['native_proposal']['native_action'] for r in results if r.get('native_proposal',{}).get('native_action')],
                baseline_validation='SOURCE_BOUND_PREVIEWS_FOR_RESOLVED_UIDS' if groups else 'NO_RESOLVED_UID_NO_BASELINE_READ',
                event_coverage='Supplied queue only; no guarantee that source histories cover every movement',native_writes=0,person_creation=0)
    if any(wb.digest(Path(p))!=digest for p,digest in inputs.items()):raise ValueError('Timeline inputs changed while preparing report')
    source=Path(queue['index']['source']).resolve()
    if queue_path==output or club_map==output or index==output or output==source or source in output.parents:raise ValueError('New report outside protected source required')
    wb.dump_new(output,report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('queue','relations','club-map','baseline-real','cutoff-real','as-of-fm','output'):p.add_argument('--'+name,required=True)
    p.add_argument('--fm-dates',help='Explicit ISO real-to-FM date JSON; never an automatic calendar shift')
    p.add_argument('--loan-terms',help='Explicit UID-to-final-loan-terms JSON; no inferred end/wage/option defaults')
    a=p.parse_args();r=prepare(a.queue,a.relations,a.club_map,a.baseline_real,a.cutoff_real,a.as_of_fm,a.output,a.fm_dates,a.loan_terms)
    print(json.dumps(dict(status=r['status'],players=len(r['players']),needs_uid=len(r['unresolved']),native_writes=0),indent=2))
