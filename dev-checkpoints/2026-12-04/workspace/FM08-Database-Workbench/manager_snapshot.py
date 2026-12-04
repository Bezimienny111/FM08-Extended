"""Read-only current TEAM heads and supported type1 staff profiles."""
import argparse
from bisect import bisect_right
from datetime import date,timedelta
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import name_snapshot as ns
import native_export as ne
import workbench as wb


def validate(teams):
    if not isinstance(teams,list) or not teams or any(type(uid) is not int or not 0<uid<2147483647 for uid in teams) or len(set(teams))!=len(teams):raise ValueError('Unique positive TEAM UIDs required')


def merged(ranges):
    result=[]
    for at,end in sorted(set(ranges)):
        if at<0 or end<=at:raise ValueError('Bounded manager raw range required')
        if result and at<=result[-1][1]:result[-1]=(result[-1][0],max(end,result[-1][1]))
        else:result.append((at,end))
    return result


def verify(source,report,teams):
    if report.get('Status')!='READ_ONLY_SCOPED_MANAGER_FRAMES_AND_SUPPORTED_PROFILES' or [r['TeamUid'] for r in report['Teams']]!=teams:raise ValueError('Wrong manager scope/report')
    confidence=report['Confidence'];header=confidence['Header'];count=confidence['Count'];end=confidence['End']
    if type(count) is not int or not 0<count<=report['PersonHeaderCount'] or end!=header+4+17*count or header<max(t['RecordFooter']+8 for t in report['Teams']):raise ValueError('Invalid confidence table bounds')
    blocks=dict(ns.read_ranges(Path(source)/'server_db.dat',merged([(t['RecordStart'],t['RecordFooter']+8) for t in report['Teams']]+[(header,end)])))
    def lookup(parts,at,size):
        starts=sorted(parts);index=bisect_right(starts,at)-1
        if index<0 or at+size>starts[index]+len(parts[starts[index]]):raise ValueError('Manager offset outside bounded source block')
        return parts[starts[index]][at-starts[index]:at-starts[index]+size]
    raw=lookup(blocks,header,end-header)
    if struct.unpack_from('<i',raw)[0]!=count or len(confidence['Rows'])!=count or hashlib.sha256(raw).hexdigest().lower()!=confidence['Sha256'].lower():raise ValueError('Confidence table hash/count differs')
    for i,row in enumerate(confidence['Rows']):
        b=raw[4+17*i:4+17*(i+1)];person=struct.unpack_from('<i',b,1)[0]
        if row['Offset']!=header+4+17*i or row['Ordinal']!=i or bytes.fromhex(row['RawHex'])!=b or row['PersonIndex']!=person or b[0]!=0 or not -1<=person<report['PersonHeaderCount'] or struct.unpack_from('<2i',b,9)!=(i,-1):raise ValueError('Confidence raw row differs')
    for t in report['Teams']:
        start,footer=t['RecordStart'],t['RecordFooter']
        if lookup(blocks,start,1)!=b'\x0a' or struct.unpack('<2i',lookup(blocks,footer,8))!=(t['TeamIndex'],t['TeamUid']) or t['ManagerOffset']!=start+23:raise ValueError('Manager TEAM typed identity differs')
        if struct.unpack('<i',lookup(blocks,t['ManagerOffset'],4))[0]!=t['ManagerPersonIndex']:raise ValueError('Manager TEAM head slot differs')
        if not -1<=t['ManagerPersonIndex']<report['PersonHeaderCount']:raise ValueError('Manager PERSON index outside native count')
        staff=t['Staff'];at=t['StaffOffset']
        if lookup(blocks,at,1)[0]!=len(staff) or [struct.unpack('<i',lookup(blocks,at+1+4*i,4))[0] for i in range(len(staff))]!=staff:raise ValueError('Manager TEAM staff list differs')
    ranges=[(0,4)]+[(h['RecordStart'],h['RecordFooter']+8) for h in report['Heads']]
    ranges += [(at,at+1) for h in report['Heads'] for at in (h['AttributeOffsets'] or {}).values()]
    people=dict(ns.read_ranges(Path(source)/'people_db.dat',merged(ranges))) if ranges else {}
    if struct.unpack('<i',lookup(people,0,4))[0]!=report['PersonHeaderCount']:raise ValueError('Manager native PERSON count differs')
    heads={};attributes=0
    for h in report['Heads']:
        start,footer,owner=h['RecordStart'],h['RecordFooter'],h['OwnerOffset'];record=lookup(people,start,footer+8-start)
        if h['Uid']<=0 or h['Uid'] in heads or not 0<=h['PersonIndex']<report['PersonHeaderCount'] or struct.unpack_from('<i',record)[0]!=h['PersonIndex'] or record[4]!=h['PersonType'] or struct.unpack_from('<2i',record,footer-start)!=(h['PersonIndex'],h['Uid']):raise ValueError('Manager PERSON header/footer differs')
        if hashlib.sha256(record).hexdigest().lower()!=h['RecordSha256'].lower() or not start+19<=owner<=footer-28:raise ValueError('Manager PERSON hash/owner extent differs')
        if struct.unpack_from('<i',record,owner-start)[0]!=h['OwnerTeamIndex'] or record[owner-start+4]!=h['Role']:raise ValueError('Manager HUMAN employment differs')
        day,year=struct.unpack_from('<HH',record,owner-start+5)
        if not 1900<=year<=2100 or day>=(366 if date(year,12,31).timetuple().tm_yday==366 else 365) or (date(year,1,1)+timedelta(days=day)).isoformat()!=h['JoinedDateFM']:raise ValueError('Manager joined date differs')
        profile=h['Profile']
        if profile is not None:
            r=profile['Record']
            if h['PersonType']!=1 or (r['Id'],r['PersonIndex'],r['PersonOffset'],r['RecordLength'],r['OwnerOffset'],r['ClubIndex'],r['ClubRoleRaw'],r['ContractBytes'])!=(h['Uid'],h['PersonIndex'],start,len(record),owner,h['OwnerTeamIndex'],h['Role'],h['ContractBytes']):raise ValueError('Scoped manager profile identity differs')
            if struct.unpack_from('<2h',record,11)!=(profile['CurrentAbility'],profile['PotentialAbility']):raise ValueError('Manager CA/PA differs')
            if set(h['AttributeOffsets'])!=set(profile['Attributes']):raise ValueError('Manager attribute selection differs')
            for key,at in h['AttributeOffsets'].items():
                if lookup(people,at,1)[0]!=profile['Attributes'][key]:raise ValueError('Manager attribute raw byte differs')
                attributes+=1
        heads[h['Uid']]=h
    indices={h['PersonIndex']:h for h in heads.values()};reviews=[]
    for t in report['Teams']:
        index=t['ManagerPersonIndex']
        if index<0:continue
        h=indices.get(index)
        if h is None or h['OwnerTeamIndex']!=t['TeamIndex'] or h['Role']!=16 or h['Profile'] is None:reviews.append(t['TeamUid'])
    return dict(status='PASS_INDEPENDENT_SCOPED_MANAGER_RAW_SNAPSHOT',teams=len(teams),heads=len(heads),supported_type1_profiles=sum(h['Profile'] is not None for h in heads.values()),attributes_checked=attributes,confidence_rows=count,assignment_reviews=reviews,all_staff_covered=False,source_mutations=0)


