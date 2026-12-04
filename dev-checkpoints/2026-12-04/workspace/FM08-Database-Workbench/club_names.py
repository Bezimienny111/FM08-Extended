"""Bound club-name patches for the common technical executor; no source writes."""
import argparse
from datetime import date
import hashlib
import json
from pathlib import Path
import struct
import unicodedata
import zlib
import conversion_audit as audit
import conversion_language as lang
import conversion_native as native
import relation_snapshot as rs
import workbench as wb


def string(value):
    raw=value.encode('utf-16-le');return struct.pack('<i',len(raw)//2)+raw+(b'\0\0' if raw else b'')


def validate(a):
    required={'action_id','uid','expected_name','expected_short_name','name','short_name','effective_date_fm'}
    if set(a)!=required or not isinstance(a['action_id'],str) or not a['action_id'].strip():raise ValueError('Explicit club-name schema required')
    if type(a['uid']) is not int or not 0<a['uid']<2147483647:raise ValueError('Explicit CLUB UID required')
    for key in ('expected_name','expected_short_name','name','short_name'):
        text=a[key]
        if not isinstance(text,str) or not text.strip() or len(text.encode('utf-16-le'))//2>120 or any(unicodedata.category(c)=='Cc' for c in text):raise ValueError('Bounded explicit club names required')
    if not isinstance(a['effective_date_fm'],str) or not 1900<=date.fromisoformat(a['effective_date_fm']).year<=2100:raise ValueError('Explicit FM snapshot date required')


def language_rows(data,reader):
    """The first two typed LANG tables; all remaining bytes are preserved opaque."""
    c=reader.Cursor(data);cities=c.integer()
    if not 0<=cities<500000:raise ValueError('Invalid CITY count')
    for _ in range(cities):
        c.integer()
        for _ in range(2):c.string();c.byte()
    count=c.integer();rows=[];seen=set()
    if not 0<count<500000:raise ValueError('Invalid CLUB label count')
    for _ in range(count):
        uid=c.integer();names=[];slots=[]
        if uid in seen:raise ValueError('Duplicate CLUB language UID')
        seen.add(uid)
        for column in range(5):
            start=c.at;names.append(c.string());slots.append((start,c.at-start))
            if column<4:c.byte()
        rows.append(dict(uid=uid,names=names,slots=slots))
    return rows


def language_patch(data,actions,reader):
    rows=language_rows(data,reader);by_uid={r['uid']:r for r in rows};changes=[]
    for a in actions:
        row=by_uid.get(a['uid'])
        if row is None:raise ValueError('Missing CLUB language identity')
        for column,key in enumerate(('name','short_name')):
            at,size=row['slots'][column];changes.append((at,size,string(a[key])))
    after=native.edits(data,changes);shift=0;inverse=[]
    for at,size,value in sorted(changes):inverse.append((at+shift,len(value),data[at:at+size]));shift+=len(value)-size
    if native.edits(after,inverse)!=data:raise ValueError('LANG club-name inverse differs')
    return after,rows


def unique(data,needle):
    at=data.find(needle)
    if at<0 or data.find(needle,at+1)>=0:raise ValueError('Missing/ambiguous FAMILY boundary')
    return at


def slots(data,start,reader,server=False):
    c=reader.Cursor(data,start)
    if c.byte()!=0:raise ValueError('Typed FAMILY prefix required')
    country=c.integer();c.byte();nick1=c.string();c.byte();nick2=c.string();c.take(2);founded=struct.unpack('<H',c.take(2))[0]
    c.take(4 if server else 7);prefix=c.at
    if server:return (country,founded,nick1,nick2),prefix
    first=c.at;full=c.string();second=c.at;short=c.string();end=c.at;c.take(c.byte()*11)
    return (country,founded,nick1,nick2),first,second,end,c.at,full,short


def plan_data(source,export,actions):
    reader=audit.load_pure(audit.READERS,'workbench_club_name_reader');source=Path(source)
    client=audit.native_body(source/'client_db.dat');server=audit.native_body(source/'server_db.dat')
    raw=(source/'lang_db.dat').read_bytes();en=next(data for language,data in audit.language_blocks(raw) if language==8)
    labels=language_rows(en,reader);label_by={r['uid']:r for r in labels};families,_,family_end=reader.client_club_families(client,[r['uid'] for r in labels])
    by_uid={r['uid']:r for r in families};teams={int(r['TeamUID']):r for r in rs.records(export,'clubs.csv')};bound=[]
    for a in actions:
        uid=a['uid'];f=by_uid.get(uid);t=teams.get(uid)
        if f is None or t is None or f['index']<=0 or int(t['FamilyReference'])!=f['index']:raise ValueError('Explicit matching TEAM/FAMILY UID required; ambiguous identity needs review')
        if label_by[uid]['names'][:2]!=[a['expected_name'],a['expected_short_name']]:raise ValueError('Expected English CLUB name changed')
        previous=families[f['index']-1];start=unique(server,struct.pack('<ii',previous['index'],previous['uid']))+8
        footer=unique(server,struct.pack('<ii',f['index'],uid));cf=slots(client,f['start'],reader)
        prefix,payload=slots(server,start,reader,True)
        if prefix!=cf[0] or not start<payload<footer:raise ValueError('SERVER FAMILY prefix differs from typed CLIENT')
        block=client[cf[1]:cf[4]];where=payload+unique(server[payload:footer],block)
        native_slots=[]
        for column,key in enumerate(('name','short_name')):
            at=cf[1+column];end=cf[2+column]
            native_slots.append(dict(column=column,client_at=at,server_at=where+at-cf[1],remove=end-at,before_hex=client[at:end].hex(),after_hex=string(a[key]).hex()))
        bound.append(dict(uid=uid,index=f['index'],team_index=int(t['TeamIndex']),client_start=f['start'],client_footer=f['end']-8,
                          server_start=start,server_footer=footer,native_slots=native_slots,
                          english_before=label_by[uid]['names'][:2],embedded_before=[cf[5],cf[6]]))
    # All renamed FAMILY payloads precede every TEAM/roster and every NAME table.
    server_family_end=unique(server,struct.pack('<ii',families[-1]['index'],families[-1]['uid']))+8
    for b in bound:
        if b['server_footer']>=server_family_end or b['client_footer']>=family_end:raise ValueError('FAMILY extent outside source prefix')
    language_proof=[];encoded=[];uids=[r['uid'] for r in labels]
    for language,data in audit.language_blocks(raw):
        after,rows=language_patch(data,actions,reader)
        if [r['uid'] for r in rows]!=uids:raise ValueError('CLUB identity/order differs between languages')
        encoded.append((language,zlib.compress(after)));language_proof.append(dict(language=language,before_sha256=hashlib.sha256(data).hexdigest(),after_sha256=hashlib.sha256(after).hexdigest()))
    packed=lang.pack_archive(raw,encoded)
    for (language,data),p in zip(audit.language_blocks(packed),language_proof,strict=True):
        if language!=p['language'] or hashlib.sha256(data).hexdigest()!=p['after_sha256']:raise ValueError('Club LANG compressed readback differs')
    return dict(families=bound,server_family_end=server_family_end,client_family_end=family_end,languages=language_proof),packed


def prepare(source,export,actions,output):
    source,export,output=(Path(p).resolve() for p in (source,export,output))
    actions=[a for a in actions if a['operation']=='club-name']
    if not actions or len({a['uid'] for a in actions})!=len(actions):raise ValueError('Nonempty unique CLUB actions required')
    for a in actions:validate({k:v for k,v in a.items() if k not in ('operation','depends_on')})
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New club-name snapshot under Workbench/runs required')
    before=wb.inventory(source);proof,_=rs.verify(export)
    if Path(proof['source']).resolve()!=source or proof['files']!=before:raise ValueError('Own source-bound TEAM export required')
    data,payload=plan_data(source,export,actions)
    if wb.inventory(source)!=before:raise ValueError('Protected source changed during club-name preparation')
    output.mkdir(parents=True);path=output/'proposed-language.bin'
    with path.open('xb') as stream:stream.write(payload)
    data.update(language_payload=str(path),language_payload_sha256=wb.digest(path))
    report=dict(schema=1,status='PASS_SOURCE_BOUND_CLUB_NAME_PATCH_NO_DATABASE_WRITES',source=str(source),source_files=before,relation_export=str(export),actions=actions,
                parser_pins={str(p.relative_to(wb.ROOT)):wb.digest(p) for p in (Path(__file__),audit.READERS,Path(audit.__file__),Path(native.__file__),Path(lang.__file__))},patch=data,source_mutations=0,game_accessed=False)
    wb.dump_new(output/'RESULT.json',report);return report


def bind(path,branch,actions):
    path=Path(path).resolve();r=json.loads(path.read_text(encoding='utf-8'));expected=[a for a in actions if a['operation']=='club-name']
    if r.get('status')!='PASS_SOURCE_BOUND_CLUB_NAME_PATCH_NO_DATABASE_WRITES' or r['actions']!=expected or Path(r['source']).resolve()!=Path(branch['source']).resolve() or r['source_files']!=branch['source_pins']:
        raise ValueError('Club-name snapshot/source/actions changed')
    if any(wb.digest(wb.ROOT/name)!=pin for name,pin in r['parser_pins'].items()) or wb.digest(Path(r['patch']['language_payload']))!=r['patch']['language_payload_sha256']:
        raise ValueError('Club-name snapshot producer/payload pins changed')
    return dict(snapshot=str(path),snapshot_sha256=wb.digest(path),**r['patch'])


def client_edits(plan):
    return [(s['client_at'],s['remove'],bytes.fromhex(s['after_hex'])) for f in plan['families'] for s in f['native_slots']]


def stream_edits(source,fixture,changes,limit=None):
    from verify_release_fixture import NativeStream
    old,new=NativeStream(source),NativeStream(fixture);position=0
    def equal(size):
        while size:
            step=min(size,1048576);a,b=old.read(step),new.read(step)
            if len(a)!=step or a!=b:raise ValueError('Unplanned native byte change outside named slots')
            size-=step
    try:
        for at,removed,value in sorted(changes):
            if at<position:raise ValueError('Overlapping planned named slots')
            equal(at-position);left=removed
            while left:
                chunk=old.read(min(left,1048576))
                if not chunk:raise ValueError('Truncated old named slot')
                left-=len(chunk)
            offset=0
            while offset<len(value):
                chunk=new.read(min(len(value)-offset,1048576))
                if not chunk or chunk!=value[offset:offset+len(chunk)]:raise ValueError('Exact named slot differs')
                offset+=len(chunk)
            position=at+removed
        if limit is not None:
            if limit<position:raise ValueError('Invalid native prefix limit')
            equal(limit-position)
        else:
            while True:
                a,b=old.read(1048576),new.read(1048576)
                if a!=b:raise ValueError('Unplanned native suffix outside named slots')
                if not a:break
    finally:old.close();new.close()


def verify_copy(run,plan,has_person_names):
    source=Path(plan['source']);output=Path(run)/'database-fixture';bound=plan['club_name_plan']
    actions=[a for a in plan['actions'] if a['operation']=='club-name'];reader=audit.load_pure(audit.READERS,'club_name_readback')
    stream_edits(source/'server_db.dat',output/'server_db.dat',[(s['server_at'],s['remove'],bytes.fromhex(s['after_hex'])) for f in bound['families'] for s in f['native_slots']],bound['server_family_end'])
    if not has_person_names:stream_edits(source/'client_db.dat',output/'client_db.dat',client_edits(bound))
    if wb.digest(output/'lang_db.dat')!=bound['language_payload_sha256']:raise ValueError('Prepared CLUB language file differs')
    for (language,before),(current,after) in zip(audit.language_blocks((source/'lang_db.dat').read_bytes()),audit.language_blocks((output/'lang_db.dat').read_bytes()),strict=True):
        expected,_=language_patch(before,actions,reader)
        if language!=current or after!=expected:raise ValueError('Independent full language block change differs')
    return dict(clubs=len(actions),languages=20,full_server_family_prefix_inverse=True,full_client_inverse=True,other_language_fields_preserved=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--relations',required=True);p.add_argument('--actions',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=prepare(a.source,a.relations,json.loads(Path(a.actions).read_text(encoding='utf-8')),a.output)
    print(json.dumps(dict(status=r['status'],clubs=len(r['actions']),languages=20,source_mutations=0)))
