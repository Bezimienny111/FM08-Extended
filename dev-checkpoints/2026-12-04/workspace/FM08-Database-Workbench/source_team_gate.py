"""One source-only candidate gate; never proves eligibility in a live career."""
import copy
from pathlib import Path
import team_identity as identity
import workbench as wb


def assess(teams,uids):
    uids=list(uids)
    if not uids or any(not identity.integer(u)for u in uids)or len(set(uids))!=len(uids):
        raise ValueError('Explicit distinct positive source TEAM UIDs required')
    rows=[]
    for uid in uids:
        team=teams.get(uid);structure=team.get('SourceStructure')if team else None
        if team and team['TeamUid']!=uid:raise ValueError('Source TEAM map identity differs')
        status='REVIEW_SOURCE_TEAM_OR_STRUCTURE_MISSING'
        if structure:
            if structure.get('RuntimeObserved')is not False or structure.get('EvidenceLevel')!='SOURCE_SERIALIZATION_NOT_OBSERVED_RUNTIME':
                raise ValueError('Observed runtime evidence cannot replace this source-file gate')
            if structure['Reviews']:status='REVIEW_SOURCE_STRUCTURE'
            elif structure['Relationship']=='NON_FIRST_TEAM':status='REJECT_SOURCE_NON_FIRST_TEAM'
            elif structure['Relationship']!='FIRST_TEAM' or structure['ClubFirstTeamUid']!=uid or structure['Position']!=0:
                status='REVIEW_SOURCE_FIRST_TEAM_UNRESOLVED'
            elif structure['SerializedNativeTypeSigned']!=0:status='REJECT_SOURCE_NONZERO_TYPE'
            else:status='SOURCE_FIRST_TEAM_TYPE_ZERO_CANDIDATE'
        rows.append(dict(TeamUid=uid,ClubUid=team['ClubUid']if team else None,Status=status,
            SourceStructure=copy.deepcopy(structure),RuntimeEligibilityApproved=False))
    return dict(status='PASS_SOURCE_CANDIDATES_NOT_RUNTIME_ADMISSION'if all(r['Status']=='SOURCE_FIRST_TEAM_TYPE_ZERO_CANDIDATE'for r in rows)
        else'REVIEW_OR_REJECT_SOURCE_SELECTION',rows=rows,runtime_admitted=False,parent_substitutions=0)


def checked(model,files,uids):
    path=Path(model).resolve();rows=identity.load(path,files)
    result=assess(rows,uids)
    if result['status']!='PASS_SOURCE_CANDIDATES_NOT_RUNTIME_ADMISSION':
        raise ValueError('Source TEAM selection requires review: '+str([(r['TeamUid'],r['Status'])for r in result['rows']if r['Status']!='SOURCE_FIRST_TEAM_TYPE_ZERO_CANDIDATE']))
    result.update(model=str(path),model_sha256=wb.digest(path),gate_sha256=wb.digest(Path(__file__)))
    return result,rows


def restore(binding,files,uids):
    if not binding:raise ValueError('Current source TEAM gate is required; regenerate the technical draft')
    rebuilt,teams=checked(binding['model'],files,uids)
    if rebuilt!=binding:raise ValueError('Source TEAM gate changed since draft preparation')
    return teams
