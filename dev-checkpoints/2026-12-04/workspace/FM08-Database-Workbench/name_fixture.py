"""Source-bound existing-PLAYER NAME plans for the shared technical writer."""
from collections import Counter
from datetime import date
import json
from pathlib import Path
import struct
import name_snapshot as ns
import workbench as wb

CSV_FIELDS=dict(zip(ns.FIELDS,('FirstName','LastName','CommonName')))


def validate(action):
    base={'action_id','uid','expected_names','effective_date_fm'}
    if not base<=set(action) or not set(action)<=base|set(ns.FIELDS) or not set(action)&set(ns.FIELDS):
        raise ValueError('Explicit names action schema required')
    if not isinstance(action['action_id'],str) or not action['action_id'].strip():raise ValueError('Explicit NAME action identity required')
    ns.requests_check([dict(uid=action['uid'],**{k:action[k] for k in ns.FIELDS if k in action})])
    if not isinstance(action['expected_names'],dict) or set(action['expected_names'])!=set(ns.FIELDS) or any(not isinstance(v,str) for v in action['expected_names'].values()):
        raise ValueError('All three expected NAME strings required')
    if not 1900<=date.fromisoformat(action['effective_date_fm']).year<=2100:raise ValueError('Explicit FM snapshot date required')


def preflight(preview,action):
    validate(action)
    if int(preview['player']['UID'])!=action['uid'] or any(preview['player'][CSV_FIELDS[k]]!=v for k,v in action['expected_names'].items()):
        raise ValueError('Expected PLAYER NAME identity differs')


def bind(path,branch,actions):
    path=Path(path).resolve();result=json.loads(path.read_text(encoding='utf-8'))
    report=path.parent/'native/names.json';request=path.parent/'request.json'
    if result.get('status')!='PASS_SOURCE_BOUND_NATIVE_AND_INDEPENDENT_NAME_SNAPSHOT' or Path(result['source']).resolve()!=Path(branch['source']).resolve() or result['source_files']!=branch['source_pins']:
        raise ValueError('NAME snapshot must match own registered source')
    if wb.digest(report)!=result['native_report_sha256'] or wb.digest(request)!=result['request_sha256']:raise ValueError('NAME snapshot inputs changed')
    req=json.loads(request.read_text(encoding='utf-8'))['requests']
    expected=[dict(uid=a['uid'],**{k:a[k] for k in ns.FIELDS if k in a}) for a in actions if a['operation']=='names']
    if req!=expected:raise ValueError('NAME lookup request differs from mixed actions')
    snapshot=json.loads(report.read_text(encoding='utf-8-sig'))
    ns.verify(Path(branch['source']),snapshot,req)
    for p,a in zip(snapshot['Players'],[a for a in actions if a['operation']=='names']):
        if {k:v['Text'] for k,v in p['Before'].items()}!=a['expected_names']:raise ValueError('NAME raw source differs from expected text')
    return dict(snapshot=str(path),snapshot_sha256=wb.digest(path),report_sha256=wb.digest(report),
                tables=snapshot['Tables'],players=snapshot['Players'],free_uids=snapshot['FreeNameUidCandidates'])


