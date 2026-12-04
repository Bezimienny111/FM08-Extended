"""Persistent identity decisions across update cycles; no transfer approval."""
import argparse
from contextlib import closing
import csv
from datetime import datetime, timezone
import json
import sqlite3
from pathlib import Path
import uuid
import player_index as pi
import uid_queue as uq
import workbench as wb

IDENTITY_FIELDS=('uid','birth_date_fm','first_name','last_name','common_name')


def load_registry(path,lineage):
    registry=json.loads(Path(path).read_text(encoding='utf-8'))
    if registry.get('schema')!=1 or registry.get('lineage')!=lineage or registry.get('entity','PLAYER')!='PLAYER':
        raise ValueError('Foreign or unsupported PLAYER identity registry')
    reverse={}
    for tm,entry in registry['entries'].items():
        uid=entry['uid']
        if type(uid) is not int or not 0<uid<2147483647 or entry['identity'].get('uid')!=uid:
            raise ValueError('Invalid registry PLAYER identity')
        if uid in reverse:raise ValueError('One PLAYER UID belongs to conflicting external identities')
        reverse[uid]=tm
    return registry


def collect(queue_path,output,previous=None):
    q=json.loads(Path(queue_path).read_text(encoding='utf-8'));uq.validate_queue(q)
    output=uq.output_path(q,output)
    if previous:
        registry=load_registry(previous,q['lineage'])
        registry['parent_sha256']=wb.digest(Path(previous))
    else:registry=dict(schema=1,entity='PLAYER',lineage=q['lineage'],entries={})
    reverse={v['uid']:k for k,v in registry['entries'].items()}
    for action in q['actions']:
        if action['fm_uid'] is None:continue
        decisions=[d for d in q['decisions'] if d['action_id']==action['action_id'] and d['uid']==action['fm_uid']]
        if not decisions:raise ValueError('Selected UID lacks an explicit decision receipt')
        profile=action['selected_profile'];tm=action['player_tm_id'];uid=profile['uid']
        identity={k:profile[k] for k in IDENTITY_FIELDS}
        if profile['name_status']!='NATIVE_FIRST_LAST_REFS':raise ValueError('Unreviewed native name references')
        if tm in registry['entries'] and registry['entries'][tm]['identity']!=identity:
            raise ValueError('Existing identity decision conflicts; review required')
        if uid in reverse and reverse[uid]!=tm:raise ValueError('UID belongs to a different TM identity')
        if tm not in registry['entries']:
            registry['entries'][tm]=dict(uid=uid,identity=identity,source_queue_sha256=wb.digest(Path(queue_path)),
                                         decision=decisions[0],native_source_files=q['index']['source_files'])
        reverse[uid]=tm
    wb.dump_new(Path(output),registry)
    return registry


def reuse(registry_path,queue_path,output):
    q=json.loads(Path(queue_path).read_text(encoding='utf-8'));uq.validate_queue(q)
    output=uq.output_path(q,output)
    registry=load_registry(registry_path,q['lineage'])
    rows=[]
    with closing(sqlite3.connect(Path(q['index']['path']).as_uri()+'?mode=ro',uri=True)) as conn:
        conn.row_factory=sqlite3.Row
        for action in q['actions']:
            entry=registry['entries'].get(action['player_tm_id'])
            if entry is None or action['fm_uid'] is not None:continue
            profile=conn.execute('SELECT * FROM players WHERE uid=?',(entry['uid'],)).fetchone()
            if profile is None or {k:profile[k] for k in IDENTITY_FIELDS}!=entry['identity']:
                raise ValueError('Mapped native identity changed; explicit review required')
            rows.append([action['action_id'],entry['uid']])
    if not rows:raise ValueError('No reusable unmapped identities')
    # Retain the exact replayed assignment input beside the new queue.
    csvpath=Path(output).parent/('registry-replay-'+uuid.uuid4().hex+'.csv')
    with csvpath.open('x',encoding='utf-8',newline='') as stream:
        writer=csv.writer(stream,delimiter=';');writer.writerow(['action_id','UID']);writer.writerows(rows)
    resolved=uq.resolve(queue_path,csvpath,output,'REUSED_EXPLICIT_REGISTRY:'+wb.digest(Path(registry_path)))
    return resolved


