"""Bounded type10 DAT TEAM tail, preserving opaque fields; no database writes."""
import struct
import hashlib
import conversion_audit as audit

Cursor=audit.load_pure(audit.READERS,'workbench_team_tail_strings').Cursor


def need(ok,why):
    if not ok:raise ValueError(why)


def text(value):
    need(isinstance(value,str),'TEAM override must be text')
    raw=value.encode('utf-16-le');units=len(raw)//2
    need(units<=8192,'TEAM override exceeds supported string bound')
    return struct.pack('<i',units)+raw+(b'\0\0' if units else b'')


def encode(row):
    refs=row['OpaqueReferences'];prefix=bytes.fromhex(row['OpaquePrefixHex']);flags=bytes.fromhex(row['OpaqueFlagsHex'])
    need(len(refs)<=255 and all(type(v) is int and -2147483648<=v<=2147483647 for v in refs),'Invalid opaque TEAM reference list')
    need(len(prefix)==21 and len(flags)==3 and flags[:2]==b'\0\0','Unsupported fixed TEAM tail prefix/flags')
    need(type(row['StoredTeamKind']) is int and 0<=row['StoredTeamKind']<=255,'Invalid stored TEAM kind')
    need(type(row['FamilyIndex']) is int and 0<=row['FamilyIndex']<2147483647,'Invalid source FAMILY index')
    need(all(type(row[k]) is int and 0<=row[k]<=255 for k in ('FullNameFlag','ShortNameFlag')),'Invalid opaque TEAM string flags')
    return (bytes([len(refs)])+b''.join(struct.pack('<i',v) for v in refs)+prefix+bytes([row['StoredTeamKind']])+flags
            +struct.pack('<i',row['FamilyIndex'])+text(row['FullNameOverride'])+bytes([row['FullNameFlag']])
            +text(row['ShortNameOverride'])+bytes([row['ShortNameFlag']]))


def decode(raw,family_count):
    need(type(family_count) is int and family_count>0,'Typed FAMILY count required')
    need(isinstance(raw,bytes) and 40<=len(raw)<=40000,'TEAM tail length outside supported bounds')
    c=Cursor(raw);count=c.byte();refs=[c.integer() for _ in range(count)]
    prefix=c.take(21);kind_offset=c.at;kind=c.byte();flags=c.take(3);family_offset=c.at;family=c.integer()
    full=c.string();ff=c.byte();short=c.string();sf=c.byte()
    need(c.at==len(raw),'Unread bytes after complete TEAM tail')
    need(0<=family<family_count,'TEAM FAMILY index not in typed CLIENT table')
    row=dict(OpaqueReferences=refs,OpaquePrefixHex=prefix.hex(),StoredTeamKind=kind,OpaqueFlagsHex=flags.hex(),FamilyIndex=family,
        FullNameOverride=full,FullNameFlag=ff,ShortNameOverride=short,ShortNameFlag=sf)
    need(encode(row)==raw,'Whole TEAM tail inverse differs')
    return dict(row,StoredKindOffset=kind_offset,FamilyOffset=family_offset,TailBytes=len(raw),TailSha256=hashlib.sha256(raw).hexdigest())


def record(server,row,family_count):
    start,end,index,uid=(row[k] for k in ('RecordStart','RecordFooter','TeamIndex','TeamUID'))
    need(all(type(v) is int for v in (start,end,index,uid)) and 8<=start<end<=len(server)-8,'Invalid source TEAM record span')
    need(server[start]==10 and struct.unpack_from('<ii',server,end)==(index,uid)
         and struct.unpack_from('<i',server,start-8)[0]==index-1,'TEAM serialization tag/index/UID differs')
    count_at=start+63+4*server[start+62]
    need(count_at+2<=end,'TEAM roster header crosses record')
    count=struct.unpack_from('<H',server,count_at)[0];tail_at=count_at+2+4*count
    need(count==row['RosterCount'] and tail_at<=end,'TEAM roster extent differs')
    parsed=decode(server[tail_at:end],family_count)
    parsed.update(TailStart=tail_at,FamilyFieldOffset=tail_at+parsed['FamilyOffset'],StoredKindFieldOffset=tail_at+parsed['StoredKindOffset'])
    return parsed
