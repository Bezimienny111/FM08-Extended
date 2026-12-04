"""Capture stable current cup rules and the owned qualifying graph without engine calls."""
import argparse,importlib.util,json,re,struct,subprocess,sys
from datetime import date
from pathlib import Path
import xml.etree.ElementTree as ET
import workbench as wb

def qualifying_header(graph,when):
    if len(graph)!=25964:raise ValueError('Active qualifying season/header length differs')
    qh=struct.unpack_from('<27i',graph)
    if qh[:2]!=(2,25964) or qh[2] not in (when.year,when.year-1):
        raise ValueError('Active qualifying season/header differs from date window')
    return qh

def capture(pid,package,expected_date,output):
    package=Path(package).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    when=date.fromisoformat(expected_date);packed=(when.year<<16)|(when-date(when.year,1,1)).days
    dpath=package/'uefa-deployment.json';d=json.loads(dpath.read_text())
    if 'ReputationRankingTrial' not in d:raise ValueError('Explicit isolated ranking trial required')
    build_report=None
    if 'ReputationRefusalDiagnostics' in d:
        build_report=Path(d['ReputationRefusalDiagnostics']['Build']).resolve()
        reviewed=json.loads(build_report.read_text())
        if reviewed['CandidateNativeSha256']!=d['Module']['Sha256'] or any(wb.digest(Path(p))!=h for p,h in reviewed['Inputs'].items()):
            raise ValueError('Declared diagnostic native build differs')
        build=build_report.with_name('Fm08UefaDraw.map')
    else:build=wb.HERE/'runs/reputation-observer-native-20261202-a/Fm08UefaDraw.map'
    matches=re.findall(r'^\s*\S+\s+_qualifying\s+([0-9a-fA-F]+)\s+.*$',build.read_text(encoding='utf-8-sig'),re.M)
    if len(matches)!=1:raise ValueError('Exact reviewed qualifying map required')
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE,native_class_bases
    module=(package/d['Module']['Path']).resolve();pins={str(p):wb.digest(p) for p in (dpath,module,build,Path(__file__))};xmls={}
    if build_report:pins[str(build_report)]=wb.digest(build_report)
    import pefile
    pe=pefile.PE(str(module));exports={x.name.decode():x.address for x in pe.DIRECTORY_ENTRY_EXPORT.symbols if x.name}
    ring=re.findall(r'^\s*\S+\s+_fm08_reputation_events\s+([0-9a-fA-F]+)\s+.*$',build.read_text(encoding='utf-8-sig'),re.M)
    if len(ring)!=1 or int(ring[0],16)-pe.OPTIONAL_HEADER.ImageBase!=exports['fm08_reputation_events']:
        raise ValueError('Map/export cross-binding differs from selected native DLL')
    for uid,pin in d['Cups'].items():
        path=(package/pin['Path']).resolve()
        if wb.digest(path)!=pin['Sha256']:raise ValueError('Actual cup XML changed')
        pins[str(path)]=wb.digest(path);xmls[int(uid)]=ET.parse(path).getroot()
    reader=PrivateReadOnly(pid,module,d['Module']['Sha256']);rows=[];comp_rows=[];proofs=[]
    try:
        if reader.u32(DATE)!=packed:raise ValueError('Expected paused date differs')
        control=struct.unpack('<16I',reader.read(reader.exports['fm08_uefa_private_modern_load_control'],64))
        if control[:5]!=(5,8262444,7,1,0) or control[13]!=1 or control[15]!=1:raise ValueError('Stable first restored companion required')
        address=reader.base+int(matches[0],16)-0x10000000;graph=reader.read(address,25964);qh=qualifying_header(graph,when)
        comps,header=reader.container(0x14,100000)
        for comp in comps:
            uid=reader.u32(comp+0x14)
            if uid not in xmls:continue
            data=reader.read(comp,0x208);classes=native_class_bases(reader,struct.unpack_from('<I',data)[0])
            if '.?AVACTUAL_COMP@@' not in classes:raise ValueError('Actual competition required')
            if struct.unpack_from('<H',data,0xd8)[0]!=qh[2]:raise ValueError('Cup and qualifying sporting seasons differ')
            count=data[0xd4]
            if not 0<count<=13:raise ValueError('Invalid stage count')
            arr=struct.unpack_from('<I',data,0xd0)[0];arr_raw=reader.read(arr,count*4)
            for index,stage in enumerate(struct.unpack('<'+str(count)+'I',arr_raw)):
                if not stage:continue
                raw=reader.read(stage,0x44);cls=native_class_bases(reader,struct.unpack_from('<I',raw)[0])
                if raw[0x18]!=index or struct.unpack_from('<I',raw,0x30)[0]!=comp:raise ValueError('Foreign/stale stage')
                proofs.append((stage,raw))
                if not index:
                    rows.append(dict(Cup=uid,Stage=index,Status='LEAGUE_PRESENT_NOT_YET_DECODED',Classes=cls,RawHex=raw.hex()));continue
                if '.?AVCUP_STAGE@@' not in cls:raise ValueError('Typed CUP_STAGE required')
                rules=struct.unpack_from('<I',raw,0x34)[0];rounds,rh=reader.pointer_list(rules+0xc,127,byte_count=True)
                if len(rounds)!=1:raise ValueError('One native round expected')
                rr=reader.read(rounds[0],0xa0);actual=list(struct.unpack_from('<6b',rr,0x53))
                expected_rows=xmls[uid].findall("list[@id='stages']/record[@index='"+str(index)+"']/list[@id='rounds']/record/list[@id='ranking_levels']/record")
                roles={r.get('team'):r for r in expected_rows}
                if set(roles)!={'winner','loser'}:raise ValueError('Expected explicit source ranks absent')
                expected=[int(roles[role].get(key)) for key in ('current','high','low') for role in ('winner','loser')]
                if actual!=expected:raise ValueError('Native stage ranks differ: '+str((uid,index,actual,expected)))
                rows.append(dict(Cup=uid,Stage=index,Classes=cls,Completed=raw[0x20],Actual=actual,Expected=expected,
                    StagePointer=stage,RoundPointer=rounds[0],RoundRawHex=rr.hex(),Status='NATIVE_RANK_FIELDS_EXACT_XML'))
                proofs.append((rounds[0],rr))
                if reader.pointer_list(rules+0xc,127,byte_count=True)[1]!=rh:raise ValueError('Round list changed')
            items,cache_head=reader.pointer_list(comp+0x1f4,127,byte_count=True)
            if len(items)!=11 or struct.unpack_from('<b',data,0x204)[0]!=11:raise ValueError('Expected11-level parsed cache')
            expected={int(r.get('level')):r for r in xmls[uid].findall("list[@id='ranking_level_info']/record")};cache=[]
            for level,p in enumerate(items):
                raw=reader.read(p,16);number=struct.unpack_from('<h',raw)[0];label=struct.unpack_from('<i',raw,4)[0]
                if number!=int(expected[level].get('number_teams')) or label!=int(expected[level].get('stage_name')):raise ValueError('Native root rank cache differs')
                cache.append(dict(Level=level,NumberTeams=number,StageLabel=label,RawHex=raw.hex()));proofs.append((p,raw))
            comp_rows.append(dict(Cup=uid,Pointer=comp,Classes=classes,Prestige=struct.unpack_from('<h',data,0x84)[0],RootRankCache=cache))
            if reader.pointer_list(comp+0x1f4,127,byte_count=True)[1]!=cache_head:raise ValueError('Rank cache changed')
            proofs.extend(((comp,data),(arr,arr_raw)))
        if len(comp_rows)!=3:raise ValueError('All three cups required')
        if reader.container(0x14,100000)[1]!=header or reader.read(address,108)!=graph[:108] or reader.u32(DATE)!=packed:raise ValueError('Current world changed')
        for p,raw in proofs:
            if reader.read(p,len(raw))!=raw:raise ValueError('Native structure changed')
        reads,read_bytes=reader.reads,reader.bytes_read
    finally:reader.close()
    output.mkdir(parents=True,exist_ok=False);(output/'qualifying.bin').write_bytes(graph)
    for name,tool in [('graph',wb.HERE/'runs/reputation-ranking-prototype-20261202-a/QualifyingGraphReadback.exe'),
                      ('outcomes',wb.HERE/'runs/reputation-q2-outcomes-20261202-b/Readback.exe')]:
        value=json.loads(subprocess.run([str(tool),str(output/'qualifying.bin')],capture_output=True,check=True).stdout)
        wb.dump_new(output/(name+'.json'),value);pins[str(tool)]=wb.digest(tool)
    result=dict(Status='PASS_PASSIVE_CREATED_KO_RANKS_AND_ROOT_CACHE_EXACT_XML_OWNED_GRAPH_VALID',Pid=pid,PackedDate=packed,
        RulesSha256=d['RulesSha256'],QualifyingSeason=qh[2],Rows=rows,Competitions=comp_rows,GraphShape=list(qh[3:7]),CompletedMask=qh[25],
        QualifyingSha256=wb.digest(output/'qualifying.bin'),InputPins=pins,GameWrites=0,EngineCalls=0,Reads=reads,ReadBytes=read_bytes,
        Limits=['Created KO and existing root cache only;league rank arrays/completion still require separate readback',
            'No reputation write/repair;this capture does not itself match setter events to actual outcomes'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pid',type=int,required=True);p.add_argument('--package',required=True);p.add_argument('--expected-date',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=capture(a.pid,a.package,a.expected_date,a.output);print(json.dumps({k:r[k] for k in ('Status','Pid','PackedDate','GraphShape','CompletedMask','GameWrites','EngineCalls')}))
