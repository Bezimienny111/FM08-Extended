"""Source-bound historical PLAYER decisions; never merge, retire or select a replacement."""
import argparse
from contextlib import closing
import json
from pathlib import Path
import sqlite3
import workbench as wb

REGISTRY = wb.HERE/'config/duplicate_decisions.json'
IDENTITY = ('uid','birth_date_fm','first_name','last_name','common_name','name_status')


def approved_pairs(path):
    receipt=json.loads(Path(path).read_text(encoding='utf-8-sig'))
    if receipt.get('status')=='HISTORICAL_PLAYER_DECISIONS_FROM_VERIFIED_RECEIPTS':
        import history_receipts
        pairs=history_receipts.load(path)
    elif receipt.get('status')=='ALL_FOUR_EXPLICITLY_APPROVED':
        pairs=receipt['decisions']
    else:
        raise ValueError('Unsupported historical approval receipt; explicit adapter required')
    seen=set()
    if not pairs:raise ValueError('Empty duplicate approval receipt')
    for pair in pairs:
        for key in ('keep','retire'):
            uid=pair[key]
            if type(uid) is not int or not 0<uid<2147483647 or uid in seen:
                raise ValueError('Conflicting or invalid historical PLAYER UID')
            seen.add(uid)
    return pairs


def prepare(approval,indexes,lineage,output):
    # This imports existing decisions, not a new identity or Transfermarkt mapping.
    import uid_queue as uq
    if not lineage or set(indexes)!={'CLASSIC','EXT'}:raise ValueError('Both own indexes and explicit lineage required')
    approval=Path(approval).resolve(); approval_hash=wb.digest(approval)
    pairs=approved_pairs(approval); branches={}
    for variant,index in indexes.items():
        index=Path(index).resolve(); proof=uq.index_metadata(index); profiles={}
        source=Path(proof['source']).resolve(); target=Path(output).resolve()
        if target==source or source in target.parents:
            raise ValueError('Historical decision registry must stay outside protected sources')
        with closing(sqlite3.connect(index.as_uri()+'?mode=ro',uri=True)) as db:
            db.row_factory=sqlite3.Row
            for pair in pairs:
                for key in ('keep','retire'):
                    uid=pair[key]; row=db.execute('SELECT * FROM players WHERE uid=?',(uid,)).fetchone()
                    if row is None or row['name_status'] not in ('NATIVE_FIRST_LAST_REFS','REVIEW_MISSING_NAME_REFS'):
                        raise ValueError('Historical decision needs current native PLAYER identity: '+str(uid))
                    profiles[str(uid)]={k:row[k] for k in IDENTITY}
                    expected_date=pair.get('expected_birth_dates_fm',{}).get(str(uid))
                    if expected_date is not None and row['birth_date_fm']!=expected_date:
                        raise ValueError('Historical decision birth date differs from current PLAYER: '+str(uid))
                    expected_names=pair.get('expected_retained_names') if key=='keep' else None
                    if expected_names and any(row[k]!=v for k,v in expected_names.items()):
                        raise ValueError('Approved retained PLAYER names differ: '+str(uid))
        if uq.index_metadata(index)!=proof:raise ValueError('Index/source changed while binding historical decisions')
        branches[variant]=dict(index=proof,profiles=profiles)
    if branches['CLASSIC']['index']['source']==branches['EXT']['index']['source']:
        raise ValueError('Distinct own CLASSIC and EXT sources required')
    if branches['CLASSIC']['profiles']!=branches['EXT']['profiles']:
        raise ValueError('Historical identities differ across branches; explicit review required')
    if wb.digest(approval)!=approval_hash:raise ValueError('Historical approval changed')
    held=[p for p in pairs if any(branches['CLASSIC']['profiles'][str(p[k])]['name_status']!='NATIVE_FIRST_LAST_REFS' for k in ('keep','retire'))]
    result=dict(schema=1,entity='PLAYER',lineage=lineage,approval=str(approval),approval_sha256=approval_hash,
                pairs=pairs,branches=branches,scope='EXPLICIT_REJECTED_DUPLICATES_ONLY_NOT_ALL_RETIREMENTS',native_writes=0)
    result['identity_review_pairs']=held
    wb.dump_new(Path(output),dict(schema=1,registries=[result]))
    return result


