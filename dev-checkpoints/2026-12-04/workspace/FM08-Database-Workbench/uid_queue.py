"""Versioned offline UID decision queue. Never writes native databases."""
import argparse
from contextlib import closing
import csv
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import sqlite3
import player_index as pi
import duplicate_decisions as dd
import workbench as wb


def canonical(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()


def index_metadata(index):
    path=Path(index).resolve()
    with closing(sqlite3.connect(path.as_uri()+'?mode=ro',uri=True)) as conn:
        meta=dict(conn.execute('SELECT key,value FROM metadata'))
    if meta.get('schema')!='2' or meta.get('status')!='COMPLETE':raise ValueError('Unsupported/incomplete player index')
    proof=json.loads(meta['provenance']);pi.verify_source(proof)
    return dict(path=str(path),sha256=wb.digest(path),source=proof['source'],source_files=proof['files'])


def output_path(queue,output):
    target=Path(output).resolve();source=Path(queue['index']['source']).resolve()
    if target==source or source in target.parents:raise ValueError('Queue/identity output must stay outside protected native source')
    return target


def blocked_uids(lineage):
    review=json.loads((wb.HERE/'config/identity_reviews.json').read_text(encoding='utf-8'))
    return {x['uid'] for x in review['blocked'] if x['lineage']==lineage}


def check_profile(queue,profile,blocked=None):
    if profile['name_status']!='NATIVE_FIRST_LAST_REFS':raise ValueError('UID requires native name-reference review')
    dd.classify(queue.get('duplicate_policy'),profile)
    dd.require_selectable(queue.get('duplicate_policy'),profile['uid'])
    if profile['uid'] in (blocked_uids(queue['lineage']) if blocked is None else blocked):
        raise ValueError('UID has unresolved CLASSIC/EXT name difference')


def validate_queue(queue):
    if queue.get('schema')!=1 or not queue.get('lineage'):raise ValueError('Unsupported queue')
    ids=[a['action_id'] for a in queue['actions']]
    if len(ids)!=len(set(ids)):raise ValueError('Duplicate action ID')
    if index_metadata(queue['index']['path'])!=queue['index']:raise ValueError('Queue index/source changed')
    if wb.digest(Path(queue['source_delta']))!=queue['source_delta_sha256']:raise ValueError('Transfer source snapshot changed')
    binding=dd.bind(queue['lineage'],queue['index']['source_files'])
    if binding!=queue.get('duplicate_policy'):
        raise ValueError('Historical duplicate policy changed or is missing; prepare a new queue')
    receipts={(d['action_id'],d['uid'],d['event_sha256']) for d in queue['decisions']
              if isinstance(d.get('action_id'),str) and type(d.get('uid')) is int and isinstance(d.get('event_sha256'),str)
              and d.get('evidence')=='EXPLICIT_UID_ASSIGNMENT' and isinstance(d.get('actor'),str) and d['actor'].strip()}
    blocked=blocked_uids(queue['lineage']);mapping={};reverse={}
    with closing(sqlite3.connect(Path(queue['index']['path']).as_uri()+'?mode=ro',uri=True)) as conn:
        conn.row_factory=sqlite3.Row
        for action in queue['actions']:
            if action['fm_uid'] is None:continue
            row=conn.execute('SELECT * FROM players WHERE uid=?',(action['fm_uid'],)).fetchone()
            if row is None or dict(row)!=action.get('selected_profile'):raise ValueError('Stored selected profile differs from index')
            check_profile(queue,row,blocked)
            if (action['action_id'],action['fm_uid'],action['event_sha256']) not in receipts:
                raise ValueError('Selected UID lacks an explicit decision receipt')
            tm=action['player_tm_id'];uid=action['fm_uid']
            if tm in mapping and mapping[tm]!=uid:raise ValueError('Stored TM mapping conflict')
            if uid in reverse and reverse[uid]!=tm:raise ValueError('Stored FM mapping conflict')
            mapping[tm]=uid;reverse[uid]=tm
    for action in queue['actions']:
        event=action['source_event']
        if canonical(event)!=action['event_sha256']:raise ValueError('Source event changed in queue')
        row=event if action['source_bucket']!='review' else event.get('after') or event.get('before')
        expected='tm:'+str(row['player_tm_id'])+':'+str(row['event_id'])+':'+canonical(event)[:12]
        if action['action_id']!=expected or action['player_tm_id']!=str(row['player_tm_id']):raise ValueError('Action identity differs')
        if action['operation_status']!='NOT_APPROVED' or queue['native_writes']!=0:raise ValueError('Identity queue cannot approve database changes')


def prepare(delta_path,index,lineage,output):
    if not lineage.strip():raise ValueError('Explicit database lineage required')
    delta=json.loads(Path(delta_path).read_text(encoding='utf-8-sig'))
    if delta.get('schema')!=1 or delta.get('status')!='OFFLINE_SOURCE_DIFF_NOT_FM_IMPORT':raise ValueError('Expected existing transfer_delta output')
    actions=[];seen=set()
    for bucket in ('candidate_events','pending_events','review'):
        for item in delta[bucket]:
            event=item if bucket!='review' else item.get('after') or item.get('before')
            if not event or not event.get('player_tm_id') or not event.get('event_id'):raise ValueError('Source event lacks identity')
            action_id='tm:'+str(event['player_tm_id'])+':'+str(event['event_id'])+':'+canonical(item)[:12]
            if action_id in seen:raise ValueError('Repeated source action')
            seen.add(action_id)
            actions.append(dict(action_id=action_id,player_tm_id=str(event['player_tm_id']),event_id=str(event['event_id']),
                                source_bucket=bucket,source_event=item,event_sha256=canonical(item),
                                identity_status='NEEDS_UID',fm_uid=None,operation_status='NOT_APPROVED',
                                operation_reasons=['Owner/loan/contract and FM dates not yet validated']))
    queue=dict(schema=1,lineage=lineage,index=index_metadata(index),source_delta=str(Path(delta_path).resolve()),
               source_delta_sha256=wb.digest(Path(delta_path)),actions=actions,decisions=[],native_writes=0)
    queue['duplicate_policy']=dd.bind(lineage,queue['index']['source_files'])
    validate_queue(queue)
    wb.dump_new(output_path(queue,output),queue)
    return queue


def read_assignments(path):
    with Path(path).open(encoding='utf-8-sig',newline='') as stream:
        sample=stream.read(4096);stream.seek(0)
        dialect=csv.Sniffer().sniff(sample,delimiters=';,\t')
        reader=csv.DictReader(stream,dialect=dialect)
        if reader.fieldnames!=['action_id','UID']:raise ValueError('Expected action_id;UID columns')
        rows=list(reader)
    if not rows or any(None in r or any(v is None for v in r.values()) for r in rows):raise ValueError('Malformed assignment CSV')
    if len({r['action_id'] for r in rows})!=len(rows):raise ValueError('Duplicate action assignment')
    for row in rows:
        row['UID']=int(row['UID'])
        if not 0<row['UID']<2147483647:raise ValueError('Invalid UID')
    return rows


def resolve(queue_path,assignments,output,actor):
    if not actor.strip():raise ValueError('Decision actor required')
    queue=json.loads(Path(queue_path).read_text(encoding='utf-8'))
    validate_queue(queue)
    rows=read_assignments(assignments)
    by_action={a['action_id']:a for a in queue['actions']}
    resolved={};blocked=blocked_uids(queue['lineage'])
    with closing(sqlite3.connect(Path(queue['index']['path']).as_uri()+'?mode=ro',uri=True)) as conn:
        conn.row_factory=sqlite3.Row
        for row in rows:
            if row['action_id'] not in by_action:raise ValueError('Unknown action ID')
            records=conn.execute('SELECT * FROM players WHERE uid=?',(row['UID'],)).fetchall()
            if len(records)!=1:raise ValueError('UID does not resolve to one indexed player')
            record=dict(records[0])
            check_profile(queue,record,blocked)
            resolved[row['action_id']]=record
    mapping={}
    reverse={}
    for action in queue['actions']:
        record=resolved.get(action['action_id'])
        uid=record['uid'] if record else action['fm_uid']
        if uid is None:continue
        tm=action['player_tm_id']
        if tm in mapping and mapping[tm]!=uid:raise ValueError('One TM identity assigned conflicting UIDs')
        if uid in reverse and reverse[uid]!=tm:raise ValueError('One FM UID assigned conflicting TM identities')
        mapping[tm]=uid;reverse[uid]=tm
    stamp=datetime.now(timezone.utc).isoformat()
    for action_id,record in resolved.items():
        action=by_action[action_id]
        if action['fm_uid'] is not None and action['fm_uid']!=record['uid']:
            raise ValueError('Existing decision conflicts; explicit revision workflow required')
        if action['fm_uid']==record['uid']:continue
        action.update(identity_status='UID_SELECTED',fm_uid=record['uid'],selected_profile=record)
        queue['decisions'].append(dict(action_id=action_id,uid=record['uid'],actor=actor,utc=stamp,
                                       evidence='EXPLICIT_UID_ASSIGNMENT',event_sha256=action['event_sha256']))
    queue['parent_queue_sha256']=wb.digest(Path(queue_path))
    validate_queue(queue)
    wb.dump_new(output_path(queue,output),queue)
    return queue


def export_csv(queue_path,output):
    queue=json.loads(Path(queue_path).read_text(encoding='utf-8'));validate_queue(queue)
    with output_path(queue,output).open('x',encoding='utf-8-sig',newline='') as stream:
        writer=csv.writer(stream,delimiter=';');writer.writerow(['action_id','UID'])
        for action in queue['actions']:writer.writerow([action['action_id'],action['fm_uid'] or ''])


def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare');a.add_argument('--delta',required=True);a.add_argument('--index',required=True);a.add_argument('--lineage',required=True);a.add_argument('--output',required=True)
    a=sub.add_parser('resolve');a.add_argument('--queue',required=True);a.add_argument('--assignments',required=True);a.add_argument('--output',required=True);a.add_argument('--actor',required=True)
    a=sub.add_parser('export-csv');a.add_argument('--queue',required=True);a.add_argument('--output',required=True)
    args=p.parse_args()
    if args.command=='prepare':q=prepare(args.delta,args.index,args.lineage,args.output)
    elif args.command=='resolve':q=resolve(args.queue,args.assignments,args.output,args.actor)
    else:export_csv(args.queue,args.output);print(args.output);return
    print(json.dumps(dict(actions=len(q['actions']),selected=sum(a['fm_uid'] is not None for a in q['actions']),native_writes=0,operation_approval=False)))


if __name__=='__main__':main()
