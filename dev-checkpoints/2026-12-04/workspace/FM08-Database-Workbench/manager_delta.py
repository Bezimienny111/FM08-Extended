"""Independent byte and complete PLAYER/relation oracle for manager moves."""
import itertools
import json
from pathlib import Path
import struct
import manager_snapshot as ms
import relation_snapshot as rs
from verify_release_fixture import NativeStream
import workbench as wb


def replace_exact(source,fixture,edits):
    """Source-coordinate edits, allowing size changes; all other bytes exact."""
    old,new=NativeStream(source),NativeStream(fixture);position=0;changed=0
    def discard(size):
        while size:
            n=min(size,1048576)
            if len(old.read(n))!=n:raise ValueError('Truncated source replacement')
            size-=n
    def same(size):
        while size:
            n=min(size,1048576);a=old.read(n);b=new.read(n)
            if len(a)!=n or a!=b:raise ValueError('Unplanned manager buffer change')
            size-=n
    try:
        for at,remove,add in sorted(edits):
            if at<position or remove<0:raise ValueError('Overlapping manager edit')
            same(at-position);discard(remove)
            for start in range(0,len(add),1048576):
                if new.read(min(1048576,len(add)-start))!=add[start:start+1048576]:raise ValueError('Manager planned replacement differs')
            position=at+remove;changed+=1
        while True:
            a,b=old.read(1048576),new.read(1048576)
            if a!=b:raise ValueError('Unplanned manager buffer suffix change')
            if not a:break
    finally:old.close();new.close()
    return changed


def date_bytes(value):
    from datetime import date
    d=date.fromisoformat(value);return struct.pack('<HH',d.timetuple().tm_yday-1,d.year)


def expected(branch,actions,source_export):
    source=Path(branch['source']);snapshot=Path(branch['snapshot']).parent/'native/managers.json'
    report=json.loads(snapshot.read_text(encoding='utf-8-sig'));heads={h['Uid']:h for h in report['Heads']};teams={t['TeamUid']:t for t in report['Teams']}
    family={int(t['TeamUID']):int(t['FamilyReference']) for t in rs.records(source_export,'clubs.csv')}
    blocks=dict(ms.ns.read_ranges(source/'people_db.dat',ms.merged([(h['RecordStart'],h['RecordFooter']+8) for h in heads.values()])))
    def record(h):
        at,end=h['RecordStart'],h['RecordFooter']+8
        begin=next(k for k,b in blocks.items() if k<=at and end<=k+len(b))
        return bytearray(blocks[begin][at-begin:end-begin])
    people=[];server=[];displaced=set();remove_staff=set();touched={}
    for a in actions:
        h=heads[a['uid']];raw=record(h);owner=h['OwnerOffset']-h['RecordStart'];con=h['Profile']['Record']['ContractOffset']-h['RecordStart']
        target=teams[a['target_uid']];origin=teams[a['expected_owner_uid']]
        struct.pack_into('<i',raw,owner,target['TeamIndex']);raw[owner+4]=16;raw[owner+5:owner+9]=date_bytes(a['joined_date_fm'])
        struct.pack_into('<2i',raw,con+31,family[a['target_uid']],a['weekly_wage_raw'])
        raw[con+39:con+43]=date_bytes(a['end_date_fm']);raw[con+54:con+58]=date_bytes(a['joined_date_fm'])
        people.append((h['RecordStart'],h['RecordFooter']+8-h['RecordStart'],bytes(raw)))
        touched[a['expected_owner_uid']]=-1;touched[a['target_uid']]=h['PersonIndex'];remove_staff.add(h['PersonIndex'])
        if a['expected_target_manager_uid']>0:
            d=heads[a['expected_target_manager_uid']];raw=record(d);at=d['OwnerOffset']-d['RecordStart']
            struct.pack_into('<i',raw,at,-1);raw[at+5:at+9]=date_bytes('1900-01-01');raw[at+27]=0
            raw=raw[:at+28]+raw[at+28+d['ContractBytes']:]
            people.append((d['RecordStart'],d['RecordFooter']+8-d['RecordStart'],bytes(raw)))
            displaced.add(d['PersonIndex']);remove_staff.add(d['PersonIndex'])
    for uid,head in touched.items():
        t=teams[uid];server.append((t['ManagerOffset'],4,struct.pack('<i',head)))
        keep=[i for i in t['Staff'] if i not in remove_staff]
        server.append((t['StaffOffset'],1+4*len(t['Staff']),bytes([len(keep)])+b''.join(struct.pack('<i',i) for i in keep)))
    confidence=report['Confidence'];rows=[r for r in confidence['Rows'] if r['PersonIndex'] not in displaced]
    if len(rows)!=confidence['Count']:
        raw=bytearray(struct.pack('<i',len(rows)))
        for i,row in enumerate(rows):
            part=bytearray.fromhex(row['RawHex']);struct.pack_into('<i',part,9,i);raw.extend(part)
        server.append((confidence['Header'],confidence['End']-confidence['Header'],bytes(raw)))
    return people,server,confidence['Count']-len(rows)


