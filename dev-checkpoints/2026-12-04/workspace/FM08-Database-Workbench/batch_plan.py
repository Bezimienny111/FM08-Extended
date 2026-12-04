"""Pinned paired mixed-operation plans. Technical fixtures, not production imports."""
import argparse
from contextlib import closing
import hashlib
import json
from pathlib import Path
import sqlite3
import ability_fixture as af
import name_fixture as nf
import retirement_fixture as ret
import club_names as cn
import manager_plan as mp
import movement_compound as mc
import relation_snapshot as rs
import loan_fixture as lf
import release_fixture as rf
import relation_index as ri
import transfer_fixture as tf
import transfer_team_gate as tg
import duplicate_decisions as dd
import workbench as wb

PURPOSE='TECHNICAL_FIXTURE_NOT_FOR_RELEASE'
OPERATIONS={'transfer','release','loan','loan-update','loan-return','ability','names','retirement','club-name','manager','transfer-loan','loan-return-transfer','loan-return-release','loan-return-transfer-loan','loan-return-loan'}


def value_hash(value):return hashlib.sha256(json.dumps(value,ensure_ascii=False,sort_keys=True,separators=(',',':')).encode('utf-8')).hexdigest()


def ordered_actions(actions):
    if not actions:raise ValueError('Empty mixed batch')
    by_id={};uids=set();new_loan_ids=set()
    for action in actions:
        if not isinstance(action,dict) or action.get('operation') not in OPERATIONS:raise ValueError('Unsupported mixed operation')
        key=action.get('action_id')
        if not isinstance(key,str) or not key.strip() or key in by_id:raise ValueError('Missing/duplicate action identity')
        uid=action.get('uid')
        if type(uid) is not int or not 0<uid<2147483647:raise ValueError('Invalid explicit player UID')
        # Multiple moves of one player need the chronological state planner, still pending.
        subject=('CLUB' if action['operation']=='club-name' else 'PLAYER',uid)
        if subject in uids:raise ValueError('Repeated player requires chronological dependency planning' if subject[0]=='PLAYER' else 'Repeated CLUB rename requires review')
        if not isinstance(action.get('depends_on'),list) or any(not isinstance(d,str) for d in action['depends_on']):raise ValueError('Explicit dependency list required')
        if len(set(action['depends_on']))!=len(action['depends_on']):raise ValueError('Duplicate action dependency')
        if action['operation'] in ('loan','transfer-loan','loan-return-transfer-loan','loan-return-loan'):
            loan_uid=action.get('loan_record_uid')
            if type(loan_uid) is not int or loan_uid in new_loan_ids:raise ValueError('Missing/duplicate new loan record UID')
            new_loan_ids.add(loan_uid)
        by_id[key]=action;uids.add(subject)
    managers=[terms(a) for a in actions if a['operation']=='manager']
    if managers:mp.validate(managers,[a['uid'] for a in actions if a['operation'] not in ('club-name','manager')])
    result=[];active=set();done=set()
    def visit(key):
        if key not in by_id:raise ValueError('Missing dependency '+key)
        if key in active:raise ValueError('Cyclic dependencies')
        if key in done:return
        active.add(key)
        for parent in by_id[key]['depends_on']:visit(parent)
        active.remove(key);done.add(key);result.append(by_id[key])
    for key in by_id:visit(key)
    return result


def terms(action):return {k:v for k,v in action.items() if k not in ('operation','depends_on')}


def preflight(preview,action):
    operation=action['operation'];data=terms(action)
    if operation=='loan-return-loan':mc.preflight_return_loan(preview,data)
    elif operation=='loan-return-transfer-loan':mc.preflight_return_transfer_loan(preview,data)
    elif operation in mc.RETURN_OPERATIONS:mc.preflight_return(preview,data,operation)
    elif operation=='transfer-loan':mc.preflight(preview,data)
    elif operation=='transfer':tf.validate_actions([data]);tf.preflight(preview,data)
    elif operation=='release':rf.validate_actions([data]);rf.preflight(preview,data)
    elif operation=='ability':af.preflight(preview,data)
    elif operation=='names':nf.preflight(preview,data)
    elif operation=='retirement':ret.preflight(preview,data)
    else:
        if type(data.get('expected_owner_uid')) is not int or not 0<data['expected_owner_uid']<2147483647:raise ValueError('Invalid owner UID')
        lf.preflight(preview,data,operation)