def bind(lineage,source_files):
    registry=json.loads(REGISTRY.read_text(encoding='utf-8'))
    if registry.get('schema')!=1:raise ValueError('Unsupported duplicate decision registry')
    matches=[r for r in registry['registries'] if r['lineage']==lineage and r['entity']=='PLAYER']
    if not matches:return None
    if len(matches)!=1:raise ValueError('Conflicting duplicate decision registries')
    entry=matches[0]; approval=Path(entry['approval'])
    if wb.digest(approval)!=entry['approval_sha256'] or approved_pairs(approval)!=entry['pairs']:
        raise ValueError('Historical duplicate approval changed; review required')
    matches=[b for b in entry['branches'].values() if b['index']['source_files']==source_files]
    if len(matches)!=1:
        raise ValueError('Historical duplicate decisions need rebinding to this source; do not reuse UIDs across worlds')
    branch=matches[0]; records={}
    for pair in entry['pairs']:
        held=any(branch['profiles'][str(pair[key])]['name_status']!='NATIVE_FIRST_LAST_REFS' for key in ('keep','retire'))
        for key,status in (('keep','RETAINED_PROFILE'),('retire','REJECTED_DUPLICATE')):
            uid=pair[key]; identity=branch['profiles'][str(uid)]
            if identity.get('uid')!=uid or set(identity)!=set(IDENTITY):raise ValueError('Invalid historical identity binding')
            records[str(uid)]=dict(status='HISTORICAL_IDENTITY_REVIEW' if held else status,retained_uid=pair['keep'],identity=identity)
    return dict(schema=1,entity='PLAYER',lineage=lineage,registry_sha256=wb.digest(REGISTRY),
                guard_sha256=wb.digest(Path(__file__)),approval_sha256=entry['approval_sha256'],records=records)


def classify(binding,profile):
    record=binding['records'].get(str(profile['uid'])) if binding else None
    if record and {k:profile[k] for k in IDENTITY}!=record['identity']:
        raise ValueError('Historical duplicate PLAYER identity changed; review required')
    return record


def require_selectable(binding,uid):
    record=binding['records'].get(str(uid)) if binding else None
    if record and record['status']=='REJECTED_DUPLICATE':
        raise ValueError(f'UID {uid} is a user-rejected duplicate; retained UID {record["retained_uid"]} needs its own explicit selection')
    if record and record['status']=='HISTORICAL_IDENTITY_REVIEW':
        raise ValueError(f'UID {uid} belongs to a historical pair requiring native name-reference review; neither profile can be selected automatically')


def check_actions(binding,actions):
    for action in actions:
        # A new retirement may reaffirm the old decision. Names, ability and even
        # release must not silently repurpose the rejected PLAYER identity.
        if action['operation'] in ('club-name','manager'):continue
        record=binding['records'].get(str(action['uid'])) if binding else None
        if action['operation']!='retirement' or record and record['status']=='HISTORICAL_IDENTITY_REVIEW':
            require_selectable(binding,action['uid'])


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--approval',required=True);p.add_argument('--classic-index',required=True)
    p.add_argument('--ext-index',required=True);p.add_argument('--lineage',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();result=prepare(a.approval,dict(CLASSIC=a.classic_index,EXT=a.ext_index),a.lineage,a.output)
    print(json.dumps(dict(status='SOURCE_BOUND_HISTORICAL_DECISIONS_NOT_DATABASE_EDITS',pairs=len(result['pairs']),
                          identity_review_pairs=len(result['identity_review_pairs']),native_writes=0)))


if __name__=='__main__':main()
