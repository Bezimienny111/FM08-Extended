"""Passive NEW-career compiled-ranking proof for the isolated reputation trial."""
import argparse,hashlib,importlib.util,json,re,struct,subprocess,sys
from pathlib import Path
import xml.etree.ElementTree as ET
import workbench as wb

def capture(pid,package,output,after_first_load=False):
    package=Path(package).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    dpath=package/'uefa-deployment.json';d=json.loads(dpath.read_text(encoding='utf-8-sig'))
    if d.get('ReputationRankingTrial',{}).get('Status')!='NEW_CAREER_ONLY_NATIVE_PARSER_AND_FINAL_TEST_PENDING':raise ValueError('Reviewed trial required')
    sys.path.insert(0,str(wb.ROOT/'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE,native_class_bases
    source=wb.HERE/'runs/ucl-awards-deferral-resume-20261201-a/capture_reputation.py'
    spec=importlib.util.spec_from_file_location('retained_reputation_capture',source);rep=importlib.util.module_from_spec(spec);spec.loader.exec_module(rep)
    module=(package/d['Module']['Path']).resolve()
    build=wb.HERE/'runs/reputation-observer-native-20261202-a/Fm08UefaDraw.map'
    hits=re.findall(r'^\s*\S+\s+_qualifying\s+([0-9a-fA-F]+)\s+.*$',build.read_text(encoding='utf-8-sig'),re.M)
    if len(hits)!=1:raise ValueError('Reviewed qualifying address required')
    inputs={str(p):wb.digest(p) for p in (dpath,module,source,build,Path(__file__))};xmls={}
    for uid,pin in d['Cups'].items():
        path=(package/pin['Path']).resolve()
        if wb.digest(path)!=pin['Sha256']:raise ValueError('Actual cup XML changed')
        inputs[str(path)]=wb.digest(path);xmls[int(uid)]=ET.parse(path).getroot()
    reader=PrivateReadOnly(pid,module,d['Module']['Sha256']);rows=[];comp_rows=[];proofs=[]
    try:
        date=reader.u32(DATE)
        if date!=131530939:raise ValueError('This initial trial capture requires paused7July2007')
        load=struct.unpack('<16I',reader.read(reader.exports['fm08_uefa_private_modern_load_control'],64))
        expected_load=(5,8262444,7,1,0) if after_first_load else (5,8262444,0,0,0)
        if load[:5]!=expected_load:raise ValueError('Expected explicit initial or first restored load state')
        loaded_path=None
        if after_first_load:
            if load[13]!=1 or load[15]!=1 or not 1<=load[12]<1024:raise ValueError('First load must restore a companion successfully')
            loaded_path=reader.read(reader.exports['fm08_uefa_private_modern_load_control']+64,(load[12]+1)*2).decode('utf-16-le').rstrip('\0')
            if Path(loaded_path).name!='UEFA_REPUTATION_FIX_A.fm':raise ValueError('Different native save loaded')
        observed=rep.capture(reader)
        if observed['MissingUids'] or len(observed['Rows'])!=26 or any(x['IdentityReview'] or x['ObservedReputation']!=x['ReviewedSourceReputation'] for x in observed['Rows']):
            raise ValueError('Initial reviewed reputation/source identity differs')
        q_address=reader.base+int(hits[0],16)-0x10000000;qraw=reader.read(q_address,25964);qh=struct.unpack_from('<27i',qraw)
        if qh[:7]!=(2,25964,2007,41,10,24,104):raise ValueError('Actual graph differs from prototype root ranking counts')
        comps,head=reader.container(0x14,100000)
        for comp in comps:
            uid=reader.u32(comp+0x14)
            if uid not in xmls:continue
            data=reader.read(comp,0x208);classes=native_class_bases(reader,struct.unpack_from('<I',data)[0])
            if '.?AVACTUAL_COMP@@' not in classes:raise ValueError('Typed actual competition required')
            count=data[0xd4]
            if not 0<count<=13:raise ValueError('Invalid stage count')
            array=struct.unpack_from('<I',data,0xd0)[0];pointers=reader.read(array,count*4)
            stages=struct.unpack('<'+str(count)+'I',pointers);seen=[]
            for index,stage in enumerate(stages):
                if not stage:continue
                raw=reader.read(stage,0x44);stage_classes=native_class_bases(reader,struct.unpack_from('<I',raw)[0])
                if struct.unpack_from('<I',raw,0x30)[0]!=comp or raw[0x18]!=index:raise ValueError('Stale/foreign stage identity')
                seen.append(index);proofs.append((stage,raw))
                if index==0:
                    rows.append(dict(Cup=uid,Stage=0,Classes=stage_classes,Status='LEAGUE_PRESENT_NOT_DECODED',RawHex=raw.hex()))
                    continue
                if '.?AVCUP_STAGE@@' not in stage_classes:raise ValueError('Typed cup stage required')
                rules=struct.unpack_from('<I',raw,0x34)[0];rounds,round_head=reader.pointer_list(rules+0xc,127,byte_count=True)
                if len(rounds)!=1:raise ValueError('Single-round stage required')
                record=reader.read(rounds[0],0xa0);actual=list(struct.unpack_from('<6b',record,0x53))
                source_stage=xmls[uid].find("list[@id='stages']/record[@index='"+str(index)+"']")
                ranks=source_stage.findall("list[@id='rounds']/record/list[@id='ranking_levels']/record")
                roles={x.get('team'):x for x in ranks}
                if set(roles)!={'winner','loser'}:raise ValueError('Actual expected XML rank roles missing')
                expected=[int(roles[role].get(key)) for key in ('current','high','low') for role in ('winner','loser')]
                if actual!=expected:raise ValueError('Native parsed rank fields differ from XML: '+str((uid,index,actual,expected)))
                rows.append(dict(Cup=uid,Stage=index,Status='NATIVE_RANK_FIELDS_EXACT_XML',Classes=stage_classes,
                    StagePointer=stage,RoundPointer=rounds[0],RoundRawHex=record.hex(),Actual=actual,Expected=expected))
                proofs.append((rounds[0],record))
                if reader.pointer_list(rules+0xc,127,byte_count=True)[1]!=round_head:raise ValueError('Round list changed')
            comp_rows.append(dict(Cup=uid,Pointer=comp,Classes=classes,StageCount=count,InstantiatedStages=seen,
                UninstantiatedXmlStages=sorted(set(int(x.get('index')) for x in xmls[uid].findall("list[@id='stages']/record"))-set(seen)),
                RankInfoCacheHeader=data[0x1f4:0x204].hex(),CachedRankLevelCount=struct.unpack_from('<b',data,0x204)[0]))
            proofs.extend(((comp,data),(array,pointers)))
        if len(comp_rows)!=3:raise ValueError('All three current competitions required')
        observer=struct.unpack('<9I',reader.read(reader.exports['fm08_reputation_events'],36))
        if observer!=(1,753700,1,1,0,0,0,0,0):raise ValueError('Observer must be initialized and empty')
        if reader.u32(reader.exports['fm08_reputation_install_result'])!=1:raise ValueError('Actual observer installation missing')
        branch=reader.read(0xC9CFA0,12)
        if branch[0]!=0xe9 or branch[5:]!=bytes.fromhex('66894170c20400'):raise ValueError('Actual reputation setter hook differs')
        destination=(0xc9cfa5+struct.unpack_from('<i',branch,1)[0])&0xffffffff
        image_size=reader.u32(reader.base+reader.u32(reader.base+0x3c)+0x50)
        if not reader.base<=destination<reader.base+image_size:raise ValueError('Setter observer outside pinned DLL')
        if reader.container(0x14,100000)[1]!=head or reader.u32(DATE)!=date or reader.read(q_address,108)!=qraw[:108]:raise ValueError('World changed')
        for pointer,raw in proofs:
            if reader.read(pointer,len(raw))!=raw:raise ValueError('Compiled structure changed')
        reads,read_bytes=reader.reads,reader.bytes_read
    finally:reader.close()
    output.mkdir(parents=True,exist_ok=False);(output/'qualifying.bin').write_bytes(qraw)
    oracle=wb.HERE/'runs/reputation-ranking-prototype-20261202-a/QualifyingGraphReadback.exe'
    native=subprocess.run([str(oracle),str(output/'qualifying.bin')],capture_output=True,check=True)
    graph=json.loads(native.stdout)
    for cup_index,uid in enumerate((1301394,1301396,99000001)):
        info=xmls[uid].findall("list[@id='ranking_level_info']/record")
        if len(info)!=11:raise ValueError('All root achievement levels required')
        for level in range(7,11):
            qualifier=11-level
            import reputation_ranking_prototype as prototype
            expected=sum(n['teams']//2 for n in graph['nodes'] if n['cup']==cup_index and prototype.QUAL_ROUNDS[uid].get(n['stage'])==qualifier)
            row=[x for x in info if int(x.get('level'))==level]
            if len(row)!=1 or int(row[0].get('number_teams'))!=expected:raise ValueError('Frozen XML rank-info count differs from actual new-career graph')
    wb.dump_new(output/'graph.json',graph)
    result=dict(Status='PASS_RELOADED_NATIVE_INSTANTIATED_KO_RANKS_AND_26_SOURCE_REPUTATIONS' if after_first_load else 'PASS_NEW_CAREER_NATIVE_INSTANTIATED_KO_RANKS_AND_26_SOURCE_REPUTATIONS',Pid=pid,PackedDate=date,
        Package=str(package),RulesSha256=d['RulesSha256'],Competitions=comp_rows,Rows=rows,InitialReputations=observed,
        ObserverState=list(observer),ModernLoadState=list(load),LoadedNativePath=loaded_path,AfterFirstEnhancedLoad=after_first_load,CompiledRoundRows=len([r for r in rows if r['Stage']]),
        InputPins=inputs,GraphShape=list(qh[3:7]),RootRankInfoCountsMatchActualGraph=True,
        QualifyingSha256=wb.digest(output/'qualifying.bin'),GraphOracleSha256=wb.digest(oracle),
        GameWrites=0,EngineCalls=0,Reads=reads,ReadBytes=read_bytes,
        Limits=['Only instantiated KO stages proven;league and later rounds await creation/readback',
            'Observer admits only modern load generation1/phase7;fresh career itself has generation0',
            'Initial reputations correct;no completed round or real-final reputation behavior proven yet'])
    wb.dump_new(output/'RESULT.json',result);return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pid',type=int,required=True);p.add_argument('--package',required=True);p.add_argument('--output',required=True);p.add_argument('--after-first-load',action='store_true');a=p.parse_args()
    r=capture(a.pid,a.package,a.output,a.after_first_load);print(json.dumps({k:r[k] for k in ('Status','Pid','PackedDate','CompiledRoundRows','GraphShape','RootRankInfoCountsMatchActualGraph','GameWrites','EngineCalls')}))