def projected_after(preview,a):
    if a['operation']=='loan-return-loan':
        return dict(uid=a['uid'],contract_owner_uid=a['expected_owner_uid'],playing_club_uid=a['target_uid'],
                    employment='EXISTING_CONTRACT_PRESERVED',loan_change='REMOVE_EXACT_BASELINE_ROW_AND_ADD_NEW_EXPLICIT_TERMS',person_created=False)
    if a['operation']=='loan-return-transfer-loan':
        return dict(uid=a['uid'],contract_owner_uid=a['owner_target_uid'],playing_club_uid=a['target_uid'],
                    employment='EXISTING_CONTRACT_PRESERVED',loan_change='REMOVE_EXACT_BASELINE_ROW_AND_ADD_NEW_EXPLICIT_TERMS',person_created=False)
    if a['operation'] in mc.RETURN_OPERATIONS:
        target=a['target_uid'] if a['operation']=='loan-return-transfer' else -1
        return dict(uid=a['uid'],contract_owner_uid=target,playing_club_uid=target,employment='EXISTING_CONTRACT_PRESERVED' if target>0 else 'FREE_ACTIVE',loan_change='REMOVE_EXACT_BASELINE_ROW',person_created=False)
    if a['operation']=='transfer-loan':return dict(uid=a['uid'],contract_owner_uid=a['owner_target_uid'],playing_club_uid=a['target_uid'],employment='EXISTING_CONTRACT_PRESERVED',loan_change='NEW_EXPLICIT_TERMS',person_created=False)
    if a['operation']=='club-name':return dict(club_uid=a['uid'],name=a['name'],short_name=a['short_name'],identity_history_kits='UNCHANGED',languages=20)
    if a['operation']=='retirement':
        return dict(uid=a['uid'],contract_owner_uid=-1,playing_club_uid=-1,retirement_date_fm=a['effective_date_fm'],
                    loans='SELECTED_PLAYER_REMOVED',future_transfers='SELECTED_PLAYER_REMOVED',roster='SELECTED_PLAYER_REMOVED',person_created=False)
    if a['operation']=='names':
        return dict(uid=a['uid'],names={k:a.get(k,v) for k,v in a['expected_names'].items()},
                    field_scope='THREE_NAME_REFERENCES_AND_SHARED_NAME_TABLE_DELTAS',person_created=False,
                    employment='UNCHANGED',wages='UNCHANGED',ca_pa='UNCHANGED')
    if a['operation']=='ability':
        return dict(uid=a['uid'],ca=a['ca'],pa=a['pa'],field_scope='TWO_TYPED_ABILITY_WORDS_ONLY',
                    employment='UNCHANGED',wages='UNCHANGED',attributes='UNCHANGED',person_created=False,
                    effective_date_semantics='SNAPSHOT_TRANSFORMATION_NOT_SCHEDULED_EVENT')
    owner=-1 if a['operation']=='release' else a['target_uid'] if a['operation']=='transfer' else a['expected_owner_uid']
    playing=a['target_uid'] if a['operation'] in ('loan','loan-update') else owner
    return dict(uid=a['uid'],contract_owner_uid=owner,playing_club_uid=playing,
                employment='FREE_ACTIVE' if a['operation']=='release' else 'EXISTING_CONTRACT_PRESERVED',
                loan_change=a['operation'] if a['operation'].startswith('loan') else 'UNCHANGED_EMPTY',
                ca=preview['player']['CA'],pa=preview['player']['PA'],retirement='UNCHANGED_NONE',person_created=False,
                effective_date_semantics='SNAPSHOT_TRANSFORMATION_NOT_SCHEDULED_EVENT')