def inspect(source,teams,output):
    validate(teams);source,output=Path(source).resolve(),Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New manager report under Workbench/runs required')
    before=wb.inventory(source);output.mkdir(parents=True);request=output/'request.json'
    wb.dump_new(request,dict(purpose='READ_ONLY_MANAGER_SNAPSHOT',source=str(source),output=str(output/'native'),team_uids=teams));binary=ne.build('ReadOnlyManagers')
    with (output/'native.log').open('x',encoding='utf-8') as log:r=subprocess.run([str(binary),str(request)],stdout=log,stderr=subprocess.STDOUT)
    if r.returncode:raise ValueError((output/'native.log').read_text(encoding='utf-8-sig'))
    report=json.loads((output/'native/managers.json').read_text(encoding='utf-8-sig'));checked=verify(source,report,teams)
    if wb.inventory(source)!=before:raise ValueError('Source changed during manager inspection')
    result=dict(schema=1,status='PASS_SOURCE_BOUND_SCOPED_MANAGER_READ_ONLY',source=str(source),source_files=before,team_uids=teams,readback=checked,native_report_sha256=wb.digest(output/'native/managers.json'),native_binary_sha256=wb.digest(binary),reader_sha256=wb.digest(Path(__file__)),request_sha256=wb.digest(request),database_writes=0,game_accessed=False)
    wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',required=True);p.add_argument('--team-uids',type=int,nargs='+',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=inspect(a.source,a.team_uids,a.output);print(json.dumps(dict(status=r['status'],readback=r['readback'],database_writes=0)))
