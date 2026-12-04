"""Release employment without retirement, in a new technical fixture only."""
from contextlib import closing
from datetime import date
import json
from pathlib import Path
import sqlite3
import relation_index as ri
import transfer_fixture as tf


def validate_actions(actions):
    if not actions:raise ValueError('Empty release batch')
    ids=set();uids=set()
    for a in actions:
        if set(a)!={'action_id','uid','expected_owner_uid','effective_date_fm'}:raise ValueError('Explicit release schema required')
        if not isinstance(a['action_id'],str) or not a['action_id'].strip():raise ValueError('Action identity required')
        for key in ('uid','expected_owner_uid'):
            if type(a[key]) is not int or not 0<a[key]<2147483647:raise ValueError('Invalid player/owner UID')
        if a['action_id'] in ids or a['uid'] in uids:raise ValueError('Duplicate release action/player')
        ids.add(a['action_id']);uids.add(a['uid'])
        when=date.fromisoformat(a['effective_date_fm'])
        if not 1900<=when.year<=2100:raise ValueError('Invalid FM date')


def preflight(preview,action):
    if preview['review_reasons'] or preview['all_loans'] or preview['future_transfers'] or preview['retirement']:raise ValueError('Release relations require explicit review')
    owner=preview['ownership']
    if owner['Status']!='TYPED_OWNER_ONE_CONTRACT' or int(owner['OwnerTeamUIDVerified'])!=action['expected_owner_uid']:raise ValueError('Expected release owner differs')
    roster=preview['roster_memberships']
    if len(roster)!=1 or int(roster[0]['TeamUID'])!=action['expected_owner_uid']:raise ValueError('Release roster requires review')


def execute(index,actions,new_run):
    validate_actions(actions)
    with closing(sqlite3.connect(Path(index).resolve().as_uri()+'?mode=ro',uri=True)) as conn:meta=dict(conn.execute('SELECT key,value FROM metadata'))
    proof=json.loads((Path(meta['export'])/'provenance.json').read_text(encoding='utf-8'))
    previews=ri.inspect_many(index,[(a['uid'],a['effective_date_fm']) for a in actions])
    for a,preview in zip(actions,previews):preflight(preview,a)
    return tf.run_preflighted(Path(proof['source']),proof['files'],actions,Path(new_run),'release')
