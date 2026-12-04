"""Source-bound CLUB/TEAM evidence and eligibility diagnostics; no native writes."""
import argparse
import collections
import copy
import json
from pathlib import Path
import struct
from threading import Lock
import conversion_audit as audit
import club_overview as overview
import workbench as wb
import team_tail as tail

GAME='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
_SOURCE_CACHE={}
_CACHE_ENTRY_BYTES=32*1024*1024
_CACHE_LOCK=Lock()


def need(ok,why):
    if not ok:raise ValueError(why)


def integer(value,low=1,high=2147483647):
    return type(value) is int and low<=value<=high


def classify(uid,club=None,first=None,native_type=None,file_tag=None,relation='UNRESOLVED'):
    need(integer(uid),'Explicit positive TEAM UID required')
    need(club is None or integer(club),'Invalid CLUB identity')
    need(first is None or integer(first),'Invalid first TEAM identity')
    need(native_type is None or integer(native_type,0,255),'Unknown native TEAM type outside observed range')
    need(file_tag is None or integer(file_tag,0,255),'Invalid file record tag')
    need(relation in ('FIRST_TEAM','NON_FIRST_TEAM','UNRESOLVED'),'Explicit relationship evidence required')
    need(first is None or relation!='UNRESOLVED','First TEAM value without relationship evidence')
    need(relation!='FIRST_TEAM' or (club is not None and first==uid),'First TEAM must bind CLUB and its exact list member')
    need(relation!='NON_FIRST_TEAM' or first!=uid,'Non-first TEAM cannot be its own first TEAM')
    issues=[];eligible=None
    if relation=='NON_FIRST_TEAM' and native_type==0:
        issues.append('CONFLICT_NONFIRST_WITH_SENIOR_TYPE_ZERO')
    elif native_type is not None and native_type!=0:eligible=False
    elif relation=='FIRST_TEAM' and native_type==0:eligible=True
    elif relation=='NON_FIRST_TEAM':eligible=False
    if relation=='UNRESOLVED':issues.append('FIRST_TEAM_RELATION_NOT_PROVED')
    if native_type is None:issues.append('RUNTIME_TEAM_TYPE_NOT_PROVED_BY_DAT_TAG')
    return dict(TeamUid=uid,ClubUid=club,ClubFirstTeamUid=first,Relationship=relation,
        NativeTeamType=native_type,FileRecordTag=file_tag,UefaSeniorFirstEligible=eligible,
        SportingTableAction='KEEP_CANONICAL_ROW',Reviews=issues)


def unique(rows):
    need(len({r['TeamUid'] for r in rows})==len(rows),'Duplicate canonical TEAM UID')
    first=[r for r in rows if r['Relationship']=='FIRST_TEAM']
    need(len({r['ClubUid'] for r in first})==len(first),'Multiple first TEAMs for one CLUB')
    return rows


def table(rows,identities,competition,season):
    """Annotate a copy, preserving the entire sporting order and original keys."""
    need(integer(competition) and integer(season,1900,2200),'Explicit COMP and season required')
    by_uid={r['TeamUid']:r for r in unique(identities)};seen=set();result=[]
    for row in rows:
        uid=row['TeamUid']
        need(integer(uid) and uid not in seen,f'Duplicate/invalid TEAM in COMP {competition}, season {season}: {uid}')
        seen.add(uid)
        need(uid in by_uid,f'Unbound canonical TEAM in COMP {competition}, season {season}: {uid}')
        result.append(dict(SportingRow=copy.deepcopy(row),Team=copy.deepcopy(by_uid[uid])))
    return result


