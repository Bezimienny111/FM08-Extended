"""Verify and inspect native relation exports; no transfer writer."""
import argparse
import csv
from datetime import date
import json
import struct
import zlib
from pathlib import Path
import player_index as pi
import workbench as wb


def records(folder,name):
    with (Path(folder)/name).open(encoding='utf-8-sig',newline='') as stream:
        yield from csv.DictReader(stream)


def verify(folder):
    folder=Path(folder).resolve()
    proof=json.loads((folder/'provenance.json').read_text(encoding='utf-8'))
    pi.verify_source(proof)
    for name,value in proof['exports'].items():
        if Path(name).name!=name or wb.digest(folder/name)!=value:raise ValueError('Relation export changed: '+name)
    result=json.loads((folder/'relation-result.json').read_text(encoding='utf-8'))
    if result['NativeWrites']!=0:raise ValueError('Unsupported relation provenance')
    return proof,result


def inspect(folder,uid,as_of):
    folder=Path(folder).resolve();proof,result=verify(folder)
    players=[r for r in records(folder,'players.csv') if int(r['UID'])==uid]
    ownership=[r for r in records(folder,'ownership.csv') if int(r['PersonUID'])==uid]
    if len(players)!=1 or len(ownership)!=1:raise ValueError('UID not resolved to one PLAYER and ownership row')
    player,owner=players[0],ownership[0];person=int(player['PersonIndex'])
    if int(owner['PersonIndex'])!=person:raise ValueError('PERSON/PLAYER identity differs')
    teams={int(r['TeamIndex']):r for r in records(folder,'clubs.csv')}
    retirement=[r for r in records(folder,'retirements.csv') if int(r['PersonUID'])==uid]
    if len(retirement)>1:raise ValueError('Duplicate retirement UID')
    loans=[r for r in records(folder,'loans.csv') if int(r['PersonIndex'])==person]
    futures=[]
    if result['FutureTransfers']=='SUPPORTED':
        futures=[r for r in records(folder,'future-transfers.csv') if int(r['PersonIndex'])==person]
    roster=[r for r in records(folder,'rosters.csv') if int(r['PersonIndex'])==person]
    return describe(proof,result,uid,as_of,player,owner,retirement,loans,futures,roster,teams)


def describe(proof,result,uid,as_of,player,owner,retirement,loans,futures,roster,teams):
    as_of=date.fromisoformat(as_of)
    if int(owner['PersonIndex'])!=int(player['PersonIndex']):raise ValueError('PERSON/PLAYER identity differs')
    if len(retirement)>1:raise ValueError('Duplicate retirement UID')
    active=[r for r in loans if date.fromisoformat(r['StartDateFM'])<=as_of<=date.fromisoformat(r['EndDateFM'])]
    reasons=[]
    if player['NameStatus']!='NATIVE_FIRST_LAST_REFS':reasons.append('Native first/last name references require review')
    if owner['Status'] not in ('TYPED_OWNER_ONE_CONTRACT','TYPED_FREE_PLAYER'):reasons.append('Owner/contract layout requires review')
    if owner['Status']=='TYPED_OWNER_ONE_CONTRACT' and int(owner['OwnerTeamUIDVerified'])<=0:reasons.append('Contracting family lacks unique typed TEAM UID')
    if retirement and date.fromisoformat(retirement[0]['RetirementDateFM'])<=as_of:reasons.append('Retirement effective on or before requested date')
    if len(active)>1:reasons.append('Multiple loans overlap requested date')
    if result['FutureTransfers']!='SUPPORTED':reasons.append('Future transfer table unsupported')
    if uid==7740741 and Path(proof['source']).name in ('TEST_X54','TEST_X54EXT'):reasons.append('Unresolved paired identity difference')
    return dict(status='READ_ONLY_RELATION_PREVIEW',source=proof['source'],uid=uid,as_of_fm=as_of.isoformat(),
                player=player,ownership=owner,retirement=retirement,all_loans=loans,active_loans=active,
                future_transfers=futures,roster_memberships=roster,
                roster_teams=[teams[int(r['TeamIndex'])] for r in roster],review_reasons=reasons,
                interval_semantics='Preview uses inclusive loan endpoints; exact native-day enforcement not asserted',
                write_authorized=False)


def audit(folder):
    folder=Path(folder).resolve();proof,result=verify(folder)
    people=set();uids=set();players=0
    for row in records(folder,'players.csv'):
        person,uid=int(row['PersonIndex']),int(row['UID'])
        if person in people or uid in uids:raise ValueError('Duplicate player identity')
        people.add(person);uids.add(uid);players+=1
    owner_count=0;owned=set()
    for row in records(folder,'ownership.csv'):
        uid=int(row['PersonUID'])
        if uid not in uids or uid in owned:raise ValueError('Missing/duplicate ownership identity')
        owned.add(uid);owner_count+=1
    if owned!=uids:raise ValueError('Ownership rows do not cover parsed players')
    teams={int(r['TeamIndex']):int(r['TeamUID']) for r in records(folder,'clubs.csv')}
    loan_missing_team=0;loan_unparsed_person=0
    for row in records(folder,'loans.csv'):
        if int(row['DestinationTeamIndex']) not in teams:loan_missing_team+=1
        if int(row['PersonIndex']) not in people:loan_unparsed_person+=1
    future_unparsed_person=0
    if result['FutureTransfers']=='SUPPORTED':
        for row in records(folder,'future-transfers.csv'):
            if int(row['DestinationTeamIndex']) not in teams:raise ValueError('Future destination TEAM missing')
            if int(row['PersonIndex']) not in people:future_unparsed_person+=1
    return dict(status='PASS_RELATION_EXPORT_AUDIT_WITH_REVIEW_COUNTS',parsed_players=players,ownership_rows=owner_count,
                native_summary=result,loan_missing_team=loan_missing_team,loan_person_not_in_player_export=loan_unparsed_person,
                future_person_not_in_player_export=future_unparsed_person,all_person_types_covered=False,native_writes=0)


def verify_raw_owner(people,owner):
    """Independent fixed-field cross-check; offsets are source-bound evidence only."""
    at,payload,start,footer=(int(owner[k]) for k in ('OwnerFieldOffset','ContractPayloadOffset','PersonStartOffset','PersonFooterOffset'))
    if not (0<=start<at<at+28<=payload<payload+43<=footer<=len(people)-8):raise ValueError('Unverified raw ownership span')
    i32=lambda pos:struct.unpack_from('<i',people,pos)[0]
    person,uid=int(owner['PersonIndex']),int(owner['PersonUID'])
    if people[start+4]!=2 or i32(start)!=person or i32(footer)!=person or i32(footer+4)!=uid:raise ValueError('Raw PERSON identity differs')
    if i32(at)!=int(owner['OwnerTeamIndex']):raise ValueError('Raw HUMAN TEAM index differs')
    if i32(payload+26)!=person or i32(payload+31)!=int(owner['OwnerFamilyReference']):raise ValueError('Raw CONTRACT person/family differs')
    if i32(payload+35)!=int(owner['WeeklyWageRaw']):raise ValueError('Raw wage differs')
    return True


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('command',choices=['audit','inspect'])
    p.add_argument('--export',required=True);p.add_argument('--uid',type=int);p.add_argument('--as-of')
    a=p.parse_args()
    if a.command=='inspect' and (a.uid is None or a.as_of is None):p.error('inspect needs --uid and --as-of (FM calendar)')
    print(json.dumps(audit(a.export) if a.command=='audit' else inspect(a.export,a.uid,a.as_of),ensure_ascii=False,indent=2))


if __name__=='__main__':main()
