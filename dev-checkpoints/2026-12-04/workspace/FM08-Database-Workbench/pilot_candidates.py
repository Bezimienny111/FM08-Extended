"""Reviewable superleague candidate proposal from source reputation; never applies it."""
import argparse
import csv
import json
from pathlib import Path
import ext_profile
import workbench as wb
import source_team_gate as team_gate

POLICY=wb.HERE/'config/superleague_pilot_policy.json'


def propose(rows,count):
    seen=set();eligible=[];excluded=[]
    for row in rows:
        uid=int(row['TeamUID']);reputation=int(row['ReputationRaw'])
        if uid<=0 or uid in seen:raise ValueError('Duplicate/invalid proposal TEAM UID')
        seen.add(uid)
        valid=row['IdentityStatus']=='TEAM_FAMILY_UID_MATCH_CANDIDATE' and row['ReputationStatus']=='IN_NATIVE_SCALE' and row['NameEN'] and row['DivisionUID'] and 0<=reputation<=10000
        item=dict(uid=uid,club=row['NameEN'],country=row['CountryEN'],reputation=reputation,division_uid=int(row['DivisionUID']) if row['DivisionUID'] else None,
                  division=row['DivisionNameEN'],unreliable_reserve_hint=row['ReserveHeuristicOnly'] in (True,'True'),identity_status=row['IdentityStatus'])
        (eligible if valid else excluded).append(item)
    eligible.sort(key=lambda r:(-r['reputation'],r['uid']))
    if len(eligible)<count:raise ValueError('Insufficient typed identity candidates; no silent substitutes')
    selected=[dict(rank=i+1,**r) for i,r in enumerate(eligible[:count])];cutoff=selected[-1]['reputation']
    return dict(proposed=selected,alternates=[dict(rank=i+count+1,**r) for i,r in enumerate(eligible[count:count+10])],
                ties_at_cutoff_not_proposed=[r for r in eligible[count:] if r['reputation']==cutoff],
                excluded_could_affect_cutoff=[r for r in excluded if r['reputation']>=cutoff],
                eligible_candidates=len(eligible),excluded_candidates=len(excluded),
                highest_excluded_reputation=max((r['reputation'] for r in excluded),default=None),
                cutoff_reputation=cutoff,ranking='SOURCE_NATIVE_REPUTATION_DESC_THEN_UID_ASC;PROPOSAL_NOT_APPROVED_SELECTION',
                eligibility='Typed same TEAM/FAMILY UID,known name and division only; semantic senior/active status still subject to review. Reserve heuristic never filters.')


def prepare(overview,output):
    overview,output=Path(overview).resolve(),Path(output).resolve()
    proof=ext_profile.read_json(overview/'RESULT.json');source=Path(proof['source'])
    if output.exists() or output==source or source in output.parents:raise ValueError('New proposal outside source required')
    if proof.get('status')!='PASS_FULL_RANGE_TYPE10_OVERVIEW_IDENTITY_CANDIDATES_NOT_SELECTION' or proof.get('native_writes')!=0:raise ValueError('Full-range read-only overview required')
    if wb.inventory(source)!=proof['source_files'] or wb.digest(overview/'clubs.csv')!=proof['csv_sha256']:raise ValueError('Overview source/CSV changed')
    policy=ext_profile.read_json(POLICY)
    if policy.get('schema')!=1 or policy.get('teams')!=20 or policy.get('divisions')!=1 or policy.get('matchdays')!=38 or policy.get('promotion') is not False or policy.get('relegation') is not False:raise ValueError('Approved one20club pilot policy required')
    if policy.get('club_selection') is not None:raise ValueError('Pilot membership is already approved and frozen; do not rerank it')
    with (overview/'clubs.csv').open(encoding='utf-8',newline='') as stream:rows=list(csv.DictReader(stream))
    if len(rows)!=proof['full_type10_count']:raise ValueError('Overview row coverage differs')
    proposed=propose(rows,policy['teams'])
    result=dict(schema=1,status='PROPOSAL_FOR_USER_REVIEW_NOT_APPLIED',source=str(source),source_files=proof['source_files'],
                overview_sha256=wb.digest(overview/'RESULT.json'),csv_sha256=wb.digest(overview/'clubs.csv'),policy_sha256=wb.digest(POLICY),
                user_selection_approved=False,native_writes=0,game_accessed=False,**proposed)
    if wb.inventory(source)!=proof['source_files']:raise ValueError('Source changed during candidate proposal')
    output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'PROPOSAL.json',result)
    with (output/'candidates.csv').open('x',encoding='utf-8-sig',newline='') as stream:
        writer=csv.DictWriter(stream,fieldnames=list(result['proposed'][0]));writer.writeheader();writer.writerows(result['proposed']+result['alternates'])
    return result