def revise(registry_path,queue_path,tm,expected_uid,new_uid,output,actor,reason,evidence):
    """One explicit mapping correction from a freshly resolved queue; no native edit."""
    if not all(isinstance(s,str) and s.strip() for s in (tm,actor,reason)):
        raise ValueError('External identity,decision actor and revision reason required')
    if any(type(uid) is not int or not 0<uid<2147483647 for uid in (expected_uid,new_uid)) or expected_uid==new_uid:
        raise ValueError('Distinct explicit old/new PLAYER UIDs required')
    registry_path,queue_path,evidence=(Path(p).resolve() for p in (registry_path,queue_path,evidence))
    registry_hash,queue_hash,evidence_hash=(wb.digest(p) for p in (registry_path,queue_path,evidence))
    q=json.loads(queue_path.read_text(encoding='utf-8'));uq.validate_queue(q)
    registry=load_registry(registry_path,q['lineage']);old=registry['entries'].get(tm)
    if old is None or old['uid']!=expected_uid:raise ValueError('Expected previous mapping differs; revision refused')
    if any(key!=tm and entry['uid']==new_uid for key,entry in registry['entries'].items()):
        raise ValueError('Replacement UID already belongs to another external identity')
    selected=[a for a in q['actions'] if a['player_tm_id']==tm and a['fm_uid'] is not None]
    if not selected or any(a['fm_uid']!=new_uid for a in selected):
        raise ValueError('Fresh queue must explicitly select the replacement UID for this external identity')
    with closing(sqlite3.connect(Path(q['index']['path']).as_uri()+'?mode=ro',uri=True)) as db:
        db.row_factory=sqlite3.Row
        before=db.execute('SELECT * FROM players WHERE uid=?',(expected_uid,)).fetchone()
        if before is None or {k:before[k] for k in IDENTITY_FIELDS}!=old['identity']:
            raise ValueError('Previous mapped native identity changed; review required')
    decisions=[d for d in q['decisions'] if d['action_id'] in {a['action_id'] for a in selected} and d['uid']==new_uid]
    if not decisions or any(d.get('evidence')!='EXPLICIT_UID_ASSIGNMENT' or d.get('actor','').startswith('REUSED_EXPLICIT_REGISTRY:') for d in decisions):
        raise ValueError('Revision requires a fresh explicit UID assignment,not registry replay')
    profile=selected[0]['selected_profile']
    if profile['name_status']!='NATIVE_FIRST_LAST_REFS':raise ValueError('Unreviewed replacement native name references')
    new=dict(uid=new_uid,identity={k:profile[k] for k in IDENTITY_FIELDS},source_queue_sha256=queue_hash,
             decision=decisions[-1],native_source_files=q['index']['source_files'])
    receipt=dict(tm_id=tm,old_entry=old,new_entry=new,actor=actor,reason=reason,evidence=str(evidence),
                 evidence_sha256=evidence_hash,source_queue=str(queue_path),source_queue_sha256=queue_hash,
                 previous_registry=str(registry_path),previous_registry_sha256=registry_hash,
                 utc=datetime.now(timezone.utc).isoformat())
    registry['entries'][tm]=new;registry.setdefault('revisions',[]).append(receipt)
    registry['entity']='PLAYER';registry['parent_sha256']=registry_hash
    uq.validate_queue(q)
    if any(wb.digest(p)!=h for p,h in ((registry_path,registry_hash),(queue_path,queue_hash),(evidence,evidence_hash))):
        raise ValueError('Revision input changed during review')
    target=uq.output_path(q,output)
    wb.dump_new(target,registry);return registry


def main():
    p=argparse.ArgumentParser(description=__doc__);s=p.add_subparsers(dest='command',required=True)
    a=s.add_parser('collect');a.add_argument('--queue',required=True);a.add_argument('--output',required=True);a.add_argument('--previous')
    a=s.add_parser('reuse');a.add_argument('--registry',required=True);a.add_argument('--queue',required=True);a.add_argument('--output',required=True)
    a=s.add_parser('revise');a.add_argument('--registry',required=True);a.add_argument('--queue',required=True)
    a.add_argument('--tm-id',required=True);a.add_argument('--expected-uid',type=int,required=True);a.add_argument('--uid',type=int,required=True)
    a.add_argument('--output',required=True);a.add_argument('--actor',required=True);a.add_argument('--reason',required=True);a.add_argument('--evidence',required=True)
    a=p.parse_args()
    if a.command=='collect':result=collect(a.queue,a.output,a.previous)
    elif a.command=='reuse':result=reuse(a.registry,a.queue,a.output)
    else:result=revise(a.registry,a.queue,a.tm_id,a.expected_uid,a.uid,a.output,a.actor,a.reason,a.evidence)
    print(json.dumps(dict(status='PASS_IDENTITY_REGISTRY_ONLY',entries=len(result.get('entries',{})),native_writes=0)))


if __name__=='__main__':main()
