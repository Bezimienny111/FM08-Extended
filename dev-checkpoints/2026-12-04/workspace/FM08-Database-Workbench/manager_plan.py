"""Explicit source-bound manager moves; read-only plans, no database writer."""
import argparse
from datetime import date, timedelta
import hashlib
import json
from pathlib import Path
import struct
import manager_snapshot as ms
import manager_names as mn
import native_export as ne
import workbench as wb

FIELDS={'action_id','uid','expected_owner_uid','target_uid','expected_target_manager_uid',
        'expected_weekly_wage_raw','expected_joined_date_fm','expected_end_date_fm',
        'weekly_wage_raw','joined_date_fm','end_date_fm','displaced_action'}


def fm_date(value):
    if not isinstance(value,str):raise ValueError('Explicit FM date string required')
    result=date.fromisoformat(value)
    if result.isoformat()!=value or not 1900<=result.year<=2100:raise ValueError('Bounded canonical FM date required')
    return result


def validate(actions,other_person_uids=()):
    if not isinstance(actions,list) or not actions:raise ValueError('Nonempty explicit manager actions required')
    keys=set();incoming=set();targets=set();displaced=set()
    for a in actions:
        if not isinstance(a,dict) or set(a)!=FIELDS:raise ValueError('Exact explicit manager action schema required')
        if not isinstance(a['action_id'],str) or not a['action_id'].strip() or a['action_id'] in keys:raise ValueError('Unique manager action identity required')
        for field in ('uid','expected_owner_uid','target_uid'):
            if type(a[field]) is not int or not 0<a[field]<2147483647:raise ValueError('Positive existing manager/TEAM UID required')
        if a['target_uid']==a['expected_owner_uid']:raise ValueError('Same-club manager no-op requires no reassignment')
        old=a['expected_target_manager_uid']
        if type(old) is not int or not (old==-1 or 0<old<2147483647) or old==a['uid']:raise ValueError('Explicit incumbent UID or vacant -1 required')
        if a['uid'] in incoming or a['target_uid'] in targets or old>0 and old in displaced:raise ValueError('Overlapping manager moves require chronological review')
        for f in ('weekly_wage_raw','expected_weekly_wage_raw'):
            if type(a[f]) is not int or not 0<=a[f]<=2147483647:raise ValueError('Explicit bounded native weekly wage required')
        for prefix in ('','expected_'):
            if fm_date(a[prefix+'end_date_fm'])<fm_date(a[prefix+'joined_date_fm']):raise ValueError('Manager contract ends before joining')
        if a['displaced_action']!=('RELEASE_CONTRACT' if old>0 else 'VACANT'):raise ValueError('Explicit incumbent release or vacant decision required')
        keys.add(a['action_id']);incoming.add(a['uid']);targets.add(a['target_uid'])
        if old>0:displaced.add(old)
    if incoming&displaced:raise ValueError('Incoming manager also displaced; chronological composition required')
    if (incoming|displaced)&set(other_person_uids):raise ValueError('Manager/PLAYER share PERSON namespace; overlapping actions require review')


def short_date(raw,at):
    day,year=struct.unpack_from('<HH',raw,at)
    if not 1900<=year<=2100 or day>=date(year,12,31).timetuple().tm_yday:raise ValueError('Invalid native manager short date')
    return (date(year,1,1)+timedelta(days=day)).isoformat()


