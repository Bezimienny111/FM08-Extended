"""Read ordered source CLUB->TEAM lists; never infer a live FM world or approve edits."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
import club_names as names
import conversion_audit as audit
import family_team_tail as tail
import team_identity as identity
import workbench as wb


def need(ok,why):
    if not ok:raise ValueError(why)


def footer_candidates(server,end,families):
    """One bounded pass; candidates are validated as complete chained records below."""
    need(sys.byteorder=='little' and 8<=end<=len(server),'Little-endian bounded source required')
    uids=[r['uid'] for r in families];result=[[] for _ in uids]
    for alignment in range(4):
        stop=end-(end-alignment)%4;words=memoryview(server)[alignment:stop].cast('I')
        for at in range(len(words)-1):
            index=words[at]
            if index<len(uids) and words[at+1]==uids[index]:result[index].append(alignment+4*at)
    return [sorted(positions)for positions in result]


def join_club(index,uid,children,teams):
    """Preserve every source slot; an unparsed first entry is not replaced."""
    rows=[];reviews=[]
    for i,team_index in enumerate(children):
        team=teams.get(team_index)
        if team is None:
            reviews.append('TEAM_INDEX_NOT_IN_SUPPORTED_SOURCE_MODEL:'+str(team_index))
            rows.append(dict(Position=i,TeamIndex=team_index,TeamUid=None,SerializedNativeTypeSigned=None));continue
        need(team['FamilyIndex']==index,'Source CLUB TEAM list conflicts with typed TEAM FAMILY reference')
        stored=team['StoredTeamKind'];need(type(stored)is int and 0<=stored<=255,'Invalid serialized TEAM type byte')
        rows.append(dict(Position=i,TeamIndex=team_index,TeamUid=team['TeamUid'],SerializedNativeTypeSigned=stored if stored<128 else stored-256))
    return dict(ClubIndex=index,ClubUid=uid,SourceTeamSlots=rows,SourceFirstTeamIndex=children[0]if children else None,
        SourceFirstTeamUid=rows[0]['TeamUid']if rows else None,Reviews=reviews,
        SourceListResolved=True,
        EvidenceLevel='SOURCE_ORDERED_LIST_AND_STATIC_SERIALIZER_NOT_OBSERVED_RUNTIME',
        RuntimeFirstTeamUid=None,UefaEligibilityApproved=False)


def read_lists(server,client,families,comp_start,reader,teams):
    need(families and all(f['index']==i for i,f in enumerate(families)),'Sequential typed CLIENT FAMILY required')
    candidates=footer_candidates(server,comp_start,families)
    prefixes=[names.slots(client,f['start'],reader)for f in families]
    headers=[];at=server.find(struct.pack('<i',len(families)),0,comp_start)
    while at>=0:
        try:
            if names.slots(server,at+4,reader,True)[0]==prefixes[0][0]:headers.append(at)
        except (ValueError,struct.error,UnicodeError,IndexError):pass
        at=server.find(struct.pack('<i',len(families)),at+1,comp_start)
    need(len(headers)==1,'Missing/ambiguous typed SERVER FAMILY table header')
    cursor=headers[0]+4;rows=[]
    for i,f in enumerate(families):
        prefix,payload=names.slots(server,cursor,reader,True);expected=prefixes[i]
        need(prefix==expected[0],'SERVER FAMILY typed prefix differs from CLIENT')
        block=client[expected[1]:expected[4]];valid=[]
        for end in candidates[i]:
            if end<=payload:continue
            if i+1==len(families):
                if end+8!=comp_start:continue
            else:
                try:
                    if names.slots(server,end+8,reader,True)[0]!=prefixes[i+1][0]:continue
                except (ValueError,struct.error,UnicodeError,IndexError):continue
            start=server.find(block,payload,end)
            while start>=0:
                list_at=start+len(block)
                try:
                    suffix=tail.decode(server[list_at:end]);children=suffix['TeamIndices'];extent=1+4*len(children)
                    joined=join_club(i,f['uid'],children,teams);joined['SuffixProof']=dict(Bytes=end-list_at,
                        Sha256=hashlib.sha256(server[list_at:end]).hexdigest(),CompleteInverse=True,
                        ReferenceRows=len(suffix['OpaqueReferenceRowsHex']),TripleReferenceRows=len(suffix['OpaqueTripleReferenceRowsHex']),
                        KitRows=len(suffix['OpaqueKitRowsHex']))
                    valid.append((end,list_at,extent,joined))
                except ValueError:pass
                start=server.find(block,start+1,end)
        need(len(valid)==1,'Missing/ambiguous bounded source CLUB TEAM list at FAMILY '+str(i))
        end,list_at,extent,row=valid[0]
        row.update(RecordStart=cursor,RecordFooter=end,ListOffset=list_at,ListBytes=extent,
                   ListSha256=hashlib.sha256(server[list_at:list_at+extent]).hexdigest()if list_at is not None else None,
                   RemainingOpaqueSuffixBytes=end-list_at-extent if list_at is not None else None,
                   WholeRecordSha256=hashlib.sha256(server[cursor:end+8]).hexdigest())
        rows.append(row);cursor=end+8
    need(cursor==comp_start,'FAMILY chain does not end at independently typed COMP table')
    seen={}
    for club in rows:
        for team in club['SourceTeamSlots']or[]:
            index=team['TeamIndex'];need(index not in seen,'Source TEAM belongs to multiple CLUB lists');seen[index]=club['ClubIndex']
    return rows,dict(CountOffset=headers[0],EndOffset=cursor,FamilyRows=len(rows),TeamSlots=len(seen),
        UnresolvedFamilyLists=sum(not r['SourceListResolved']for r in rows),
        ParsedTeamsNotInResolvedLists=sorted(set(teams)-set(seen)))


def projection(model_path):
    model_path=Path(model_path).resolve()
    model=json.loads(model_path.read_text(encoding='utf-8-sig'));source=Path(model['binding']['source']);before=wb.inventory(source)
    teams=identity.load(model_path,before);by_index={t['TeamIndex']:t for t in teams.values()}
    reader=audit.load_pure(audit.READERS,'club_team_source');schema=audit.load_pure(audit.COMP_SCHEMA,'club_team_source_comp')
    client=audit.native_body(source/'client_db.dat');server=audit.native_body(source/'server_db.dat')
    labels,_=reader.language_tables(next(b for l,b in audit.language_blocks((source/'lang_db.dat').read_bytes())if l==8))
    families,_,_=reader.client_club_families(client,[r['uid']for r in labels['club']])
    comps=schema.find_client_comp_table(client,len(labels['comp']));need([r['uid']for r in comps['records']]==[r['uid']for r in labels['comp']],'COMP/LANG identity mismatch')
    comp_source=schema.find_server_comp_table(server,comps)
    rows,binding=read_lists(server,client,families,comp_source['count_offset'],reader,by_index)
    need(wb.inventory(source)==before,'Source changed during CLUB TEAM list read')
    result=dict(schema=1,status='SOURCE_ORDERED_CLUB_TEAM_LISTS_NOT_RUNTIME_ALLOCATION_OR_WRITE_ADMISSION',source=str(source),source_files=before,
        model=str(model_path),model_sha256=wb.digest(model_path),table=binding,rows=rows,
        source_code_pins={str(p):wb.digest(p)for p in(Path(__file__),Path(tail.__file__),Path(identity.__file__),Path(names.__file__),audit.READERS,audit.COMP_SCHEMA)},
        database_writes=0,game_accessed=False)
    return result


def inspect(model_path,output):
    output=Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New source-list report under Workbench/runs required')
    result=projection(model_path);output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'RESULT.json',result);return result


def load(path,expected_source_files):
    result=json.loads(Path(path).read_text(encoding='utf-8-sig'))
    need(result.get('schema')==1 and result.get('status')=='SOURCE_ORDERED_CLUB_TEAM_LISTS_NOT_RUNTIME_ALLOCATION_OR_WRITE_ADMISSION','Unsupported source CLUB TEAM report')
    need(result['source_files']==expected_source_files,'CLUB TEAM list belongs to another source')
    for path,sha in result['source_code_pins'].items():need(wb.digest(Path(path))==sha,'Source CLUB TEAM reader changed')
    rebuilt=projection(result['model'])
    need(rebuilt==result,'Source CLUB TEAM report differs from independently rebuilt source fields')
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--teams',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=inspect(a.teams,a.output);print(json.dumps(dict(status=r['status'],families=r['table']['FamilyRows'],slots=r['table']['TeamSlots'],unresolved=r['table']['UnresolvedFamilyLists'],unlisted_parsed_teams=len(r['table']['ParsedTeamsNotInResolvedLists']),reviews=sum(bool(x['Reviews'])for x in r['rows']))))
