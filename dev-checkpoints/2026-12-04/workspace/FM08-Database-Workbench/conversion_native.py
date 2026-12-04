"""In-memory COMP/STAGE conversion primitives. Does not write database files."""
import hashlib
from pathlib import Path
import struct
import sys
import zlib
import conversion_audit as audit
import database_inspect
import workbench as wb

ROUND_SOURCE=wb.ROOT/'FM08-Database-Tools/operations/stage_uefa_round_names.py'


def helpers():
    sys.path.insert(0,str(wb.ROOT/'FM08-Database-Tools'))
    return audit.load_pure(audit.COMP_SCHEMA,'conversion_comp'),audit.load_pure(ROUND_SOURCE,'conversion_round_data_only')


def body(raw):
    if raw[:9]!=database_inspect.HEADER_802:raise ValueError('Expected FM08 8.0.2 compressed native input')
    return audit.expand(raw[9:],512*1024*1024)


def edits(data,changes):
    result=[];cursor=0
    for at,size,value in sorted(changes):
        if at<cursor or at<0 or size<0 or at+size>len(data):raise ValueError('Overlapping/outside native edits')
        result.extend((data[cursor:at],value));cursor=at+size
    result.append(data[cursor:]);return b''.join(result)


def transform(source,source_count,reference,reference_count):
    comp,rounds=helpers();original={k:body(v) for k,v in source.items()}
    if set(original)!={'client_db.dat','server_db.dat'} or set(reference)!=set(original):raise ValueError('Explicit CLIENT and SERVER required')
    ct=comp.find_client_comp_table(original['client_db.dat'],source_count);st=comp.find_server_comp_table(original['server_db.dat'],ct)
    rc=comp.find_client_comp_table(body(reference['client_db.dat']),reference_count);rs=comp.find_server_comp_table(body(reference['server_db.dat']),rc)
    source_tables={'client_db.dat':ct,'server_db.dat':st};ref=next((r for r in rs['records'] if r['uid']==99000001),None)
    if ref is None or ref['variable_count']!=0 or len(ref['raw'])!=68:raise ValueError('Explicit simple reviewed Conference record required')
    existing=next((r for r in st['records'] if r['uid']==99000001),None)
    proposed=bytearray(ref['raw']);struct.pack_into('<i',proposed,60,existing['index'] if existing else source_count)
    if existing and existing['raw']!=bytes(proposed):raise ValueError('Occupied Conference identity differs; no overwrite')
    native_conf={'server_db.dat':bytes(proposed),'client_db.dat':comp.client_mirror_of_server_record(bytes(proposed))}
    outputs={};proof={}
    for name in ('client_db.dat','server_db.dat'):
        data=original[name]
        table=source_tables[name];changed=comp.append_record(data,table,native_conf[name]) if not existing else data
        packed=source[name][:9]+zlib.compress(changed) if not existing else source[name]
        added_stage=False
        try:audit.stage_table(changed,list(range(1,200)))
        except ValueError:
            audit.stage_table(changed,list(range(1,186)))
            packed,_=rounds.stage_native(packed);changed=body(packed);added_stage=True
        # Invert the exact typed additions independently of the append helper.
        updated_ct=comp.find_client_comp_table(changed,source_count+(not existing)) if name=='client_db.dat' else None
        if name=='server_db.dat':
            final_client=body(outputs['client_db.dat'])
            updated_ct=comp.find_client_comp_table(final_client,source_count+(not existing))
            updated=comp.find_server_comp_table(changed,updated_ct)
        else:updated=updated_ct
        inverse=[]
        if not existing:
            row=updated['records'][-1]
            if row['uid']!=99000001 or row['index']!=source_count:raise ValueError('Conference append identity differs')
            inverse.extend([(updated['count_offset'],4,struct.pack('<i',source_count)),(row['start'],row['end']-row['start'],b'')])
        if added_stage:
            stage=audit.stage_table(changed,list(range(1,200)));at=stage['count_offset']
            inverse.extend([(at,4,struct.pack('<i',185)),(at+4+185*9,14*9,b'')])
        if edits(changed,inverse)!=data:raise ValueError('Native inverse changed protected/unrelated bytes')
        reference_body=body(reference[name]);reference_stage=audit.stage_table(reference_body,list(range(1,200)))
        output_stage=audit.stage_table(changed,list(range(1,200)))
        alias_bytes=lambda payload,span:payload[span['count_offset']+4+185*9:span['end']]
        if alias_bytes(changed,output_stage)!=alias_bytes(reference_body,reference_stage):raise ValueError('Added native aliases differ from reviewed reference')
        actual_conf=next(r for r in updated['records'] if r['uid']==99000001)
        if actual_conf['raw']!=native_conf[name]:raise ValueError('Reviewed Conference payload differs')
        outputs[name]=packed
        proof[name]=dict(added_conference=not bool(existing),added_stage_aliases=14 if added_stage else 0,
                         inverse_expanded_exact=True,expanded_sha256=hashlib.sha256(changed).hexdigest(),
                         reference_expanded_exact=changed==reference_body,reviewed_new_records_exact=True,
                         compressed_sha256=hashlib.sha256(packed).hexdigest())
    return outputs,dict(status='PASS_IN_MEMORY_NATIVE_APPEND_AND_INVERSE_NOT_DATABASE_DELIVERY',files=proof,
                        native_files_written=0,pending=['LANG transformations','Whole database copy/protected fields','SI/catalog/package/FM'])