def draft(report,records,actions,other_person_uids=()):
    validate(actions,other_person_uids)
    teams={t['TeamUid']:t for t in report['Teams']};heads={h['Uid']:h for h in report['Heads']}
    by_index={h['PersonIndex']:h for h in report['Heads']};moves=[];used_teams=set()
    def supported(uid,team):
        h=heads.get(uid)
        if h is None or h['PersonType']!=1 or h['Profile'] is None or h['Role']!=16 or h['OwnerTeamIndex']!=team['TeamIndex'] or team['ManagerPersonIndex']!=h['PersonIndex']:
            raise ValueError('Current typed type1 head ownership requires review: '+str(uid))
        if h['ContractBytes']!=65:raise ValueError('Manager contract layout requires explicit supported template review')
        raw=records[uid];r=h['Profile']['Record'];con=r['ContractOffset']-h['RecordStart'];own=h['OwnerOffset']-h['RecordStart']
        if con!=own+28 or con<0 or con+65>len(raw)-8 or raw[con] not in (0,5) or raw[con+24]!=0 or raw[own+27]!=1 or struct.unpack_from('<i',raw,con+26)[0]!=h['PersonIndex']:
            raise ValueError('Manager typed contract PERSON/prefix differs')
        wage=struct.unpack_from('<i',raw,con+35)[0]
        if wage!=r['WeeklyWage']:raise ValueError('Manager wage raw source differs')
        return h,dict(uid=uid,person_index=h['PersonIndex'],owner_team_uid=team['TeamUid'],
                      joined_date_fm=short_date(raw,own+5),end_date_fm=short_date(raw,con+39),weekly_wage_raw=wage,
                      ca=h['Profile']['CurrentAbility'],pa=h['Profile']['PotentialAbility'],attributes=h['Profile']['Attributes'],
                      record_sha256=h['RecordSha256'],source_start=h['RecordStart'],source_footer=h['RecordFooter'])
    for a in actions:
        if a['expected_owner_uid'] not in teams or a['target_uid'] not in teams:raise ValueError('Snapshot lacks requested source/target TEAM')
        origin,target=teams[a['expected_owner_uid']],teams[a['target_uid']]
        # A move vacates its origin. Do not silently compose another move into it.
        if {origin['TeamUid'],target['TeamUid']}&used_teams:raise ValueError('Shared source/target TEAM requires chronological planning')
        used_teams.update((origin['TeamUid'],target['TeamUid']))
        h,before=supported(a['uid'],origin)
        if (before['joined_date_fm'],before['end_date_fm'],before['weekly_wage_raw'])!=(a['expected_joined_date_fm'],a['expected_end_date_fm'],a['expected_weekly_wage_raw']):raise ValueError('Expected manager contract terms differ')
        incumbent=by_index.get(target['ManagerPersonIndex']);actual=incumbent['Uid'] if incumbent is not None else -1
        if target['ManagerPersonIndex']>=0 and incumbent is None:raise ValueError('Target head public UID unresolved')
        if actual!=a['expected_target_manager_uid']:raise ValueError('Expected target incumbent differs')
        displaced=None
        if incumbent is not None:_,displaced=supported(actual,target)
        if h['PersonIndex'] in origin['Staff'] or h['PersonIndex'] in target['Staff']:raise ValueError('Incoming head also in ordinary staff list; review required')
        after=dict(uid=a['uid'],owner_team_uid=a['target_uid'],person_index=h['PersonIndex'],
                   weekly_wage_raw=a['weekly_wage_raw'],joined_date_fm=a['joined_date_fm'],end_date_fm=a['end_date_fm'],
                   ca_pa_attributes='PRESERVE_EXACT',person_creation=False)
        removed=[] if displaced is None else [r for r in report['Confidence']['Rows'] if r['PersonIndex']==displaced['person_index']]
        moves.append(dict(action_id=a['action_id'],incoming_before=before,displaced_before=displaced,expected_after=after,
                          origin_head_after=-1,target_head_after=h['PersonIndex'],confidence_rows_to_remove=removed,
                          contract_terms_explicit=True,retirement_review='REQUIRED_BEFORE_NATIVE_WRITE'))
    return dict(status='READ_ONLY_MANAGER_PLAN_NATIVE_ADAPTER_PENDING',moves=moves,
                no_new_persons=True,no_implicit_contract_terms=True,confidence_snapshot=report['Confidence'],
                native_write_ready=False,SI='PENDING',new_career='PENDING',production_approved=False)


def bind(snapshot,registered,actions,name_snapshot=None):
    path=Path(snapshot).resolve();result=json.loads(path.read_text(encoding='utf-8'));source=Path(registered['path']).resolve()
    report_path=path.parent/'native/managers.json';request=path.parent/'request.json'
    if result.get('status')!='PASS_SOURCE_BOUND_SCOPED_MANAGER_READ_ONLY' or Path(result['source']).resolve()!=source or result['source_files']!=registered['files']:
        raise ValueError('Manager snapshot must bind the matching own registered source')
    if wb.digest(report_path)!=result['native_report_sha256'] or wb.digest(request)!=result['request_sha256'] or wb.digest(Path(ms.__file__))!=result['reader_sha256'] or wb.digest(ne.build('ReadOnlyManagers'))!=result['native_binary_sha256']:
        raise ValueError('Manager snapshot report/request/producer changed')
    req=json.loads(request.read_text(encoding='utf-8'));teams=result['team_uids']
    if req['purpose']!='READ_ONLY_MANAGER_SNAPSHOT' or Path(req['source']).resolve()!=source or req['team_uids']!=teams:raise ValueError('Manager snapshot request differs')
    if wb.inventory(source)!=registered['files']:raise ValueError('Manager registered source changed')
    report=json.loads(report_path.read_text(encoding='utf-8-sig'));ms.verify(source,report,teams)
    ranges=ms.merged([(h['RecordStart'],h['RecordFooter']+8) for h in report['Heads']]);blocks=dict(ms.ns.read_ranges(source/'people_db.dat',ranges))
    records={}
    for h in report['Heads']:
        at,end=h['RecordStart'],h['RecordFooter']+8
        begin=next((b for b,data in blocks.items() if b<=at and end<=b+len(data)),None)
        if begin is None:raise ValueError('Manager raw source frame absent')
        records[h['Uid']]=blocks[begin][at-begin:end-begin]
        if hashlib.sha256(records[h['Uid']]).hexdigest().lower()!=h['RecordSha256'].lower():raise ValueError('Manager raw source frame changed')
    planned=draft(report,records,actions)
    names=None
    if name_snapshot is not None:
        tables,names=mn.bind(name_snapshot,registered)
        for move in planned['moves']:
            for key in ('incoming_before','displaced_before'):
                person=move[key]
                if person is None:continue
                identity,references=mn.fingerprint(records[person['uid']],person['uid'],person['person_index'],tables)
                person.update(identity);names['person_references'][str(person['uid'])]=references
    if wb.inventory(source)!=registered['files']:raise ValueError('Manager source changed while binding')
    bound=dict(source=str(source),source_files=registered['files'],snapshot=str(path),snapshot_sha256=wb.digest(path),
               report_sha256=wb.digest(report_path),plan=planned)
    if names is not None:bound['name_comparison']=names
    return bound


