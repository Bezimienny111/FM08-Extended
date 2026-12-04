"""Whole-export and bounded binary oracle for mixed technical fixture plans."""
from collections import Counter
from datetime import date
import itertools
import json
from pathlib import Path
import struct
import relation_snapshot as rs
import verify_release_fixture as release
import workbench as wb
import name_fixture as nf
import retirement_fixture as ret
import club_names as cn
import manager_delta as md


def verify(run,source_export,manager_branch=None):
    run,source_export=Path(run).resolve(),Path(source_export).resolve();output=run/'independent-export'
    plan=json.loads((run/'plan.json').read_text(encoding='utf-8'))
    if plan['purpose']!='TECHNICAL_FIXTURE_NOT_FOR_RELEASE' or plan['operation']!='mixed':raise ValueError('Not a mixed fixture')
    proof,_=rs.verify(source_export);rs.verify(output)
    if proof['files']!=plan['source_pins']:raise ValueError('Wrong mixed source snapshot')
    manager_actions=[a for a in plan['actions'] if a['operation']=='manager']
    if bool(manager_actions)!=(manager_branch is not None):raise ValueError('Composed managers require their separately checked source-bound plan')
    player_actions=[a for a in plan['actions'] if a['operation'] not in ('club-name','manager')];actions={a['uid']:a for a in player_actions}
    if len(actions)!=len(player_actions):raise ValueError('Repeated player requires chronological planning')
    teams={int(r['TeamUID']):r for r in rs.records(source_export,'clubs.csv')};persons={};spans=[];fields=[];players_checked=0
    for old,new in itertools.zip_longest(rs.records(source_export,'players.csv'),rs.records(output,'players.csv')):
        if old is None or new is None or old['UID']!=new['UID']:raise ValueError('Mixed player identity/count changed')
        uid=int(old['UID']);expected=dict(old);players_checked+=1
        if uid in actions:
            a=actions[uid];persons[uid]=int(old['PersonIndex'])
            if a['operation'] in ('transfer','transfer-loan','loan-return-transfer','loan-return-transfer-loan'):expected['ClubIndexCandidate']=teams[a['owner_target_uid'] if a['operation'] in ('transfer-loan','loan-return-transfer-loan') else a['target_uid']]['TeamIndex']
            elif a['operation'] in ('release','loan-return-release') or (a['operation']=='retirement' and a['expected_owner_uid']!=-1):expected['ClubIndexCandidate']='0'
            elif a['operation']=='ability':
                if (int(old['CA']),int(old['PA']))!=(a['expected_ca'],a['expected_pa']):raise ValueError('Ability expected source differs')
                expected.update(CA=str(a['ca']),PA=str(a['pa']))
            elif a['operation']=='names':
                for k,column in nf.CSV_FIELDS.items():
                    if old[column]!=a['expected_names'][k]:raise ValueError('Mixed expected NAME source differs')
                    if k in a:expected[column]=a[k]
        if new!=expected:raise ValueError('Mixed player protected field changed '+str(uid))
    offset_fields={'OwnerFieldOffset','ContractPayloadOffset','PersonStartOffset','PersonFooterOffset'};owners_checked=0
    for old,new in itertools.zip_longest(rs.records(source_export,'ownership.csv'),rs.records(output,'ownership.csv')):
        if old is None or new is None or old['PersonUID']!=new['PersonUID']:raise ValueError('Mixed owner identity/count changed')
        uid=int(old['PersonUID']);expected={k:v for k,v in old.items() if k not in offset_fields}
        if uid in actions:
            a=actions[uid];owners_checked+=1
            if a['operation'] not in ('ability','names') and old['OwnerTeamUIDVerified']!=str(a['expected_owner_uid']):raise ValueError('Mixed expected owner differs')
            if a['operation'] in ('transfer','transfer-loan','loan-return-transfer','loan-return-transfer-loan'):
                owner_target=a['owner_target_uid'] if a['operation'] in ('transfer-loan','loan-return-transfer-loan') else a['target_uid'];t=teams[owner_target];at,payload=int(old['OwnerFieldOffset']),int(old['ContractPayloadOffset']);when=date.fromisoformat(a['effective_date_fm'])
                fields.extend([(at,struct.pack('<i',int(t['TeamIndex']))),(at+5,struct.pack('<HH',when.timetuple().tm_yday-1,when.year)),(payload+31,struct.pack('<i',int(t['FamilyReference'])))])
                expected.update(OwnerTeamIndex=t['TeamIndex'],OwnerFamilyReference=t['FamilyReference'],OwnerTeamUIDVerified=str(owner_target),
                                OwnerTeamUIDCandidates='|'.join(row['TeamUID'] for row in teams.values() if row['FamilyReference']==t['FamilyReference']),RosterTeamUIDs=str(owner_target))
            elif a['operation'] in ('release','loan-return-release') or (a['operation']=='retirement' and a['expected_owner_uid']!=-1):
                spans.append((int(old['OwnerFieldOffset']),int(old['ContractBytes'])))
                expected.update(Status='TYPED_FREE_PLAYER',OwnerTeamIndex='-1',OwnerFamilyReference='-1',OwnerTeamUIDVerified='-1',OwnerTeamUIDCandidates='',RosterTeamUIDs='',ContractCount='0',ContractBytes='0',WeeklyWageRaw='0',ContractEndDateFM='')
            elif a['operation']=='ability':
                start=int(old['PersonStartOffset'])
                if start<16:raise ValueError('Missing typed ability record offset')
                fields.extend([(start+11,struct.pack('<h',a['ca'])),(start+13,struct.pack('<h',a['pa']))])
        if {k:v for k,v in new.items() if k not in offset_fields}!=expected:raise ValueError('Mixed ownership protected field changed '+str(uid))
    if len(persons)!=len(actions) or owners_checked!=len(actions):raise ValueError('Missing mixed player')
    retired_persons={persons[uid] for uid,a in actions.items() if a['operation']=='retirement'}
    if retired_persons:ret.verify_copy(run,plan,retired_persons)
    if any(a['operation']=='names' for a in actions.values()):fields.extend(nf.verify_copy(run,plan))
    club_result=cn.verify_copy(run,plan,any(a['operation']=='names' for a in actions.values())) if 'club_name_plan' in plan else None
    manager_edits=md.expected(manager_branch,manager_actions,source_export)[0] if manager_actions else []
    removed=release.verify_people(Path(plan['source'])/'people_db.dat',run/'database-fixture/people_db.dat',spans,fields,manager_edits)
    def roster(folder):return Counter((int(r['PersonIndex']),int(r['TeamUID'])) for r in rs.records(folder,'rosters.csv'))
    expected_roster=roster(source_export);delta=Counter()
    for uid,a in actions.items():
        if a['operation'] in ('transfer','transfer-loan','loan-return-transfer','loan-return-transfer-loan','release','loan-return-release') or (a['operation']=='retirement' and a['expected_owner_uid']!=-1):
            old=(persons[uid],a['expected_owner_uid'])
            if expected_roster[old]!=1:raise ValueError('Mixed old roster differs')
            expected_roster.pop(old);delta[a['expected_owner_uid']]-=1
            if a['operation'] in ('transfer','transfer-loan','loan-return-transfer','loan-return-transfer-loan'):
                target=a['owner_target_uid'] if a['operation'] in ('transfer-loan','loan-return-transfer-loan') else a['target_uid'];expected_roster[(persons[uid],target)]+=1;delta[target]+=1
    if roster(output)!=expected_roster:raise ValueError('Mixed exact roster delta differs')
    expected_teams=list(teams.values())
    for team in expected_teams:team['RosterCount']=str(int(team['RosterCount'])+delta[int(team['TeamUID'])])
    if list(rs.records(output,'clubs.csv'))!=expected_teams:raise ValueError('Mixed unrelated TEAM fields changed')
    old_loans=list(rs.records(source_export,'loans.csv'));expected_loans=[dict(row) for row in old_loans];removed_rows=set()
    for uid,a in actions.items():
        op=a['operation']
        if op in ('loan-update','loan-return','loan-return-transfer','loan-return-release','loan-return-transfer-loan','loan-return-loan'):
            row=expected_loans[a['expected_loan_record_index']]
            if row['PersonIndex']!=str(persons[uid]) or row['LoanRecordUID']!=str(a['expected_loan_uid']):raise ValueError('Mixed loan pre-state differs')
            if op in ('loan-return','loan-return-transfer','loan-return-release','loan-return-transfer-loan','loan-return-loan'):
                removed_rows.add(a['expected_loan_record_index'])
                if op not in ('loan-return-transfer-loan','loan-return-loan'):continue
        if op in ('loan','loan-update','transfer-loan','loan-return-transfer-loan','loan-return-loan'):
            if op in ('loan','transfer-loan','loan-return-transfer-loan','loan-return-loan'):
                row=dict(LoanRecordIndex=str(len(expected_loans)),LoanRecordUID=str(a['loan_record_uid']),PersonIndex=str(persons[uid]),OptionsRaw='0');expected_loans.append(row)
            t=teams[a['target_uid']]
            row.update(DestinationTeamIndex=t['TeamIndex'],DestinationTeamUID=str(a['target_uid']),StartDateFM=a['start_date_fm'],EndDateFM=a['end_date_fm'],
                       OptionsRaw=str((int(row['OptionsRaw'])&~4)|(4 if a['can_recall'] else 0)),SquadNumberRaw=str(a['squad_number']),FeeToBuyRaw=str(a['fee_to_buy_raw']),WageContributionRaw=str(a['wage_contribution']))
    expected_loans=[row for i,row in enumerate(expected_loans) if i not in removed_rows and int(row['PersonIndex']) not in retired_persons]
    for i,row in enumerate(expected_loans):row['LoanRecordIndex']=str(i)
    if list(rs.records(output,'loans.csv'))!=expected_loans:raise ValueError('Mixed exact loan terms/count/order differ')
    if retired_persons:
        expected_future=[dict(row) for row in rs.records(source_export,'future-transfers.csv') if int(row['PersonIndex']) not in retired_persons]
        for i,row in enumerate(expected_future):row['RecordIndex']=str(i)
        if list(rs.records(output,'future-transfers.csv'))!=expected_future:raise ValueError('Mixed exact future cancellation differs')
        expected_retirement=ret.expected_rows(list(rs.records(source_export,'retirements.csv')),[a for a in actions.values() if a['operation']=='retirement'])
        if list(rs.records(output,'retirements.csv'))!=expected_retirement:raise ValueError('Mixed retirement date/other rows changed')
    else:
        for name in ('future-transfers.csv','retirements.csv'):
            if wb.digest(source_export/name)!=wb.digest(output/name):raise ValueError('Mixed unrelated table changed '+name)
    if wb.inventory(Path(plan['source']))!=plan['source_pins']:raise ValueError('Mixed protected source changed')
    for name,pin in plan['source_pins'].items():
        allowed={'people_db.dat','server_db.dat','client_db.dat','WORKBENCH_TECHNICAL_FIXTURE.json'}
        if club_result:allowed.add('lang_db.dat')
        if name not in allowed and wb.digest(run/'database-fixture'/name)!=pin['sha256']:
            raise ValueError('Mixed protected file changed '+name)
    manager_result=md.verify_composed(run,manager_branch,manager_actions,source_export) if manager_actions else None
    result=dict(status='PASS_INDEPENDENT_MIXED_FIXTURE_READBACK',actions=len(plan['actions']),operations=dict(Counter(a['operation'] for a in plan['actions'])),players_checked=players_checked,club_names=club_result,managers=manager_result,
                exact_people_binary_delta=True,removed_contract_bytes=removed,exact_owner_roster_loan_changes=True,protected_fields_preserved=True,
                person_creation=0,retirement_changed=bool(retired_persons),futures_unchanged=not bool(retired_persons),source_unchanged=True,SI='PENDING',new_career='PENDING',production_approved=False)
    wb.dump_new(run/'INDEPENDENT_VALIDATION.json',result);return result
