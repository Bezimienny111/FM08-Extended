"""Expose already verified native NATION UIDs/indices, without altering databases."""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import conversion_audit as audit
import database_inspect
import native_export
import workbench as wb


def verify_rows(rows,source):
    names=audit.load_pure(audit.READERS,'workbench_nation_name_reader')
    raw=(source/'lang_db.dat').read_bytes()
    english=next(block for language,block in audit.language_blocks(raw) if language==8)
    tables,_=names.language_tables(english)
    if len(rows)!=len(tables['nation']) or len({r['Uid'] for r in rows})!=len(rows) or [r['Index'] for r in rows]!=list(range(len(rows))):raise ValueError('Native NATION count/UID/index coverage differs')
    lang={r['uid']:r['names'] for r in tables['nation']}
    if set(lang)!={r['Uid'] for r in rows}:raise ValueError('Native/LANG NATION UID set differs')
    for name,key in [('client_db.dat','ClientFooterOffset'),('server_db.dat','ServerFooterOffset')]:
        body=audit.native_body(source/name)
        for row in rows:
            at=row[key]
            if not 0<=at<=len(body)-8 or struct.unpack_from('<ii',body,at)!=(row['Index'],row['Uid']):raise ValueError('Independent native NATION footer mismatch')
    return [dict(row,EnglishNames=lang[row['Uid']]) for row in rows]


def export(source,output):
    source,output=Path(source).resolve(),Path(output).resolve()
    if output.exists() or output==source or source in output.parents:raise ValueError('New output outside source required')
    before=wb.inventory(source)
    for name in ('client_db.dat','server_db.dat','lang_db.dat'):
        with (source/name).open('rb') as f:
            if f.read(9)!=database_inspect.HEADER_802:raise ValueError('Expected FM08 8.0.2 input')
    output.mkdir(parents=True,exist_ok=False);binary=native_export.build('ReadOnlyNations')
    subprocess.run([str(binary),str(source),str(output/'native-nations.json')],check=True)
    native=json.loads((output/'native-nations.json').read_text(encoding='utf-8'))
    if native['NativeWrites']!=0:raise ValueError('Unexpected native operation')
    rows=verify_rows(native['Rows'],source)
    if wb.inventory(source)!=before:raise ValueError('Source changed during NATION export')
    result=dict(schema=1,status='PASS_TYPED_NATION_UID_INDEX_NAME_AND_RAW_FOOTERS_NOT_FM',source=str(source),source_files=before,
                rows=rows,native_writes=0,source_builder_sha256=wb.digest(Path(__file__)),reader_sha256=wb.digest(binary),
                build_receipt=str(binary.parent/'build.json'),native_report_sha256=wb.digest(output/'native-nations.json'),
                scope='Complete NATION name/index/UID and matched SERVER/CLIENT footer view only; opaque gameplay fields not decoded')
    wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=export(a.source,a.output);print(json.dumps(dict(status=r['status'],rows=len(r['rows']),native_writes=0)))