def semantic_person(person):
    if person is None:return None
    excluded={'source_start','source_footer'}
    if 'identity_comparison_sha256' in person:
        if 'name_identity' not in person:raise ValueError('Missing manager NAME comparison identities')
        excluded.add('record_sha256')
    return {k:v for k,v in person.items() if k not in excluded}



def prepare(registry,snapshots,actions,output=None,name_snapshots=None):
    registry=Path(registry).resolve();validate(actions)
    if set(snapshots)!={'CLASSIC','EXT'}:raise ValueError('Both source snapshots required')
    if name_snapshots is not None and (set(name_snapshots)!={'CLASSIC','EXT'} or not all(name_snapshots.values())):raise ValueError('Both own source NAME snapshots required for manager comparison')
    if output is not None:
        output=Path(output).resolve()
        if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New Workbench/runs plan required')
    source_registry=json.loads(registry.read_text(encoding='utf-8'));selected={}
    for r in source_registry['sources']:
        if r['lineage']=='FM08dev_TEST_X':
            if r['variant'] in selected:raise ValueError('Duplicate registered source variant')
            if r['required_missing'] or r['source_status']!='MATCHES_POST_SI_SERVER_EVIDENCE':raise ValueError('Source registry admission not proved')
            selected[r['variant']]=r
    if source_registry['schema']!=1 or set(selected)!={'CLASSIC','EXT'} or Path(selected['CLASSIC']['path']).resolve()==Path(selected['EXT']['path']).resolve():raise ValueError('Separate own CLASSIC/EXT sources required')
    reviews=wb.HERE/'config/identity_reviews.json';review_hash=wb.digest(reviews)
    blocked={r['uid'] for r in json.loads(reviews.read_text(encoding='utf-8'))['blocked'] if r['lineage']=='FM08dev_TEST_X'}
    if any(a['uid'] in blocked or a['expected_target_manager_uid'] in blocked for a in actions):raise ValueError('Unresolved incoming/incumbent PERSON identity decision')
    branches={v:bind(snapshots[v],selected[v],actions,None if name_snapshots is None else name_snapshots[v]) for v in ('CLASSIC','EXT')}
    def semantic(branch):
        rows=[]
        for m in branch['plan']['moves']:
            rows.append((semantic_person(m['incoming_before']),semantic_person(m['displaced_before']),m['expected_after']))
        return rows
    if semantic(branches['CLASSIC'])!=semantic(branches['EXT']):raise ValueError('Paired manager identity/terms/attributes differ; review required')
    plan=dict(schema=1,purpose='TECHNICAL_MANAGER_PLAN_NOT_FOR_RELEASE',status='PAIRED_READ_ONLY_PLAN_NATIVE_ADAPTER_PENDING',
              registry=str(registry),registry_sha256=wb.digest(registry),identity_reviews_sha256=review_hash,
              actions=actions,branches=branches,native_write_ready=False)
    if output is not None:wb.dump_new(output,plan)
    return plan


def check(path):
    saved=json.loads(Path(path).read_text(encoding='utf-8'))
    if saved.get('schema')!=1 or saved.get('purpose')!='TECHNICAL_MANAGER_PLAN_NOT_FOR_RELEASE' or saved.get('native_write_ready') is not False:raise ValueError('Not a read-only technical manager plan')
    names={v:b['name_comparison']['snapshot'] for v,b in saved['branches'].items() if 'name_comparison' in b}
    rebuilt=prepare(saved['registry'],{v:b['snapshot'] for v,b in saved['branches'].items()},saved['actions'],name_snapshots=names or None)
    if saved!=rebuilt:raise ValueError('Manager plan/source/producer/pre-state changed; prepare a new plan')
    return saved


if __name__=='__main__':
    import sys
    if len(sys.argv)==3 and sys.argv[1]=='check':
        r=check(sys.argv[2]);print(json.dumps(dict(status=r['status'],actions=len(r['actions']),native_write_ready=False)));sys.exit(0)
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('registry','classic','ext','actions','output'):p.add_argument('--'+name,required=True)
    p.add_argument('--classic-names');p.add_argument('--ext-names')
    a=p.parse_args();names=dict(CLASSIC=a.classic_names,EXT=a.ext_names) if a.classic_names or a.ext_names else None
    r=prepare(a.registry,{'CLASSIC':a.classic,'EXT':a.ext},json.loads(Path(a.actions).read_text(encoding='utf-8')),a.output,name_snapshots=names)
    print(json.dumps(dict(status=r['status'],actions=len(r['actions']),native_write_ready=False)))