def branch(index,registered,actions):
    index=Path(index).resolve();index_hash=wb.digest(index)
    with closing(sqlite3.connect(index.as_uri()+'?mode=ro',uri=True)) as db:
        meta=dict(db.execute('SELECT key,value FROM metadata'))
        if not meta.get('export'):
            raise ValueError('Mixed batch requires a relation index; player-only lookup indexes cannot plan database changes')
        proof_path=Path(meta['export'])/'provenance.json'
        proof=json.loads(proof_path.read_text(encoding='utf-8'))
        teams={int(r['TeamUID']):r for r in (json.loads(x[0]) for x in db.execute('SELECT data FROM clubs ORDER BY seq'))}
    if Path(proof['source']).resolve()!=Path(registered['path']).resolve() or proof['files']!=registered['files']:raise ValueError('Index does not match registered own source')
    player_actions=[a for a in actions if a['operation'] not in ('club-name','manager')]
    requests=[(a['uid'],a.get('start_date_fm',a.get('effective_date_fm'))) for a in player_actions]
    previews=ri.inspect_many(index,requests,registered['files']) if requests else [];previews={a['action_id']:p for a,p in zip(player_actions,previews)};rows=[]
    for a in actions:
        if a['operation']=='manager':
            rows.append(dict(action_id=a['action_id'],expected_before=None,expected_after=None));continue
        if a['operation']=='club-name':
            cn.validate(terms(a))
            if a['uid'] not in teams:raise ValueError('Club-name TEAM UID absent from source')
            rows.append(dict(action_id=a['action_id'],expected_before=None,expected_after=projected_after(None,a)));continue
        p=previews[a['action_id']]
        preflight(p,a)
        if a['operation'] in ('transfer-loan','loan-return-transfer-loan') and a['owner_target_uid'] not in teams:raise ValueError('New owner TEAM UID absent from source')
        if 'target_uid' in a and a['target_uid'] not in teams:raise ValueError('Target TEAM UID absent from source')
        rows.append(dict(action_id=a['action_id'],expected_before=p,expected_after=projected_after(p,a)))
    if wb.digest(index)!=index_hash:raise ValueError('Relation index changed during batch preparation')
    return dict(source=str(Path(proof['source']).resolve()),source_pins=proof['files'],index=str(index),index_sha256=index_hash,
                export=meta['export'],export_provenance_sha256=wb.digest(proof_path),rows=rows)