def runtime_projection(data):
    need(data.get('Status')=='READ_ONLY_RUNTIME_SNAPSHOT_NOT_ALLOCATION' and data.get('ExecutableSha256')==GAME
         and data.get('RemoteWrites') is False and data.get('RemoteCalls') is False,'Reviewed read-only FM08 snapshot required')
    rows=[];pointers=set();clubs=set()
    for r in data['ClubFirstTeams']:
        ptr,cp=r['TeamPointer'],r['ClubPointer'];header=r['ClubFirstTeamList']
        need(integer(ptr,65536,4294967295) and integer(cp,65536,4294967295) and ptr not in pointers and cp not in clubs,'Duplicate/invalid first TEAM or CLUB pointer')
        need(header['Address']==cp+0x64 and integer(header['Count'],1,127),'Unbound CLUB first TEAM list')
        pointers.add(ptr);clubs.add(cp)
        row=classify(r['TeamUid'],r['ClubUid'],r['TeamUid'],r['TeamType'],relation='FIRST_TEAM')
        need(type(r['SeniorEligible']) is bool and r['SeniorEligible']==row['UefaSeniorFirstEligible'],'Snapshot eligibility/type disagreement')
        row['Evidence']='CLUB_FIRST_LIST_AND_RUNTIME_TEAM_DWORD_3C';rows.append(row)
    excluded=data.get('NonQualifyingCanonicalTeams',dict(Source='CANONICAL_TEAM_CONTAINER_ID14_TYPE3C',Rows=[]))
    need(excluded['Source']=='CANONICAL_TEAM_CONTAINER_ID14_TYPE3C','Unbound nonqualifying source')
    for r in excluded['Rows']:
        raw=bytes.fromhex(r['IdentityAndTypeHex']);need(len(raw)==8,'Canonical TEAM UID/type pair must be eight bytes')
        uid,kind=struct.unpack('<ii',raw);ptr=r['TeamPointer']
        need(integer(ptr,65536,4294967295) and ptr not in pointers and integer(kind,1,255),'Unbound/duplicate excluded TEAM pointer/type')
        pointers.add(ptr)
        row=classify(uid,native_type=kind,relation='NON_FIRST_TEAM')
        row['Evidence']='CANONICAL_TEAM_CONTAINER_ID14_TYPE3C_NO_PARENT_IN_CAPTURE';rows.append(row)
    unique(rows)
    need(len(rows)<=data['TeamContainer']['Count'],'Classified rows exceed canonical TEAM container')
    tables=[dict(CompetitionUid=t['Uid'],Season=t['Season'],Rows=table(t['Rows'],rows,t['Uid'],t['Season'])) for t in data['CompletedDomesticTables']]
    return rows,tables