def approved_rows(rows,selection,count=20,source_teams=None):
    if selection.get('status')!='USER_APPROVED_EXPLICIT_FROZEN_UID_LIST':raise ValueError('Explicit club selection approval required')
    uids=selection['team_uids']
    if len(uids)!=count or len(set(uids))!=count:raise ValueError('Approved club UID count/uniqueness differs')
    by_uid={int(row['TeamUID']):row for row in rows}
    if len(by_uid)!=len(rows):raise ValueError('Duplicate source TEAM identity')
    names={r['uid']:r['club'] for r in selection['clubs']}
    if set(names)!=set(uids):raise ValueError('Approved identity labels incomplete')
    if source_teams is not None and team_gate.assess(source_teams,uids)['status']!='PASS_SOURCE_CANDIDATES_NOT_RUNTIME_ADMISSION':
        raise ValueError('Approved membership fails the source first-TEAM gate; no parent substitution')
    for uid in uids:
        row=by_uid.get(uid)
        if row is None or row['NameEN']!=names[uid]:raise ValueError('Approved TEAM identity differs: '+str(uid))
        if source_teams is None:
            if row['IdentityStatus']!='TEAM_FAMILY_UID_MATCH_CANDIDATE' or int(row['FamilyUID'])!=uid:raise ValueError('Legacy TEAM/FAMILY identity candidate differs: '+str(uid))
        elif int(row['FamilyUID'])!=source_teams[uid]['ClubUid']:raise ValueError('Approved TEAM source CLUB relation differs: '+str(uid))
    return [by_uid[uid] for uid in uids]


def check_approved(overview,output):
    overview,output=Path(overview).resolve(),Path(output).resolve();proof=ext_profile.read_json(overview/'RESULT.json');source=Path(proof['source'])
    if output.exists() or output==source or source in output.parents:raise ValueError('New approval-check folder outside source required')
    if wb.inventory(source)!=proof['source_files'] or wb.digest(overview/'clubs.csv')!=proof['csv_sha256']:raise ValueError('Overview source/CSV changed')
    policy=ext_profile.read_json(POLICY);selection=policy['club_selection']
    if wb.digest(overview/'RESULT.json')!=selection['overview_sha256'] or wb.digest(Path(selection['proposal_path']))!=selection['proposal_sha256']:raise ValueError('Approved selection source/proposal changed')
    proposal=ext_profile.read_json(selection['proposal_path'])
    if [r['uid'] for r in proposal['proposed']]!=selection['team_uids'] or proposal['source_files']!=proof['source_files']:raise ValueError('Selection is not the approved proposed source list')
    with (overview/'clubs.csv').open(encoding='utf-8',newline='') as stream:rows=list(csv.DictReader(stream))
    selected=approved_rows(rows,selection,policy['teams'])
    result=dict(schema=1,status='PASS_APPROVED_FIXED_PILOT_UID_BINDINGS_NOT_APPLIED',source=str(source),source_files=proof['source_files'],
                policy_sha256=wb.digest(POLICY),team_uids=selection['team_uids'],clubs=[dict(uid=int(r['TeamUID']),name=r['NameEN'],nation_uid=int(r['NationUID'])) for r in selected],
                native_writes=0,game_accessed=False,applied=False)
    if wb.inventory(source)!=proof['source_files']:raise ValueError('Source changed during selection check')
    output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--overview',required=True);p.add_argument('--output',required=True);p.add_argument('--check-approved',action='store_true');a=p.parse_args()
    if a.check_approved:
        r=check_approved(a.overview,a.output);print(json.dumps(dict(status=r['status'],approved=len(r['team_uids']),applied=False,native_writes=0)))
    else:
        r=prepare(a.overview,a.output);print(json.dumps(dict(status=r['status'],proposed=len(r['proposed']),cutoff=r['cutoff_reputation'],excluded_could_affect_cutoff=len(r['excluded_could_affect_cutoff']),ties=len(r['ties_at_cutoff_not_proposed']),native_writes=0)))
