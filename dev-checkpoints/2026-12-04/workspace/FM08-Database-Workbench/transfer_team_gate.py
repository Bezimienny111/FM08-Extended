"""Bind explicit new destinations to recorded source CLUB/TEAM structure."""
import copy
import json
from pathlib import Path
from threading import Lock
import club_team_source as source_lists
import source_team_gate as source_gate
import workbench as wb

_FRAME_CACHE={}
_FRAME_LOCK=Lock()
_FRAME_MAX_BYTES=8*1024*1024

TARGETS={'transfer':(('target_uid','CONTRACT_OWNER_TARGET'),),
    'loan-return-loan':(('target_uid','BORROWER_TEAM_TARGET'),),
    'loan':(('target_uid','BORROWER_TEAM_TARGET'),),'loan-update':(('target_uid','BORROWER_TEAM_TARGET'),),
    'transfer-loan':(('target_uid','BORROWER_TEAM_TARGET'),('owner_target_uid','CONTRACT_OWNER_TARGET')),
    'loan-return-transfer-loan':(('target_uid','BORROWER_TEAM_TARGET'),('owner_target_uid','CONTRACT_OWNER_TARGET')),
    'loan-return-transfer':(('target_uid','CONTRACT_OWNER_TARGET'),),
    'manager':(('target_uid','MANAGER_TEAM_TARGET'),)}


def destinations(actions):
    result=[]
    for action in actions:
        for field,role in TARGETS.get(action['operation'],()):
            uid=action.get(field)
            if type(uid)is not int or not 0<uid<2147483647:raise ValueError('Explicit positive destination TEAM UID required: '+field)
            result.append(dict(action_id=action['action_id'],field=field,role=role,team_uid=uid))
    return result


def bind(model,source,files,actions):
    requests=destinations(actions)
    if not requests:raise ValueError('Source destination gate without destination actions')
    path=Path(model).resolve();report=json.loads(path.read_text(encoding='utf-8-sig'))
    if Path(report['binding']['source']).resolve()!=Path(source).resolve():raise ValueError('Destination TEAM model belongs to another source path')
    uids=list(dict.fromkeys(r['team_uid']for r in requests))
    binding,teams=source_gate.checked(path,files,uids)
    # Full source/model/code pins have just been rechecked, including the list reader.
    key=(binding['model_sha256'],wb.digest(Path(source_lists.__file__)),wb.digest(Path(__file__)))
    with _FRAME_LOCK:cached=_FRAME_CACHE.get(key)
    if cached is None:
        lists=source_lists.projection(path)
        if lists['source_files']!=files:raise ValueError('Destination CLUB lists belong to another source')
        frame=dict(count_offset=lists['table']['CountOffset'],end_offset=lists['table']['EndOffset'],
            rows=[{k:r[k]for k in ('ClubIndex','ClubUid','RecordStart','RecordFooter','ListOffset')}for r in lists['rows']])
        cached=json.dumps(frame,separators=(',',':')).encode('utf-8')
        if len(cached)<=_FRAME_MAX_BYTES:
            with _FRAME_LOCK:
                if key not in _FRAME_CACHE and len(_FRAME_CACHE)>=2:_FRAME_CACHE.pop(next(iter(_FRAME_CACHE)))
                _FRAME_CACHE[key]=cached
    frame=json.loads(cached)
    references=[]
    for request in requests:
        team=teams[request['team_uid']]
        references.append(dict(request,club_uid=team['ClubUid'],team_index=team['TeamIndex'],family_index=team['FamilyIndex']))
    # The native writer independently parses CLIENT and validates the whole SERVER
    # FAMILY chain/suffixes, then checks each requested target against source slot zero.
    native=dict(schema=1,policy='SOURCE_FIRST_TEAM_DESTINATIONS_REVIEW_NONFIRST_V1',references=references,
        family_table=frame)
    return dict(model=str(path),model_sha256=wb.digest(path),source_gate=binding,native=native,
        builder_sha256=wb.digest(Path(__file__)),runtime_eligibility_approved=False)


def restore(binding,source,files,actions):
    if not binding:raise ValueError('Current destination TEAM evidence required; regenerate old mixed plan')
    rebuilt=bind(binding['model'],source,files,actions)
    if rebuilt!=binding:raise ValueError('Destination TEAM evidence/requests changed; prepare a new plan')
    return copy.deepcopy(rebuilt['native'])
