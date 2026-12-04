"""Source-bound type1 NAME identities for comparisons only; never rewrite references."""
import hashlib
import json
from pathlib import Path
import struct
import name_snapshot as ns
import native_export as ne
import workbench as wb

SLOTS=((0,'first_name',29),(1,'last_name',33))


def decode(data):
    rows=ns.decode_table(data);at=4;seen=set()
    for row in rows:
        uid=row['uid']
        if type(uid) is not int or uid<=0 or uid in seen:raise ValueError('Unique positive NAME UID required for manager comparison')
        seen.add(uid);size=22+2*struct.unpack_from('<i',data,at+1)[0]
        record=bytearray(data[at:at+size]);struct.pack_into('<i',record,size-8,0)
        row['content_sha256']=hashlib.sha256(record).hexdigest();at+=size
    return rows


def fingerprint(raw,uid,person_index,tables):
    if len(raw)<45 or raw[4]!=1 or struct.unpack_from('<i',raw)[0]!=person_index or struct.unpack_from('<2i',raw,len(raw)-8)!=(person_index,uid):
        raise ValueError('Typed type1 manager NAME comparison frame differs')
    normalized=bytearray(raw);identities={};references={}
    for kind,field,slot in SLOTS:
        reference=struct.unpack_from('<i',raw,slot)[0];rows=tables[kind]
        if not 0<=reference<len(rows):raise ValueError('Manager NAME reference outside typed table')
        row=rows[reference]
        if row['index']!=reference or type(row['uid']) is not int or row['uid']<=0:raise ValueError('Manager NAME typed ordinal/UID differs')
        struct.pack_into('<i',normalized,slot,row['uid'])
        identities[field]=dict(name_uid=row['uid'],content_sha256=row['content_sha256'])
        references[field]=dict(slot=slot,raw_reference=reference,name_uid=row['uid'])
    # Common-name and all other bytes remain raw until their type1 layout is reviewed.
    return dict(identity_comparison_sha256=hashlib.sha256(normalized).hexdigest(),name_identity=identities),references


def bind(path,registered):
    path=Path(path).resolve();result=json.loads(path.read_text(encoding='utf-8'))
    source=Path(registered['path']).resolve();request=path.parent/'request.json';report=path.parent/'native/names.json'
    if result.get('schema')!=1 or result.get('status')!='PASS_SOURCE_BOUND_NATIVE_AND_INDEPENDENT_NAME_SNAPSHOT' or Path(result['source']).resolve()!=source or result['source_files']!=registered['files']:
        raise ValueError('Manager NAME snapshot must bind its own registered source')
    if wb.inventory(source)!=registered['files'] or wb.digest(request)!=result['request_sha256'] or wb.digest(report)!=result['native_report_sha256'] or wb.digest(Path(ns.__file__))!=result['reader_sha256'] or wb.digest(ne.build('ReadOnlyNames'))!=result['native_binary_sha256']:
        raise ValueError('Manager NAME source/report/request/producer changed')
    req=json.loads(request.read_text(encoding='utf-8'))
    if req['purpose']!='READ_ONLY_NAME_SNAPSHOT' or Path(req['source']).resolve()!=source:raise ValueError('Manager NAME request source/purpose differs')
    ns.requests_check(req['requests']);snapshot=json.loads(report.read_text(encoding='utf-8-sig'));ns.verify(source,snapshot,req['requests'])
    selected=[t for t in snapshot['Tables'] if t['Kind'] in (0,1)]
    blocks=dict(ns.read_ranges(source/'server_db.dat',[(t['Start'],t['End']) for t in selected]))
    tables={t['Kind']:decode(blocks[t['Start']]) for t in selected}
    if set(tables)!={0,1} or wb.inventory(source)!=registered['files']:raise ValueError('Manager NAME tables/source changed')
    proof=dict(snapshot=str(path),snapshot_sha256=wb.digest(path),report_sha256=wb.digest(report),
               comparison_policy='TYPE1_FIRST_LAST_NAME_UID_CONTENT_V1',source_references_preserved=True,person_references={})
    return tables,proof