def verify(run,branch,actions,source_export):
    run=Path(run).resolve();source_export=Path(source_export).resolve();output=run/'independent-export';fixture=run/'database-fixture'
    proof,_=rs.verify(source_export);rs.verify(output)
    if Path(proof['source']).resolve()!=Path(branch['source']).resolve() or proof['files']!=branch['source_files']:raise ValueError('Manager relation export must match own source')
    people,server,removed=expected(branch,actions,source_export)
    pe=replace_exact(Path(branch['source'])/'people_db.dat',fixture/'people_db.dat',people)
    se=replace_exact(Path(branch['source'])/'server_db.dat',fixture/'server_db.dat',server)
    for name in ('players.csv','clubs.csv','rosters.csv','loans.csv','future-transfers.csv','retirements.csv'):
        if wb.digest(source_export/name)!=wb.digest(output/name):raise ValueError('Manager altered unrelated complete export '+name)
    offsets={'OwnerFieldOffset','ContractPayloadOffset','PersonStartOffset','PersonFooterOffset'};players=0
    for a,b in itertools.zip_longest(rs.records(source_export,'ownership.csv'),rs.records(output,'ownership.csv')):
        if a is None or b is None or {k:v for k,v in a.items() if k not in offsets}!={k:v for k,v in b.items() if k not in offsets}:raise ValueError('Manager changed PLAYER ownership semantics')
        players+=1
    for name,pin in branch['source_files'].items():
        if name not in ('people_db.dat','server_db.dat') and wb.digest(fixture/name)!=pin['sha256']:raise ValueError('Manager changed unrelated source file '+name)
    if wb.inventory(Path(branch['source']))!=branch['source_files']:raise ValueError('Protected manager source changed')
    result=dict(status='PASS_INDEPENDENT_MANAGER_WHOLE_PEOPLE_SERVER_AND_ALL_PLAYER_RELATIONS',moves=len(actions),
                people_edits=pe,server_edits=se,confidence_rows_removed=removed,players_checked=players,
                unknown_person_contract_team_confidence_bytes_preserved=True,source_unchanged=True,SI='PENDING',new_career='PENDING',production_approved=False)
    wb.dump_new(run/'INDEPENDENT_MANAGER_VALIDATION.json',result);return result


def verify_composed(run,branch,actions,source_export):
    """After whole PEOPLE comparison, verify manager TEAM slots and full confidence.

    Other mixed PLAYER operations have already checked their own exact deltas.
    The native pipeline additionally checks complete SERVER before/after managers.
    """
    run=Path(run).resolve();source_export=Path(source_export).resolve()
    proof,_=rs.verify(source_export)
    if Path(proof['source']).resolve()!=Path(branch['source']).resolve() or proof['files']!=branch['source_files']:raise ValueError('Composed manager source mismatch')
    source_report=json.loads((Path(branch['snapshot']).parent/'native/managers.json').read_text(encoding='utf-8-sig'))
    teams=source_report['Teams'];snapshot=run/'independent-manager-readback'
    ms.inspect(run/'database-fixture',[t['TeamUid'] for t in teams],snapshot)
    actual=json.loads((snapshot/'native/managers.json').read_text(encoding='utf-8-sig'));heads={h['Uid']:h for h in source_report['Heads']}
    remove={heads[a['uid']]['PersonIndex'] for a in actions}|{heads[a['expected_target_manager_uid']]['PersonIndex'] for a in actions if a['expected_target_manager_uid']>0}
    touched={}
    for a in actions:touched[a['expected_owner_uid']]=-1;touched[a['target_uid']]=heads[a['uid']]['PersonIndex']
    old_teams={t['TeamUid']:t for t in teams}
    for t in actual['Teams']:
        old=old_teams[t['TeamUid']]
        if t['ManagerPersonIndex']!=touched.get(t['TeamUid'],old['ManagerPersonIndex']):raise ValueError('Composed manager head slot differs')
        expected=[i for i in old['Staff'] if i not in remove] if t['TeamUid'] in touched else old['Staff']
        if t['Staff']!=expected:raise ValueError('Composed manager staff list differs')
    displaced={heads[a['expected_target_manager_uid']]['PersonIndex'] for a in actions if a['expected_target_manager_uid']>0}
    rows=[r for r in source_report['Confidence']['Rows'] if r['PersonIndex'] not in displaced]
    raw=bytearray(struct.pack('<i',len(rows)))
    for i,r in enumerate(rows):
        part=bytearray.fromhex(r['RawHex']);struct.pack_into('<i',part,9,i);raw.extend(part)
    import hashlib
    if actual['Confidence']['Count']!=len(rows) or actual['Confidence']['Sha256'].lower()!=hashlib.sha256(raw).hexdigest():raise ValueError('Composed full confidence bytes differ')
    return dict(status='PASS_COMPOSED_MANAGER_TEAM_AND_COMPLETE_CONFIDENCE_READBACK',moves=len(actions),confidence_rows_removed=source_report['Confidence']['Count']-len(rows),confidence_rows_preserved=len(rows),all_staff_covered=False,source_unchanged=wb.inventory(Path(branch['source']))==branch['source_files'])
