"""Explicit isolated native transfer probe, never a release/import command."""
from contextlib import closing
from datetime import date
import json
from pathlib import Path
import shutil
import sqlite3
import subprocess
import native_export as ne
import relation_index as ri
import workbench as wb


def validate_actions(actions):
    required={'action_id','uid','expected_owner_uid','target_uid','effective_date_fm'}
    if not actions:raise ValueError('Empty action batch')
    ids=set();uids=set()
    for action in actions:
        if set(action)!=required or not isinstance(action['action_id'],str) or not action['action_id'].strip():raise ValueError('Unsupported action schema')
        for field in ('uid','expected_owner_uid','target_uid'):
            if type(action[field]) is not int or not 0<action[field]<2147483647:raise ValueError('Invalid typed UID')
        if action['uid'] in uids or action['action_id'] in ids:raise ValueError('Duplicate batch action/player')
        ids.add(action['action_id']);uids.add(action['uid'])
        when=date.fromisoformat(action['effective_date_fm'])
        if not 1900<=when.year<=2100 or action['expected_owner_uid']==action['target_uid']:raise ValueError('Invalid transfer date or same owner')


def preflight(preview,action):
    if preview['review_reasons'] or preview['all_loans'] or preview['future_transfers'] or preview['retirement']:
        raise ValueError('Technical owned-player transfer needs a fully verified uncomplicated pre-state')
    if preview['ownership']['Status']!='TYPED_OWNER_ONE_CONTRACT' or int(preview['ownership']['OwnerTeamUIDVerified'])!=action['expected_owner_uid']:
        raise ValueError('Expected contracting owner differs')
    roster=preview['roster_memberships']
    if len(roster)!=1 or int(roster[0]['TeamUID'])!=action['expected_owner_uid']:raise ValueError('Roster owner relation requires review')
    expiry=preview['ownership']['ContractEndDateFM']
    if not expiry or date.fromisoformat(expiry)<date.fromisoformat(action['effective_date_fm']):raise ValueError('Contract expiry requires review')


def execute(relation_index,actions,new_run):
    validate_actions(actions)
    new_run=Path(new_run).resolve()
    if new_run.exists():raise ValueError('Probe run must be new')
    with closing(sqlite3.connect(Path(relation_index).resolve().as_uri()+'?mode=ro',uri=True)) as conn:
        meta=dict(conn.execute('SELECT key,value FROM metadata'))
    proof=json.loads((Path(meta['export'])/'provenance.json').read_text(encoding='utf-8'))
    source=Path(proof['source'])
    if source==new_run or source in new_run.parents:raise ValueError('Probe must stay outside protected source')
    seen=set()
    previews=ri.inspect_many(relation_index,[(a['uid'],a['effective_date_fm']) for a in actions])
    for action,preview in zip(actions,previews):
        uid=action['uid']
        if uid in seen:raise ValueError('Duplicate player action')
        seen.add(uid)
        preflight(preview,action)
    before=wb.inventory(source)
    if before!=proof['files']:raise ValueError('Protected source changed')
    return run_preflighted(source,before,actions,new_run,'transfer')


def run_preflighted(source,before,actions,new_run,operation,name_plan=None,club_name_plan=None,manager_plan=None,source_team_plan=None):
    source,new_run=Path(source).resolve(),Path(new_run).resolve()
    if (wb.HERE/'runs').resolve() not in new_run.parents or new_run.exists() or source==new_run or source in new_run.parents:
        raise ValueError('Expected new technical probe under Workbench/runs outside source')
    if wb.inventory(source)!=before:raise ValueError('Protected source changed before native run')
    new_run.mkdir(parents=True)
    plan=dict(schema=1,purpose='TECHNICAL_FIXTURE_NOT_FOR_RELEASE',source=str(source),source_pins=before,
              native_output=str(new_run/'native-output'),actions=actions,operation=operation)
    if name_plan is not None:plan['name_plan']=name_plan
    if club_name_plan is not None:plan['club_name_plan']=club_name_plan
    if manager_plan is not None:plan['manager_plan']=manager_plan
    if source_team_plan is not None:plan['source_team_plan']=source_team_plan
    wb.dump_new(new_run/'plan.json',plan)
    binary=ne.build('WorkbenchBatch')
    with (new_run/'native.log').open('x',encoding='utf-8') as log:
        completed=subprocess.run([str(binary),str(new_run/'plan.json')],stdout=log,stderr=subprocess.STDOUT)
    if completed.returncode:raise RuntimeError((new_run/'native.log').read_text(encoding='utf-8'))
    if wb.inventory(source)!=before:raise ValueError('Source changed during probe')
    output=new_run/'database-fixture'
    marker='WORKBENCH_TECHNICAL_FIXTURE.json'
    shutil.copytree(source,output,ignore=lambda folder,names:[marker] if Path(folder).resolve()==source and marker in names else [])
    if (source/marker).exists():
        import uuid
        history=output/'fixture_history';history.mkdir(exist_ok=True)
        shutil.copyfile(source/marker,history/('parent-'+uuid.uuid4().hex+'.json'))
    for name in ('people_db.dat','server_db.dat'):shutil.copyfile(new_run/'native-output'/name,output/name)
    if name_plan is not None or club_name_plan is not None:shutil.copyfile(new_run/'native-output/client_db.dat',output/'client_db.dat')
    if club_name_plan is not None:shutil.copyfile(new_run/'native-output/lang_db.dat',output/'lang_db.dat')
    # Fixture is deliberately outside the game's db folder; copied legacy reports
    # are not approval of the newly changed fixture.
    wb.dump_new(output/'WORKBENCH_TECHNICAL_FIXTURE.json',dict(status='NOT_FOR_GAME_OR_RELEASE',source=str(source),plan_sha256=wb.digest(new_run/'plan.json')))
    ne.export(output,new_run/'independent-export')
    result=dict(status='NATIVE_PROBE_WRITTEN_PENDING_SEMANTIC_READBACK',rows=len(actions),source_unchanged=wb.inventory(source)==before,
                source=str(source),fixture=str(output),native_writer_sha256=wb.digest(binary),SI='PENDING',new_career='PENDING',release_approved=False)
    wb.dump_new(new_run/'RESULT.json',result)
    return result