def prepare(registry,indexes,lineage,batch_id,actions,output=None,name_snapshots=None,club_name_snapshots=None,manager_snapshots=None,manager_name_snapshots=None,team_models=None):
    if not lineage or not batch_id or set(indexes)!={'CLASSIC','EXT'}:raise ValueError('Explicit lineage, batch identity and both variants required')
    actions=ordered_actions(actions);registry=Path(registry).resolve();source_registry=json.loads(registry.read_text(encoding='utf-8'))
    if source_registry.get('schema')!=1:raise ValueError('Unsupported source registry')
    selected={}
    for source in source_registry['sources']:
        if source['lineage']==lineage:
            if source['variant'] in selected:raise ValueError('Duplicate registered variant')
            selected[source['variant']]=source
    if set(selected)!={'CLASSIC','EXT'} or Path(selected['CLASSIC']['path']).resolve()==Path(selected['EXT']['path']).resolve():raise ValueError('Distinct registered CLASSIC/EXT sources required')
    reviews=json.loads((wb.HERE/'config/identity_reviews.json').read_text(encoding='utf-8'))
    for a in actions:
        if a['operation']!='club-name' and any(r['lineage']==lineage and r['uid']==a['uid'] for r in reviews['blocked']):raise ValueError('Unresolved identity decision '+str(a['uid']))
    duplicate_bindings={variant:dd.bind(lineage,selected[variant]['files']) for variant in ('CLASSIC','EXT')}
    for binding in duplicate_bindings.values():dd.check_actions(binding,actions)
    branches={variant:branch(indexes[variant],selected[variant],actions) for variant in ('CLASSIC','EXT')}
    for variant,b in branches.items():b['duplicate_policy']=duplicate_bindings[variant]
    if tg.destinations(actions):
        if not team_models or set(team_models)!={'CLASSIC','EXT'}:raise ValueError('Both own source TEAM models required for new destinations')
        for variant,b in branches.items():b['destination_team_plan']=tg.bind(team_models[variant],b['source'],b['source_pins'],actions)
    elif team_models:raise ValueError('Destination TEAM models without destination actions')
    if any(a['operation']=='names' for a in actions):
        if not name_snapshots or set(name_snapshots)!={'CLASSIC','EXT'}:raise ValueError('Both own source-bound NAME snapshots required')
        for variant in ('CLASSIC','EXT'):branches[variant]['name_plan']=nf.bind(name_snapshots[variant],branches[variant],actions)
        nf.allocate_pair(branches)
        for b in branches.values():nf.expected_tables(b['source'],b['name_plan'])
    elif name_snapshots:raise ValueError('NAME snapshots without NAME actions')
    if any(a['operation']=='club-name' for a in actions):
        if not club_name_snapshots or set(club_name_snapshots)!={'CLASSIC','EXT'}:raise ValueError('Both own CLUB name snapshots required')
        for variant,b in branches.items():
            b['club_name_plan']=cn.bind(club_name_snapshots[variant],b,actions)
            families={f['uid']:f for f in b['club_name_plan']['families']}
            for a,row in zip(actions,b['rows']):
                if a['operation']=='club-name':
                    f=families[a['uid']];row['expected_before']=dict(kind='CLUB',uid=a['uid'],english_names=f['english_before'],embedded_names=f['embedded_before'])
    elif club_name_snapshots:raise ValueError('CLUB snapshots without CLUB actions')
    manager_actions=[terms(a) for a in actions if a['operation']=='manager']
    if manager_actions:
        if not manager_snapshots or set(manager_snapshots)!={'CLASSIC','EXT'}:raise ValueError('Both source-bound manager snapshots required')
        manager=mp.prepare(registry,manager_snapshots,manager_actions,name_snapshots=manager_name_snapshots)
        for variant,b in branches.items():
            bound=manager['branches'][variant]
            if bound['source']!=b['source'] or bound['source_files']!=b['source_pins']:raise ValueError('Mixed manager source branch mismatch')
            retired={int(r['PersonUID']) for r in rs.records(b['export'],'retirements.csv')}
            if any(a['uid'] in retired or a['expected_target_manager_uid'] in retired for a in manager_actions):raise ValueError('Retired manager requires review')
            b['manager_plan']=bound;moves={m['action_id']:m for m in bound['plan']['moves']}
            for a,row in zip(actions,b['rows']):
                if a['operation']=='manager':
                    m=moves[a['action_id']];row['expected_before']=dict(kind='MANAGER',incoming=m['incoming_before'],displaced=m['displaced_before'])
                    row['expected_after']=m['expected_after']
    elif manager_snapshots or manager_name_snapshots:raise ValueError('Manager snapshots without manager actions')
    for c,e in zip(branches['CLASSIC']['rows'],branches['EXT']['rows']):
        def protected(row):
            if row['expected_before'].get('kind')=='CLUB':return row['expected_before']
            if row['expected_before'].get('kind')=='MANAGER':
                return {k:mp.semantic_person(v) for k,v in row['expected_before'].items() if k!='kind'}
            p=row['expected_before'];return ([p['player'][k] for k in ('UID','FirstName','LastName','CommonName','BirthDateFM','CA','PA')],p['ownership']['OwnerTeamUIDVerified'],p['ownership']['WeeklyWageRaw'],p['ownership']['ContractEndDateFM'],p['all_loans'],p['future_transfers'])
        if protected(c)!=protected(e):raise ValueError('Selected paired pre-state differs; decision required: '+c['action_id'])
    plan=dict(schema=1,purpose=PURPOSE,status='PREPARED_TECHNICAL_NOT_APPROVED_FOR_PRODUCTION',batch_id=batch_id,lineage=lineage,
              registry=str(registry),registry_sha256=wb.digest(registry),identity_reviews_sha256=wb.digest(wb.HERE/'config/identity_reviews.json'),
              actions=actions,branches=branches,approval=dict(status='TECHNICAL_NOT_USER_APPROVAL'),all_prechecks_before_write=True)
    if output is not None:
        output=Path(output).resolve()
        if any(output==Path(b['source']) or Path(b['source']) in output.parents for b in branches.values()):raise ValueError('Plan must stay outside protected sources')
        wb.dump_new(output,plan)
    return plan


