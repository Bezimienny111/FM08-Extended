"""In-memory conference/name aliases with complete per-language byte inverse."""
import hashlib
import struct
import sys
import zlib
import conversion_audit as audit
import conversion_native as native
import workbench as wb

NAME_SOURCE=wb.ROOT/'FM08-Database-Tools/operations/stage_uefa_competition_names.py'


def alias_start(data,span,readers):
    c=readers.Cursor(data,span['count_offset']+4)
    for _ in range(185):
        c.integer()
        for _ in range(3):c.string();c.byte()
    return c.at


def pack_archive(header,encoded):
    result=bytearray(header[:9]+bytes([len(encoded)]));offset=1+len(encoded)*8
    for lang,data in encoded:result.extend(struct.pack('<II',lang,offset));offset+=len(data)
    return bytes(result)+b''.join(data for _,data in encoded)


def transform(source,source_uids,reference,reference_uids):
    comp,rounds=native.helpers();sys.path.insert(0,str(wb.ROOT/'FM08-Database-Tools/scratch'))
    names=audit.load_pure(NAME_SOURCE,'conversion_name_data_only');readers=audit.load_pure(audit.READERS,'conversion_language_reader')
    add=99000001 not in source_uids;target_uids=set(source_uids)|{99000001};encoded=[];proof=[];changed=False
    for (lang,before),(ref_lang,ref_data) in zip(audit.language_blocks(source),audit.language_blocks(reference),strict=True):
        if lang!=ref_lang:raise ValueError('Source/reference language ordering differs; explicit adapter required')
        table=comp.find_language_comp_table(before,source_uids)
        ref=comp.find_language_comp_table(ref_data,reference_uids)
        conference=next((r for r in ref['records'] if r['uid']==99000001),None)
        if conference is None:raise ValueError('Reviewed Conference language identity required')
        data=comp.append_record(before,table,conference['raw']) if add else before
        tables,_,spans=readers.language_tables(data,True);stage_count=len(tables['stage_name'])
        if stage_count not in (185,199) or [r['uid'] for r in tables['stage_name']]!=list(range(1,stage_count+1)):raise ValueError('Partial or unsupported stage aliases require a new adapter')
        if stage_count==185:
            span=spans['stage_name'];cursor=readers.Cursor(data,span['count_offset']+4);flags={}
            for _ in range(185):
                uid=cursor.integer();values=[]
                for _ in range(3):cursor.string();values.append(cursor.byte())
                flags[uid]=values
            if cursor.at!=span['end']:raise ValueError('Stage template boundary differs')
            addition=[]
            for uid,template,en,short_en,pl,short_pl in rounds.NAMES:
                values=(pl,short_pl,pl) if lang==18 else (en,short_en,en)
                addition.append(struct.pack('<i',uid)+b''.join(rounds.s(value)+bytes([flag]) for value,flag in zip(values,flags[template])))
            data=native.edits(data,[(span['count_offset'],4,struct.pack('<i',199)),(span['end'],0,b''.join(addition))])
        named=comp.find_language_comp_table(data,target_uids);by_uid={r['uid']:r for r in named['records']};expected=names.NAMES_PL if lang==18 else names.NAMES_EN
        replacements={uid:comp.make_language_comp_record(uid,value,by_uid[uid]['suffixes']) for uid,value in expected.items()}
        after=names.replace_rows(data,named,replacements)
        old=table;new=comp.find_language_comp_table(after,target_uids)
        old_by={r['uid']:r for r in old['records']};changes=[];renamed=[]
        for row in new['records']:
            previous=old_by.get(row['uid'])
            if previous is None:
                if row['uid']!=99000001 or not add:raise ValueError('Unexpected language identity addition')
                changes.append((row['start'],row['end']-row['start'],b''))
            elif row['raw']!=previous['raw']:
                if row['uid'] not in names.NAMES_EN or row['suffixes']!=previous['suffixes']:raise ValueError('Unrelated names or suffix flags changed')
                changes.append((row['start'],row['end']-row['start'],previous['raw']));renamed.append(row['uid'])
        if add:changes.append((new['count_offset'],4,struct.pack('<i',len(source_uids))))
        tables,tail,spans=readers.language_tables(after,True);span=spans['stage_name'];stage=tables['stage_name']
        if [r['uid'] for r in stage]!=list(range(1,200)):raise ValueError('Final stage identity sequence differs')
        for uid,template,en,short_en,pl,short_pl in rounds.NAMES:
            expected=[pl,short_pl,pl] if lang==18 else [en,short_en,en]
            if stage[uid-1]['names']!=expected:raise ValueError('Final alias text differs from approved target')
        ref_tables,_,ref_spans=readers.language_tables(ref_data,True);ref_span=ref_spans['stage_name']
        if [r['uid'] for r in ref_tables['stage_name']]!=list(range(1,200)):raise ValueError('Reviewed reference aliases missing')
        if after[alias_start(after,span,readers):span['end']]!=ref_data[alias_start(ref_data,ref_span,readers):ref_span['end']]:raise ValueError('Alias flags/payload differ from reviewed reference')
        if stage_count==185:
            start=alias_start(after,span,readers)
            changes.extend([(span['count_offset'],4,struct.pack('<i',185)),(start,span['end']-start,b'')])
        if native.edits(after,changes)!=before:raise ValueError('LANG inverse changed protected bytes or trailing payload')
        expected=names.NAMES_PL if lang==18 else names.NAMES_EN
        if any({r['uid']:r['names'] for r in new['records']}[uid]!=value for uid,value in expected.items()):raise ValueError('Final competition text differs')
        proof.append(dict(language=lang,added_conference=add,added_aliases=14 if stage_count==185 else 0,
                          renamed_existing_comp_uids=renamed,inverse_expanded_exact=True,unparsed_tail_bytes=tail,
                          reviewed_alias_payload_and_flags_exact=True,
                          expanded_sha256=hashlib.sha256(after).hexdigest()))
        changed=changed or after!=before;encoded.append((lang,zlib.compress(after)))
    packed=pack_archive(source,encoded) if changed else source
    for (lang,data),row in zip(audit.language_blocks(packed),proof,strict=True):
        if lang!=row['language'] or hashlib.sha256(data).hexdigest()!=row['expanded_sha256']:raise ValueError('Recompressed LANG readback differs')
    return packed,dict(status='PASS_ALL_LANGUAGE_TRANSFORMS_AND_FULL_BYTE_INVERSE_NOT_DB_DELIVERY',languages=proof,
                       compressed_sha256=hashlib.sha256(packed).hexdigest(),native_files_written=0)