def source_projection(overview_path):
    # Import at the call boundary: the standalone source-list reader also uses
    # this model, while its raw read_lists function has no model/load recursion.
    import club_team_source as source_lists
    path=Path(overview_path).resolve();r=json.loads(path.read_text(encoding='utf-8-sig'));source=Path(r['source'])
    need(r.get('status')=='PASS_FULL_RANGE_TYPE10_OVERVIEW_IDENTITY_CANDIDATES_NOT_SELECTION' and r.get('native_writes')==0,'Reviewed source overview required')
    need(r['builder_sha256']==wb.digest(Path(overview.__file__)),'Overview producer changed')
    source_files=wb.inventory(source);need(source_files==r['source_files'],'Source changed since overview')
    native=path.parent/'native-clubs.json'
    need(wb.digest(native)==r['native_report_sha256'],'Native TEAM overview changed')
    parser_paths=(Path(__file__).resolve(),Path(tail.__file__).resolve(),audit.READERS,Path(audit.__file__).resolve(),
        Path(overview.__file__).resolve(),Path(source_lists.__file__).resolve(),Path(source_lists.tail.__file__).resolve(),
        Path(source_lists.names.__file__).resolve(),audit.COMP_SCHEMA)
    binding=dict(kind='NATIVE_DATABASE_FILES',source=str(source),source_files=source_files,overview=str(path),overview_sha256=wb.digest(path),
        native_report_sha256=r['native_report_sha256'],parser_pins={str(p):wb.digest(p)for p in parser_paths})
    key=json.dumps(binding,sort_keys=True,ensure_ascii=True)
    with _CACHE_LOCK:cached=_SOURCE_CACHE.get(key)
    if cached is not None:
        restored=json.loads(cached)
        return restored['rows'],restored['binding']
    raw=json.loads(native.read_text(encoding='utf-8-sig'))
    need(raw['NativeWrites']==0 and len(raw['Rows'])==r['full_type10_count'],'Native TEAM overview count differs')
    reader=audit.load_pure(audit.READERS,'team_identity_names')
    labels,_=reader.language_tables(next(block for lang,block in audit.language_blocks((source/'lang_db.dat').read_bytes()) if lang==8))
    names={x['uid']:x['names'][0] for x in labels['club']}
    client=audit.native_body(source/'client_db.dat')
    families,_,_=reader.client_club_families(client,[x['uid'] for x in labels['club']])
    server=audit.native_body(source/'server_db.dat');rows=[];indices=set()
    for t in raw['Rows']:
        start,end,index,uid=(t[k] for k in ('RecordStart','RecordFooter','TeamIndex','TeamUID'))
        need(integer(index,0) and index not in indices and 8<=start<end<=len(server)-8,'Duplicate TEAM index or invalid source span')
        indices.add(index)
        need(server[start]==10 and struct.unpack_from('<ii',server,end)==(index,uid),'Native TEAM tag/footer differs')
        parsed=tail.record(server,t,len(families));f=families[parsed['FamilyIndex']]
        row=classify(uid,club=f['uid'],file_tag=10)
        if parsed['FamilyIndex']!=t['FamilyIndexCandidate']:row['Reviews'].append('LEGACY_FAMILY_RESOLVER_DISAGREEMENT')
        row.update(TeamIndex=index,FamilyIndex=f['index'],StoredTeamKind=parsed['StoredTeamKind'],
            Evidence='COMPLETE_STRUCTURED_TEAM_TAIL_INVERSE_AND_TYPED_CLIENT',
            NameEN=parsed['FullNameOverride'] or names[f['uid']],ClubNameEN=names[f['uid']],
            FullNameOverride=parsed['FullNameOverride'],ShortNameOverride=parsed['ShortNameOverride'],
            LegacyFamilyIndexCandidate=t['FamilyIndexCandidate'],TailProof={k:parsed[k] for k in ('TailStart','TailBytes','TailSha256','FamilyFieldOffset','StoredKindFieldOffset')})
        rows.append(row)
    schema=audit.load_pure(audit.COMP_SCHEMA,'team_identity_structure_comp')
    comps=schema.find_client_comp_table(client,len(labels['comp']))
    need([c['uid']for c in comps['records']]==[c['uid']for c in labels['comp']],'Source COMP/LANG identities differ')
    comp_source=schema.find_server_comp_table(server,comps)
    clubs,structure=source_lists.read_lists(server,client,families,comp_source['count_offset'],reader,{t['TeamIndex']:t for t in rows})
    rows=attach_source_structure(rows,clubs)
    binding['source_structure']=dict(structure,EmptyClubUids=[c['ClubUid']for c in clubs if not c['SourceTeamSlots']],
        EvidenceLevel='COMPLETE_SOURCE_SERIALIZATION_NOT_OBSERVED_RUNTIME',ExpectedExecutableSha256=GAME)
    need(wb.inventory(source)==r['source_files'],'Source changed during team projection')
    rows=unique(rows)
    serialized=json.dumps(dict(rows=rows,binding=binding),ensure_ascii=False,separators=(',',':')).encode('utf-8')
    if len(serialized)<=_CACHE_ENTRY_BYTES:
        with _CACHE_LOCK:
            if key not in _SOURCE_CACHE and len(_SOURCE_CACHE)>=2:_SOURCE_CACHE.pop(next(iter(_SOURCE_CACHE)))
            _SOURCE_CACHE[key]=serialized
    return rows,binding


