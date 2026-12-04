"""Read existing TEAM roster and virtual-player caches without materializing them."""
import argparse,json,struct,sys
from datetime import date
from pathlib import Path
import workbench as wb

def capture(pid,package,reputations,expected_date,output):
    package=Path(package).resolve();reputations=Path(reputations).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    old=json.loads(reputations.read_text());dp=package/'uefa-deployment.json';d=json.loads(dp.read_text())
    when=date.fromisoformat(expected_date);packed=when.year<<16|(when-date(when.year,1,1)).days
    if old['Pid']!=pid or old['PackedDate']!=packed or old['MissingUids']:raise ValueError('Same-process paused reputation snapshot required')
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE,native_class_bases
    r=PrivateReadOnly(pid,package/d['Module']['Path'],d['Module']['Sha256']);proofs=[];rows=[]
    def held(at,size):
        value=r.read(at,size);proofs.append((at,value));return value
    def u32(at):return struct.unpack('<I',held(at,4))[0]
    def person(base,expected):
        prefix=held(base,8);vt,vb=struct.unpack('<2I',prefix)
        cls=native_class_bases(r,vt)
        if expected not in cls:raise ValueError('Unsupported roster object class: '+str(cls))
        if not 0x400000<=vb<0x1c04000-8:raise ValueError('Virtual-base table outside pinned EXE')
        offset=struct.unpack('<i',held(vb+4,4))[0]
        if not 16<=offset<=500:raise ValueError('Unsupported PERSON virtual-base offset')
        pp=base+offset+4;identity=held(pp,28);pvt=struct.unpack_from('<I',identity)[0]
        if '.?AVPERSON@@' not in native_class_bases(r,pvt):raise ValueError('Typed PERSON base required')
        uid=struct.unpack_from('<i',identity,0x14)[0]
        if uid<=0:raise ValueError('Positive PERSON UID required')
        return pp,uid,cls
    try:
        if r.u32(DATE)!=packed:raise ValueError('Expected paused date differs')
        teams,teamhead=r.container(0x68,100000);teamset=set(teams)
        for target in old['Rows']:
            tp=target['TeamPointer']
            if tp not in teamset:raise ValueError('Target no longer in current TEAM registry')
            raw=held(tp,0xc0);uid=struct.unpack_from('<i',raw,0x14)[0];cp=struct.unpack_from('<I',raw,0x38)[0]
            if uid!=target['Uid'] or struct.unpack_from('<i',raw,0x3c)[0]!=0 or '.?AVTEAM@@' not in native_class_bases(r,struct.unpack_from('<I',raw)[0]):raise ValueError('Senior TEAM identity differs')
            members,mh=r.pointer_list(cp+0x64,127,byte_count=True)
            if not members or members[0]!=tp:raise ValueError('CLUB first TEAM differs')
            roster,head=r.pointer_list(tp+0xb0,512,short_count=True);players=[]
            for base in roster:
                cls=native_class_bases(r,u32(base))
                if '.?AVVIRTUAL_PLAYER@@' in cls:
                    pp,puid,cls=person(base,'.?AVVIRTUAL_PLAYER@@');v=held(base,76)
                    if struct.unpack_from('<I',v,0xc)[0]!=tp:raise ValueError('Virtual roster TEAM backlink differs')
                    cache=struct.unpack_from('<I',v,0x10)[0];cached=None
                    if cache:
                        cached_pp,cached_uid,_=person(cache,'.?AVPLAYER@@')
                        if cached_uid==puid:
                            pair=struct.unpack('<2h',held(cache+0x14,4))
                            if not all(0<=x<=200 for x in pair):raise ValueError('Cached CA/PA invalid')
                            cached=dict(Uid=cached_uid,CurrentUidMatch=True,CA=pair[0],PA=pair[1])
                        else:cached=dict(Uid=cached_uid,CurrentUidMatch=False,Status='ROTATING_POOL_REUSED_NO_CA_ATTRIBUTION')
                    players.append(dict(Uid=puid,Representation='VIRTUAL_PLAYER',PersonPointer=pp,BasePointer=base,RawHex=v.hex(),ExistingCache=cached))
                elif '.?AVPLAYER@@' in cls:
                    pp,puid,cls=person(base,'.?AVPLAYER@@');pair=struct.unpack('<2h',held(base+0x14,4))
                    if not all(0<=x<=200 for x in pair):raise ValueError('Player CA/PA invalid')
                    players.append(dict(Uid=puid,Representation='PLAYER',PersonPointer=pp,BasePointer=base,CA=pair[0],PA=pair[1]))
                else:raise ValueError('Unknown roster representation: '+str(cls))
            if len({p['Uid'] for p in players})!=len(players):raise ValueError('Duplicate roster PERSON UID')
            if r.pointer_list(tp+0xb0,512,short_count=True)[1]!=head or r.pointer_list(cp+0x64,127,byte_count=True)[1]!=mh:raise ValueError('Roster changed')
            rows.append(dict(Uid=uid,Name=target['Name'],Reputation=struct.unpack_from('<H',raw,0x70)[0],
                TeamPointer=tp,ClubPointer=cp,PrimaryCompPointer=struct.unpack_from('<I',raw,0x54)[0],
                SecondaryCompPointer=struct.unpack_from('<I',raw,0x58)[0],RosterHeader=head,Players=players,
                FullPlayers=sum(p['Representation']=='PLAYER' for p in players),VirtualPlayers=sum(p['Representation']=='VIRTUAL_PLAYER' for p in players)))
        if r.u32(DATE)!=packed or r.container(0x68,100000)[1]!=teamhead:raise ValueError('World changed')
        for at,value in proofs:
            if r.read(at,len(value))!=value:raise ValueError('Observed structure changed;pause and retry')
        reads,readbytes=r.reads,r.bytes_read
    finally:r.close()
    output.mkdir(parents=True,exist_ok=False)
    result=dict(Status='PASS_EXISTING_ROSTER_REPRESENTATIONS_AND_UID_MATCHED_CACHES_NOT_MATCH_LINEUPS',Pid=pid,PackedDate=packed,
        Rows=rows,Reads=reads,ReadBytes=readbytes,GameCalls=0,GameWrites=0,Materializations=0,
        InputPins={str(p):wb.digest(p) for p in (dp,reputations,Path(__file__),wb.ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions/ram_c68760.c')},
        Limits=['Roster membership is not actual match selection or proof of a particular simulation path',
            'Virtual CA is reported only for an already materialized cached object with matching UID;no materialization invoked',
            'Rotating cached object with another UID is explicitly excluded from virtual ability attribution'])
    wb.dump_new(output/'RESULT.json',result)
    return {k:v for k,v in result.items() if k not in ('Rows','InputPins','Limits')}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('pid','package','reputations','expected-date','output'):p.add_argument('--'+key,type=int if key=='pid' else str,required=True)
    a=p.parse_args();print(json.dumps(capture(a.pid,a.package,a.reputations,a.expected_date,a.output)))
