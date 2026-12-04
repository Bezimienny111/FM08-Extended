"""Independent semantic readback of isolated owned-player transfer probes."""
from collections import Counter
import csv
import itertools
import json
from pathlib import Path
import relation_snapshot as rs
import workbench as wb


def verify(run,source_export):
    run,source_export=Path(run).resolve(),Path(source_export).resolve()
    output=run/'independent-export'
    plan=json.loads((run/'plan.json').read_text(encoding='utf-8'))
    if plan['purpose']!='TECHNICAL_FIXTURE_NOT_FOR_RELEASE':raise ValueError('Not an isolated fixture')
    source_proof,_=rs.verify(source_export);rs.verify(output)
    if source_proof['files']!=plan['source_pins']:raise ValueError('Source export does not match plan')
    actions={row['uid']:row for row in plan['actions']}
    if len(actions)!=len(plan['actions']):raise ValueError('Duplicate action UID')
    teams={int(r['TeamUID']):r for r in rs.records(source_export,'clubs.csv')}
    persons={}
    player_count=0
    for old,new in itertools.zip_longest(rs.records(source_export,'players.csv'),rs.records(output,'players.csv')):
        if old is None or new is None or old['UID']!=new['UID']:raise ValueError('Player identity/count changed')
        uid=int(old['UID']);player_count+=1
        expected=dict(old)
        if uid in actions:
            expected['ClubIndexCandidate']=teams[actions[uid]['target_uid']]['TeamIndex']
            persons[uid]=int(old['PersonIndex'])
        if new!=expected:raise ValueError('Player fields changed outside owner UID '+str(uid))
    changed_owners=0
    for old,new in itertools.zip_longest(rs.records(source_export,'ownership.csv'),rs.records(output,'ownership.csv')):
        if old is None or new is None or old['PersonUID']!=new['PersonUID']:raise ValueError('Owner identity/count changed')
        uid=int(old['PersonUID']);expected=dict(old)
        if uid in actions:
            action=actions[uid];target=teams[action['target_uid']]
            if old['OwnerTeamUIDVerified']!=str(action['expected_owner_uid']):raise ValueError('Old owner differs')
            expected.update(OwnerTeamIndex=target['TeamIndex'],OwnerFamilyReference=target['FamilyReference'],OwnerTeamUIDVerified=str(action['target_uid']),
                            OwnerTeamUIDCandidates='|'.join(r['TeamUID'] for r in teams.values() if r['FamilyReference']==target['FamilyReference']),RosterTeamUIDs=str(action['target_uid']))
            changed_owners+=1
        if new!=expected:raise ValueError('Contract fields changed outside approved relation UID '+str(uid))
    if changed_owners!=len(actions) or len(persons)!=len(actions):raise ValueError('Missing planned player')
    def memberships(folder):return Counter((int(r['PersonIndex']),int(r['TeamUID'])) for r in rs.records(folder,'rosters.csv'))
    expected_rosters=memberships(source_export)
    for uid,action in actions.items():
        old=(persons[uid],action['expected_owner_uid']);new=(persons[uid],action['target_uid'])
        if expected_rosters[old]!=1 or expected_rosters[new]!=0:raise ValueError('Unexpected roster pre-state')
        expected_rosters[old]-=1
        if expected_rosters[old]==0:expected_rosters.pop(old)
        expected_rosters[new]+=1
    if memberships(output)!=expected_rosters:raise ValueError('Roster readback differs')
    for name in ('loans.csv','future-transfers.csv','retirements.csv'):
        if wb.digest(source_export/name)!=wb.digest(output/name):raise ValueError('Unrelated relation table changed: '+name)
    if wb.inventory(Path(plan['source']))!=plan['source_pins']:raise ValueError('Source database changed')
    result=dict(status='PASS_INDEPENDENT_TECHNICAL_TRANSFER_READBACK',players_checked=player_count,
                changes=len(actions),person_creation=0,wage_ca_pa_contract_terms_preserved=True,
                exact_roster_membership_delta=True,loans_futures_retirements_unchanged=True,
                source_unchanged=True,SI='PENDING',new_career='PENDING',release_approved=False)
    wb.dump_new(run/'INDEPENDENT_VALIDATION.json',result)
    return result


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',required=True);p.add_argument('--source-export',required=True)
    a=p.parse_args();print(json.dumps(verify(a.run,a.source_export),indent=2))