def attach_source_structure(rows,clubs):
    """Add initial-file facts; runtime fields/eligibility remain independent."""
    result=copy.deepcopy(rows);by_index={r['TeamIndex']:r for r in result};seen=set()
    need(len(by_index)==len(rows),'Duplicate source TEAM index')
    for club in clubs:
        slots=club['SourceTeamSlots'];need(club['SourceListResolved'] and slots is not None,'Unresolved source CLUB TEAM list')
        need(club['SourceFirstTeamIndex']==(slots[0]['TeamIndex']if slots else None)
             and club['SourceFirstTeamUid']==(slots[0]['TeamUid']if slots else None),'Source first TEAM differs from ordered slot zero')
        for position,slot in enumerate(slots):
            need(slot['Position']==position,'Source CLUB TEAM slot order differs')
            index=slot['TeamIndex']
            if index not in by_index:continue # Unknown source kinds stay in the CLUB report; never invent their TEAM rows.
            row=by_index[index]
            need(index not in seen and row['TeamUid']==slot['TeamUid'] and row['FamilyIndex']==club['ClubIndex']
                 and row['ClubUid']==club['ClubUid'],'Source CLUB/TEAM identity conflict')
            stored=row['StoredTeamKind']
            need(type(stored)is int and 0<=stored<=255
                 and slot['SerializedNativeTypeSigned']==(stored if stored<128 else stored-256),'Source TEAM signed type differs')
            seen.add(index)
            row['SourceStructure']=dict(ClubFirstTeamUid=club['SourceFirstTeamUid'],ClubFirstTeamIndex=club['SourceFirstTeamIndex'],
                Position=slot['Position'],Relationship='FIRST_TEAM'if slot['Position']==0 else'NON_FIRST_TEAM',
                SerializedNativeTypeSigned=slot['SerializedNativeTypeSigned'],Reviews=copy.deepcopy(club['Reviews']),
                EvidenceLevel='SOURCE_SERIALIZATION_NOT_OBSERVED_RUNTIME',RuntimeObserved=False)
    need(seen==set(by_index),'Supported source TEAM missing from ordered CLUB lists')
    return result


def save(rows,tables,binding,output):
    output=Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New TEAM report under Workbench/runs required')
    output.mkdir(parents=True)
    counts=collections.Counter('ELIGIBLE' if r['UefaSeniorFirstEligible'] is True else 'INELIGIBLE' if r['UefaSeniorFirstEligible'] is False else 'REVIEW' for r in rows)
    result=dict(schema=2 if binding['kind']=='NATIVE_DATABASE_FILES'else 1,status='SOURCE_BOUND_TEAM_DIAGNOSTICS_NOT_UNIVERSAL_MAPPING_OR_WRITE_ADMISSION',binding=binding,rows=rows,tables=tables,
        counts=dict(counts),builder_sha256=wb.digest(Path(__file__)),database_writes=0,game_accessed=False,
        limits=['SourceStructure is source-file order/type evidence, not an observed runtime world or transfer approval',
                'File record tag10 alone does not establish runtime type0 or first-team membership',
                'Nonzero native types are not labeled as specific reserve/youth categories',
                'No automatic parent substitution,club creation or transfer/UEFA allocation approval'])
    wb.dump_new(output/'RESULT.json',result);return result


def load(path,expected_source_files):
    path=Path(path).resolve();r=json.loads(path.read_text(encoding='utf-8-sig'))
    need(r.get('schema')==2 and r.get('status')=='SOURCE_BOUND_TEAM_DIAGNOSTICS_NOT_UNIVERSAL_MAPPING_OR_WRITE_ADMISSION','Unsupported source TEAM diagnostic report; regenerate current schema2')
    need(r['binding']['kind']=='NATIVE_DATABASE_FILES' and r['binding']['source_files']==expected_source_files,'TEAM evidence belongs to another source/world')
    need(r['builder_sha256']==wb.digest(Path(__file__)),'TEAM evidence producer changed')
    rows,binding=source_projection(r['binding']['overview'])
    need(binding==r['binding'] and rows==r['rows'] and r['tables']==[],'TEAM evidence differs from independently rebuilt source projection')
    return {row['TeamUid']:row for row in rows}


def annotate_preview(preview,path,expected_source_files):
    result=copy.deepcopy(preview);rows=load(path,expected_source_files)
    uids={int(t['TeamUID']) for t in preview['roster_teams']}
    owner=int(preview['ownership'].get('OwnerTeamUIDVerified',-1))
    if owner>0:uids.add(owner)
    result['team_identity_diagnostics']=[rows.get(uid,dict(TeamUid=uid,Status='NOT_IN_SOURCE_TEAM_REPORT_REQUIRES_REVIEW')) for uid in sorted(uids)]
    result['team_diagnostics_scope']='Includes ordered source first-TEAM and serialized type facts. Runtime first-TEAM/type remain separate and unobserved. No write approval.'
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--overview',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    rows,binding=source_projection(a.overview);r=save(rows,[],binding,a.output)
    print(json.dumps(dict(status=r['status'],rows=len(rows),counts=r['counts'],game_accessed=False)))
