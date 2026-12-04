"""Independent bounded binary and semantic readback of technical releases."""
from collections import Counter
import itertools
import json
from pathlib import Path
import struct
import zlib
import relation_snapshot as rs
import workbench as wb


class NativeStream:
    def __init__(self,path):
        self.file=Path(path).open('rb');self.file.read(9)
        self.decoder=zlib.decompressobj();self.pending=b'';self.buffer=b'';self.total=0;self.done=False
    def read(self,n):
        if not 0<=n<=1048576:raise ValueError('Bounded read required')
        while len(self.buffer)<n and not self.done:
            chunk=self.pending or self.file.read(65536)
            if not chunk:
                if not self.decoder.eof:raise ValueError('Truncated compressed input')
                self.done=True;break
            block=self.decoder.decompress(chunk,1048576)
            self.pending=self.decoder.unconsumed_tail;self.buffer+=block;self.total+=len(block)
            if self.total>1073741824 or self.decoder.unused_data:raise ValueError('Unexpected compressed native size/trailer')
        result,self.buffer=self.buffer[:n],self.buffer[n:]
        return result
    def close(self):self.file.close()


def verify_people(source,fixture,spans,field_changes=(),additional_edits=()):
    old,new=NativeStream(source),NativeStream(fixture);position=0;removed=0
    def same(size):
        while size:
            step=min(size,1048576);a,b=old.read(step),new.read(step)
            if len(a)!=step or a!=b:raise ValueError('Unplanned PEOPLE byte change')
            size-=step
    try:
        edits=[(at,length,'release',None) for at,length in spans]
        edits.extend((at,len(value),'field',value) for at,value in field_changes)
        edits.extend((at,length,'replace',value) for at,length,value in additional_edits)
        for at,length,kind,value in sorted(edits):
            if at<position or length<=0:raise ValueError('Invalid release contract span')
            same(at-position)
            if kind=='replace':
                left=length
                while left:
                    chunk=old.read(min(left,1048576))
                    if not chunk:raise ValueError('Truncated composed PERSON replacement')
                    left-=len(chunk)
                for offset in range(0,len(value),1048576):
                    part=value[offset:offset+1048576]
                    if new.read(len(part))!=part:raise ValueError('Composed PERSON replacement differs')
                position=at+length;removed+=length-len(value);continue
            if kind=='field':
                if len(old.read(length))!=length or new.read(length)!=value:raise ValueError('Planned fixed field differs')
                position=at+length;continue
            prefix=bytearray(old.read(28));actual=new.read(28)
            if len(prefix)!=28:raise ValueError('Truncated HUMAN')
            struct.pack_into('<i',prefix,0,-1);struct.pack_into('<HH',prefix,5,0,1900);prefix[27]=0
            if actual!=prefix:raise ValueError('Released HUMAN differs')
            left=length
            while left:
                part=old.read(min(left,1048576))
                if not part:raise ValueError('Missing old contract bytes')
                left-=len(part)
            position=at+28+length;removed+=length
        while True:
            a,b=old.read(1048576),new.read(1048576)
            if a!=b:raise ValueError('Unplanned PEOPLE suffix change')
            if not a:break
    finally:old.close();new.close()
    return removed


def verify(run,source_export):
    run,source_export=Path(run).resolve(),Path(source_export).resolve();output=run/'independent-export'
    plan=json.loads((run/'plan.json').read_text(encoding='utf-8'))
    if plan['purpose']!='TECHNICAL_FIXTURE_NOT_FOR_RELEASE' or plan['operation']!='release':raise ValueError('Not a release fixture')
    proof,_=rs.verify(source_export);rs.verify(output)
    if proof['files']!=plan['source_pins']:raise ValueError('Wrong release source snapshot')
    actions={a['uid']:a for a in plan['actions']};persons={};spans=[];count=0;owners_checked=0
    if len(actions)!=len(plan['actions']):raise ValueError('Duplicate release actions')
    for old,new in itertools.zip_longest(rs.records(source_export,'players.csv'),rs.records(output,'players.csv')):
        if old is None or new is None or old['UID']!=new['UID']:raise ValueError('Player identity/count changed')
        expected=dict(old);uid=int(old['UID']);count+=1
        if uid in actions:expected['ClubIndexCandidate']='0';persons[uid]=int(old['PersonIndex'])
        if new!=expected:raise ValueError('Player field changed outside release owner '+str(uid))
    offset_fields={'OwnerFieldOffset','ContractPayloadOffset','PersonStartOffset','PersonFooterOffset'}
    for old,new in itertools.zip_longest(rs.records(source_export,'ownership.csv'),rs.records(output,'ownership.csv')):
        if old is None or new is None or old['PersonUID']!=new['PersonUID']:raise ValueError('Owner identity/count changed')
        uid=int(old['PersonUID']);expected={k:v for k,v in old.items() if k not in offset_fields}
        if uid in actions:
            if old['OwnerTeamUIDVerified']!=str(actions[uid]['expected_owner_uid']):raise ValueError('Old release owner differs')
            spans.append((int(old['OwnerFieldOffset']),int(old['ContractBytes'])))
            expected.update(Status='TYPED_FREE_PLAYER',OwnerTeamIndex='-1',OwnerFamilyReference='-1',OwnerTeamUIDVerified='-1',OwnerTeamUIDCandidates='',RosterTeamUIDs='',ContractCount='0',ContractBytes='0',WeeklyWageRaw='0',ContractEndDateFM='')
            owners_checked+=1
        if {k:v for k,v in new.items() if k not in offset_fields}!=expected:raise ValueError('Unexpected logical ownership change '+str(uid))
    if owners_checked!=len(actions) or len(persons)!=len(actions):raise ValueError('Missing released player')
    removed=verify_people(Path(plan['source'])/'people_db.dat',run/'database-fixture/people_db.dat',spans)
    def memberships(folder):return Counter((int(r['PersonIndex']),int(r['TeamUID'])) for r in rs.records(folder,'rosters.csv'))
    expected=memberships(source_export)
    for uid,a in actions.items():
        member=(persons[uid],a['expected_owner_uid'])
        if expected[member]!=1:raise ValueError('Release roster is not unique')
        expected.pop(member)
    if memberships(output)!=expected:raise ValueError('Unplanned release roster delta')
    for name in ('loans.csv','future-transfers.csv','retirements.csv'):
        if wb.digest(source_export/name)!=wb.digest(output/name):raise ValueError('Unrelated release table changed '+name)
    oldteams=list(rs.records(source_export,'clubs.csv'));newteams=list(rs.records(output,'clubs.csv'))
    reduction=Counter(a['expected_owner_uid'] for a in actions.values())
    for team in oldteams:team['RosterCount']=str(int(team['RosterCount'])-reduction[int(team['TeamUID'])])
    if oldteams!=newteams:raise ValueError('Unexpected TEAM field change')
    if wb.inventory(Path(plan['source']))!=plan['source_pins']:raise ValueError('Release source changed')
    result=dict(status='PASS_INDEPENDENT_RELEASE_FIXTURE_READBACK',actions=len(actions),players_checked=count,
                exact_people_binary_delta=True,removed_contract_bytes=removed,ca_pa_names_dates_preserved=True,
                active_free_player=True,retirement_added=False,exact_roster_delta=True,loans_futures_retirements_unchanged=True,
                source_unchanged=True,SI='PENDING',new_career='PENDING',production_approved=False)
    wb.dump_new(run/'INDEPENDENT_VALIDATION.json',result);return result


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',required=True);p.add_argument('--source-export',required=True)
    a=p.parse_args();print(json.dumps(verify(a.run,a.source_export),indent=2))