def allocate_pair(branches):
    plans=[branches[k]['name_plan'] for k in ('CLASSIC','EXT')]
    # Existing table counters/locations may differ; compare only explicit target identities.
    for c,e in zip(plans[0]['players'],plans[1]['players']):
        if c['Uid']!=e['Uid'] or c['Targets']!=e['Targets']:raise ValueError('Paired NAME target references differ; review required')
    keys={(kind,t['Text']) for p in plans[0]['players'] for kind,field in enumerate(ns.FIELDS)
          for t in [p['Targets'].get(field,{})] if t.get('Disposition')=='NEW_NAME_REQUIRED'}
    # .NET ordinal text ordering compares UTF-16 code units.
    ordered=sorted(keys,key=lambda k:(k[0],struct.unpack('<'+'H'*(len(k[1].encode('utf-16-le'))//2),k[1].encode('utf-16-le'))))
    free=sorted(set(plans[0]['free_uids'])&set(plans[1]['free_uids']))
    if len(ordered)>len(free):raise ValueError('Insufficient shared collision-checked NAME UIDs')
    additions=[dict(kind=k[0],text=k[1],uid=uid) for k,uid in zip(ordered,free)]
    for plan in plans:
        plan['additions']=additions
        del plan['free_uids']


def expected_tables(source,name_plan):
    """Independent exact NAME table bytes, including old counters and appended rows."""
    raw=dict(ns.read_ranges(Path(source)/'server_db.dat',[(t['Start'],t['End']) for t in name_plan['tables']]))
    outputs=[];refs=[]
    for kind,table in enumerate(name_plan['tables']):
        old=raw[table['Start']];rows=ns.decode_table(old);changed=bytearray(old);delta=Counter()
        extras=[a for a in name_plan['additions'] if a['kind']==kind]
        indexes={a['text']:len(rows)+i for i,a in enumerate(extras)};uses=Counter()
        for p in name_plan['players']:
            field=ns.FIELDS[kind]
            if field not in p['Targets']:continue
            before,target=p['Before'][field],p['Targets'][field];new=target['Index']
            if target['Disposition']=='NEW_NAME_REQUIRED':new=indexes[target['Text']];uses[target['Text']]+=1
            if new!=before['Index']:
                if before['Index']>=0:delta[before['Index']]-=1
                if 0<=new<len(rows):delta[new]+=1
            refs.append((before['Offset'],struct.pack('<i',new)))
        for index,change in delta.items():
            count=rows[index]['references']+change
            if not 0<=count<=65535:raise ValueError('NAME reference count under/overflow')
            struct.pack_into('<H',changed,rows[index]['counter'],count)
        struct.pack_into('<i',changed,0,len(rows)+len(extras))
        for i,a in enumerate(extras):
            text=a['text'].encode('utf-16-le');row=bytearray(22+len(text))
            struct.pack_into('<i',row,1,len(text)//2);row[5:5+len(text)]=text
            row[5+len(text):14+len(text)]=bytes([0,0,1,0,0,255,255,255,255])
            struct.pack_into('<H',row,7+len(text),uses[a['text']]);struct.pack_into('<2i',row,len(row)-8,len(rows)+i,a['uid'])
            changed.extend(row)
        outputs.append(bytes(changed))
    return outputs,refs


def verify_copy(run,plan):
    """Validate all NAME rows/mirrors plus complete CLIENT outside the three tables."""
    from verify_release_fixture import NativeStream
    source=Path(plan['source']);fixture=Path(run)/'database-fixture';bound=plan['name_plan']
    expected,refs=expected_tables(source,bound)
    after=json.loads((Path(run)/'native-output/names-after.json').read_text(encoding='utf-8-sig'))
    if [t['Kind'] for t in after]!=[0,1,2]:raise ValueError('Missing resulting NAME tables')
    server=dict(ns.read_ranges(fixture/'server_db.dat',[(t['Start'],t['End']) for t in after]))
    if 'club_name_plan' in plan:
        import club_names as cn
        extra=cn.client_edits(plan['club_name_plan']);changes=list(extra);shift=0
        for before,current,data in zip(bound['tables'],after,expected):
            additional=sum(len(value)-removed for at,removed,value in extra if at+removed<=before['ClientStart'])
            if current['ClientStart']!=before['ClientStart']+shift+additional or current['Count']!=len(ns.decode_table(data)) or server[current['Start']]!=data or current['End']-current['Start']!=len(data):
                raise ValueError('NAME mirror/relocation with club names differs')
            old_length=before['End']-before['Start'];changes.append((before['ClientStart'],old_length,data));shift+=len(data)-old_length
        cn.stream_edits(source/'client_db.dat',fixture/'client_db.dat',changes)
        return refs
    old,new=NativeStream(source/'client_db.dat'),NativeStream(fixture/'client_db.dat');position=0;shift=0
    try:
        for before,current,data in zip(bound['tables'],after,expected):
            if current['ClientStart']!=before['ClientStart']+shift or current['Count']!=len(ns.decode_table(data)):
                raise ValueError('Result NAME CLIENT offset/count differs')
            left=before['ClientStart']-position
            while left:
                size=min(left,1048576);a,b=old.read(size),new.read(size)
                if len(a)!=size or a!=b:raise ValueError('CLIENT outside NAME tables differs')
                left-=size
            length=before['End']-before['Start'];left=length
            while left:
                chunk=old.read(min(left,1048576))
                if not chunk:raise ValueError('Truncated source NAME table')
                left-=len(chunk)
            actual=bytearray();left=len(data)
            while left:
                chunk=new.read(min(left,1048576))
                if not chunk:raise ValueError('Truncated new NAME table')
                actual.extend(chunk);left-=len(chunk)
            if bytes(actual)!=data or server[current['Start']]!=data or current['End']-current['Start']!=len(data):raise ValueError('Exact NAME table or mirror delta differs')
            position=before['ClientStart']+length;shift+=len(data)-length
        while True:
            a,b=old.read(1048576),new.read(1048576)
            if a!=b:raise ValueError('CLIENT suffix outside NAME tables differs')
            if not a:break
    finally:old.close();new.close()
    return refs
