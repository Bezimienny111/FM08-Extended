"""Explicit existing-PLAYER retirement; cancel only the selected player's ties."""
from datetime import date
import json
from pathlib import Path
import struct
import name_snapshot as ns


def validate(action):
    required={'action_id','uid','expected_owner_uid','expected_retirement_date_fm','effective_date_fm'}
    if set(action)!=required or not isinstance(action['action_id'],str) or not action['action_id'].strip():raise ValueError('Explicit retirement action schema required')
    if type(action['uid']) is not int or not 0<action['uid']<2147483647:raise ValueError('Explicit retirement PLAYER UID required')
    owner=action['expected_owner_uid']
    if type(owner) is not int or not (owner==-1 or 0<owner<2147483647):raise ValueError('Explicit owner UID or -1 free player required')
    for field in ('expected_retirement_date_fm','effective_date_fm'):
        value=action[field]
        if value is None and field=='expected_retirement_date_fm':continue
        if not isinstance(value,str) or not 1900<=date.fromisoformat(value).year<=2100:raise ValueError('Explicit FM retirement dates required')


def preflight(preview,action):
    validate(action)
    if int(preview['player']['UID'])!=action['uid']:raise ValueError('Retirement PLAYER UID differs')
    owner=preview['ownership'];expected=action['expected_owner_uid'];roster=preview['roster_memberships']
    if expected==-1:
        if owner['Status']!='TYPED_FREE_PLAYER' or roster:raise ValueError('Retirement free-player pre-state requires review')
    elif owner['Status']!='TYPED_OWNER_ONE_CONTRACT' or int(owner['OwnerTeamUIDVerified'])!=expected or len(roster)!=1 or int(roster[0]['TeamUID'])!=expected:
        raise ValueError('Retirement owner/roster pre-state requires review')
    retired=preview['retirement']
    actual=retired[0]['RetirementDateFM'] if len(retired)==1 else None
    if len(retired)>1 or actual!=action['expected_retirement_date_fm']:raise ValueError('Expected retirement date differs')


def expected_rows(rows,actions):
    result={int(r['PersonUID']):dict(r) for r in rows}
    if len(result)!=len(rows):raise ValueError('Duplicate retirement rows')
    for a in actions:
        uid=a['uid'];before=result.get(uid)
        if (before['RetirementDateFM'] if before else None)!=a['expected_retirement_date_fm']:raise ValueError('Retirement table pre-state differs')
        result[uid]=dict(PersonUID=str(uid),RetirementDateFM=a['effective_date_fm'])
    return [result[k] for k in sorted(result)]


def retirement_bytes(raw,actions):
    signature=bytes.fromhex('2400d8076d000000ffffffff')
    if raw[:12]!=signature or len(raw)<17:raise ValueError('Invalid raw retirement signature')
    count=struct.unpack_from('<i',raw,12)[0]
    if count<0 or len(raw)!=17+18*count:raise ValueError('Retirement table extent differs')
    result=bytearray(raw);by_uid={}
    for i in range(count):
        at=17+18*i;uid=struct.unpack_from('<i',raw,at)[0]
        if uid==0 or uid< -1 or (uid>0 and uid in by_uid) or struct.unpack_from('<i',raw,at+9)[0]!=i:raise ValueError('Duplicate retirement UID/row identity')
        # Native table has repeated -1 empty slots; retain them verbatim.
        if uid>0:by_uid[uid]=at
    for a in actions:
        uid=a['uid'];when=date.fromisoformat(a['effective_date_fm']);at=by_uid.get(uid)
        if at is None:
            at=len(result);row=bytearray(18);struct.pack_into('<i',row,0,uid);struct.pack_into('<2i',row,9,count,-1);result.extend(row);by_uid[uid]=at;count+=1
        struct.pack_into('<HH',result,at+4,when.timetuple().tm_yday-1,when.year);result[at+8]=1
    struct.pack_into('<i',result,12,count);return bytes(result)


def future_bytes(raw,retired_persons):
    if len(raw)<4:raise ValueError('Truncated future table')
    count=struct.unpack_from('<i',raw)[0]
    if count<0 or len(raw)!=4+35*count:raise ValueError('Future table extent differs')
    rows=[]
    for i in range(count):
        row=bytearray(raw[4+35*i:4+35*(i+1)])
        if struct.unpack_from('<i',row,27)[0]!=i:raise ValueError('Future row identity differs')
        if struct.unpack_from('<i',row,1)[0] in retired_persons:continue
        struct.pack_into('<i',row,27,len(rows));rows.append(row)
    return struct.pack('<i',len(rows))+b''.join(rows)


def verify_copy(run,plan,retired_persons):
    report=json.loads((Path(run)/'native-output/retirement-spans.json').read_text(encoding='utf-8-sig'))
    blocks={}
    for label,path in [('Before',Path(plan['source'])/'server_db.dat'),('After',Path(run)/'database-fixture/server_db.dat')]:
        s=report[label];ranges=[(s['RetirementStart'],s['RetirementStart']+17+18*s['RetirementCount']),
                               (s['FutureStart'],s['FutureStart']+4+35*s['FutureCount'])]
        raw=dict(ns.read_ranges(path,ranges));blocks[label]=(raw[ranges[0][0]],raw[ranges[1][0]])
    actions=[a for a in plan['actions'] if a['operation']=='retirement']
    expected=(retirement_bytes(blocks['Before'][0],actions),future_bytes(blocks['Before'][1],retired_persons))
    if blocks['After']!=expected:raise ValueError('Exact retirement/future table delta differs')
