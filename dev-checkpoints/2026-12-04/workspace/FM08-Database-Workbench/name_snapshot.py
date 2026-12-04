"""Read-only native NAME mirrors and selected existing-PLAYER references."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import unicodedata
import native_export as ne
import verify_release_fixture as raw
import workbench as wb

FIELDS=('first_name','last_name','common_name')


def requests_check(requests):
    if not isinstance(requests,list) or not requests:raise ValueError('Nonempty NAME request list required')
    seen=set()
    for row in requests:
        if not isinstance(row,dict) or not set(row)<=set(FIELDS)|{'uid'} or 'uid' not in row or len(row)<2:raise ValueError('Explicit NAME fields only')
        if type(row['uid']) is not int or not 0<row['uid']<2147483647 or row['uid'] in seen:raise ValueError('Unique existing PLAYER UID required')
        seen.add(row['uid'])
        for field in FIELDS:
            if field in row and (not isinstance(row[field],str) or len(row[field].encode('utf-16-le'))//2>120 or
                    any(unicodedata.category(ch)=='Cc' for ch in row[field]) or (not row[field].strip() and not (field=='common_name' and row[field]==''))):
                raise ValueError('Bounded explicit first/last/common NAME text required')


def read_ranges(path,ranges):
    stream=raw.NativeStream(path);position=0
    try:
        for start,end in sorted(set(ranges)):
            if start<position or end<=start:raise ValueError('Disjoint bounded NAME read ranges required')
            while position<start:
                chunk=stream.read(min(start-position,1048576))
                if not chunk:raise ValueError('Truncated source before NAME range')
                position+=len(chunk)
            data=bytearray()
            while position<end:
                chunk=stream.read(min(end-position,1048576))
                if not chunk:raise ValueError('Truncated NAME range')
                data.extend(chunk);position+=len(chunk)
            yield start,bytes(data)
    finally:stream.close()


def decode_table(data):
    if len(data)<4:raise ValueError('Truncated NAME table')
    count=struct.unpack_from('<i',data)[0];at=4;rows=[]
    if not 0<count<=1000000:raise ValueError('Bounded NAME count required')
    for index in range(count):
        if at+5>len(data):raise ValueError('Truncated NAME record prefix')
        length=struct.unpack_from('<i',data,at+1)[0]
        if not 0<=length<=1024 or at+22+2*length>len(data):raise ValueError('NAME record extent differs')
        end=at+22+2*length;actual,uid=struct.unpack_from('<2i',data,end-8)
        if actual!=index:raise ValueError('NAME footer index differs')
        rows.append(dict(index=index,uid=uid,text=data[at+5:at+5+2*length].decode('utf-16-le'),
                         references=struct.unpack_from('<H',data,at+7+2*length)[0],counter=at+7+2*length))
        at=end
    if at!=len(data):raise ValueError('Unexpected NAME suffix bytes')
    return rows


def verify(source,snapshot,requests):
    if snapshot.get('Status')!='PASS_NATIVE_NAME_TABLE_MIRRORS_AND_SELECTED_REFERENCES_READ_ONLY':raise ValueError('Native NAME readback missing')
    tables=snapshot['Tables'];players=snapshot['Players']
    if [t['Kind'] for t in tables]!=[0,1,2] or [p['Uid'] for p in players]!=[r['uid'] for r in requests]:raise ValueError('NAME table/profile selection differs')
    server=dict(read_ranges(source/'server_db.dat',[(t['Start'],t['End']) for t in tables]))
    client=dict(read_ranges(source/'client_db.dat',[(t['ClientStart'],t['ClientStart']+t['End']-t['Start']) for t in tables]))
    decoded={}
    for table in tables:
        data=server[table['Start']]
        if data!=client[table['ClientStart']] or hashlib.sha256(data).hexdigest()!=table['Sha256']:raise ValueError('NAME mirror/hash differs')
        decoded[table['Kind']]=decode_table(data)
        if len(decoded[table['Kind']])!=table['Count']:raise ValueError('NAME count differs')
    blocks=dict(read_ranges(source/'people_db.dat',[(p['PersonStart'],p['PersonFooter']+8) for p in players]))
    for player,request in zip(players,requests):
        start,footer=player['PersonStart'],player['PersonFooter'];data=blocks[start]
        if data[4]!=2 or struct.unpack_from('<i',data)[0]!=player['PersonIndex'] or struct.unpack_from('<2i',data,footer-start)!=(player['PersonIndex'],player['Uid']):
            raise ValueError('Typed PLAYER identity/footer differs')
        for kind,field in enumerate(FIELDS):
            before=player['Before'][field];offset=before['Offset']-start
            if not 19<=offset<=len(data)-12 or struct.unpack_from('<i',data,offset)[0]!=before['Index']:raise ValueError('Raw PLAYER NAME reference differs')
            if not -1<=before['Index']<len(decoded[kind]):raise ValueError('PLAYER NAME index outside table')
            if before['Index']==-1:
                if field!='common_name' or before['Text']!='' or before['NameUid']!=-1:raise ValueError('Unresolved NAME reference')
            else:
                row=decoded[kind][before['Index']]
                if (row['text'],row['uid'],row['references'])!=(before['Text'],before['NameUid'],before['References']):raise ValueError('Native NAME identity/count differs')
            if field in request:
                target=player['Targets'][field]
                matches=[row for row in decoded[kind] if row['text']==request[field]]
                disposition='KEEP_REFERENCE' if request[field]==before['Text'] else 'CLEAR_COMMON' if kind==2 and request[field]=='' else 'REUSE_NAME' if matches else 'NEW_NAME_REQUIRED'
                if target['Text']!=request[field] or target['Disposition']!=disposition:raise ValueError('NAME target lookup differs')
                expected_index=before['Index'] if disposition=='KEEP_REFERENCE' else -1 if disposition=='CLEAR_COMMON' else matches[0]['index'] if matches else -1
                if target['Index']!=expected_index:raise ValueError('Exact NAME lookup/reference preservation differs')
    return dict(status='PASS_INDEPENDENT_THREE_NAME_TABLES_AND_SELECTED_PLAYER_REFS',tables=3,players=len(players),
                name_records=sum(len(rows) for rows in decoded.values()),source_mutations=0)


def inspect(source,requests,output):
    source,output=Path(source).resolve(),Path(output).resolve();requests_check(requests)
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():raise ValueError('New NAME report under Workbench/runs required')
    before=wb.inventory(source);output.mkdir(parents=True,exist_ok=False)
    wb.dump_new(output/'request.json',dict(purpose='READ_ONLY_NAME_SNAPSHOT',source=str(source),output=str(output/'native'),requests=requests))
    binary=ne.build('ReadOnlyNames')
    with (output/'native.log').open('x',encoding='utf-8') as log:r=subprocess.run([str(binary),str(output/'request.json')],stdout=log,stderr=subprocess.STDOUT)
    if r.returncode:raise RuntimeError((output/'native.log').read_text(encoding='utf-8-sig'))
    snapshot=json.loads((output/'native/names.json').read_text(encoding='utf-8-sig'));proof=verify(source,snapshot,requests)
    if wb.inventory(source)!=before:raise ValueError('NAME source changed during inspection')
    result=dict(schema=1,source=str(source),source_files=before,native_report_sha256=wb.digest(output/'native/names.json'),
                native_binary_sha256=wb.digest(binary),request_sha256=wb.digest(output/'request.json'),
                reader_sha256=wb.digest(Path(__file__)),readback=proof,database_writes=0,game_accessed=False,
                status='PASS_SOURCE_BOUND_NATIVE_AND_INDEPENDENT_NAME_SNAPSHOT')
    wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--requests',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=inspect(a.source,json.loads(Path(a.requests).read_text(encoding='utf-8')),a.output)
    print(json.dumps(dict(status=r['status'],readback=r['readback'],database_writes=0)))