def check(path):
    path=Path(path).resolve();plan=json.loads(path.read_text(encoding='utf-8'))
    if plan.get('schema')!=1 or plan.get('purpose')!=PURPOSE:raise ValueError('Unsupported technical package')
    kwargs={}
    if any(a.get('operation')=='names' for a in plan['actions']):kwargs['name_snapshots']={k:v['name_plan']['snapshot'] for k,v in plan['branches'].items()}
    if any(a.get('operation')=='club-name' for a in plan['actions']):kwargs['club_name_snapshots']={k:v['club_name_plan']['snapshot'] for k,v in plan['branches'].items()}
    if any(a.get('operation')=='manager' for a in plan['actions']):kwargs['manager_snapshots']={k:v['manager_plan']['snapshot'] for k,v in plan['branches'].items()}
    names={k:v['manager_plan']['name_comparison']['snapshot'] for k,v in plan['branches'].items() if 'name_comparison' in v.get('manager_plan',{})}
    if names:kwargs['manager_name_snapshots']=names
    if tg.destinations(plan['actions']):
        if any('destination_team_plan'not in b for b in plan['branches'].values()):raise ValueError('Current destination TEAM evidence required; regenerate old mixed plan')
        kwargs['team_models']={k:v['destination_team_plan']['model']for k,v in plan['branches'].items()}
    rebuilt=prepare(plan['registry'],{k:v['index'] for k,v in plan['branches'].items()},plan['lineage'],plan['batch_id'],plan['actions'],**kwargs)
    if rebuilt!=plan:raise ValueError('Package plan/inputs/pre-state changed; prepare a new version')
    return plan


def main():
    p=argparse.ArgumentParser(description=__doc__);commands=p.add_subparsers(dest='command',required=True)
    a=commands.add_parser('prepare');a.add_argument('--registry',required=True);a.add_argument('--classic-index',required=True);a.add_argument('--ext-index',required=True)
    a.add_argument('--lineage',required=True);a.add_argument('--batch-id',required=True);a.add_argument('--actions',required=True);a.add_argument('--output',required=True)
    a.add_argument('--classic-names');a.add_argument('--ext-names')
    a.add_argument('--classic-club-names');a.add_argument('--ext-club-names')
    a.add_argument('--classic-managers');a.add_argument('--ext-managers')
    a.add_argument('--classic-manager-names');a.add_argument('--ext-manager-names')
    a.add_argument('--classic-teams');a.add_argument('--ext-teams')
    a=commands.add_parser('check');a.add_argument('--plan',required=True)
    a=p.parse_args()
    if a.command=='prepare':
        snapshots=dict(CLASSIC=a.classic_names,EXT=a.ext_names) if a.classic_names or a.ext_names else None
        clubs=dict(CLASSIC=a.classic_club_names,EXT=a.ext_club_names) if a.classic_club_names or a.ext_club_names else None
        managers=dict(CLASSIC=a.classic_managers,EXT=a.ext_managers) if a.classic_managers or a.ext_managers else None
        manager_names=dict(CLASSIC=a.classic_manager_names,EXT=a.ext_manager_names) if a.classic_manager_names or a.ext_manager_names else None
        teams=dict(CLASSIC=a.classic_teams,EXT=a.ext_teams) if a.classic_teams or a.ext_teams else None
        plan=prepare(a.registry,dict(CLASSIC=a.classic_index,EXT=a.ext_index),a.lineage,a.batch_id,json.loads(Path(a.actions).read_text(encoding='utf-8')),a.output,snapshots,clubs,managers,manager_names,teams)
    else:plan=check(a.plan)
    print(json.dumps(dict(status=plan['status'],actions=len(plan['actions']),variants=list(plan['branches']),native_writes=0),indent=2))


if __name__=='__main__':main()
