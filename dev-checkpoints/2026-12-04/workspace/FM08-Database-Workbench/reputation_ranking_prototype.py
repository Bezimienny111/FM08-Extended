"""Build new XML copies with explicit sporting ranks; never touches packages or FM."""
import copy
import json
from pathlib import Path
import xml.etree.ElementTree as ET

CUPS=(1301394,1301396,99000001)
QUAL_ROUNDS={1301394:{6:1,7:2,8:3,9:4,10:2,11:3,12:4},
             1301396:{6:1,7:2,8:3,9:3,10:4},
             99000001:{6:1,7:2,8:3,9:4,10:2,11:3,12:4}}
# Shared achievement tiers: champion, finalist, SF, QF, R16, play-off,
# league elimination, then Q4/Q3/Q2/Q1 elimination. No monetary values.
def stage_ranks(cup,index):
    if cup not in CUPS:raise ValueError('Reviewed modern cup UID required')
    if index in QUAL_ROUNDS[cup]:loser=11-QUAL_ROUNDS[cup][index]
    elif 1<=index<=5:loser=6-index
    else:raise ValueError('Supported cup stage required')
    return dict(winner=dict(current=0,high=0,low=loser-1),
                loser=dict(current=loser,high=loser,low=loser))

def transform(source,graph_nodes):
    root=ET.fromstring(source);cup=int(root.get('competition','0'))
    if cup not in CUPS or root.find("list[@id='ranking_level_info']") is not None:
        raise ValueError('Unmodified reviewed modern prototype source required')
    stages=root.findall("list[@id='stages']/record")
    if {int(s.get('index')) for s in stages}!=set(range(max(QUAL_ROUNDS[cup])+1)):
        raise ValueError('Modern stage index set differs')
    rows=[]
    for stage in stages:
        index=int(stage.get('index'));kind=stage.get('type')
        if index==0:
            if kind!='league' or stage.find("list[@id='ranking_levels']") is not None:raise ValueError('Unexpected league stage')
            rank=ET.SubElement(stage,'list',id='ranking_levels')
            for position in range(36):
                if position<8:current,high,low=0,0,4
                elif position<24:current,high,low=0,0,5
                else:current,high,low=6,6,6
                ET.SubElement(rank,'record',team=str(position),current=str(current),high=str(high),low=str(low))
            continue
        rounds=stage.findall("list[@id='rounds']/record")
        if kind!='cup' or len(rounds)!=1 or rounds[0].find("list[@id='ranking_levels']") is not None:
            raise ValueError('Unexpected or already ranked cup round')
        rank=ET.SubElement(rounds[0],'list',id='ranking_levels')
        for role,values in stage_ranks(cup,index).items():
            ET.SubElement(rank,'record',team=role,**{k:str(v) for k,v in values.items()})
            rows.append(dict(cup=cup,stage=index,role=role,**values))
    info=ET.SubElement(root,'list',id='ranking_level_info')
    by_index={int(s.get('index')):s for s in stages}
    fixed=[(0,1,5),(1,1,5),(2,2,4),(3,4,3),(4,8,2),(5,8,1),(6,12,0)]
    cup_index=CUPS.index(cup)
    for level in range(7,11):
        qualifier=11-level
        matching=[n for n in graph_nodes if n['cup']==cup_index and n['stage'] in QUAL_ROUNDS[cup]
                  and QUAL_ROUNDS[cup][n['stage']]==qualifier]
        if not matching:raise ValueError('Actual frozen graph nodes required for every qualifier tier')
        fixed.append((level,sum(n['teams']//2 for n in matching),min(n['stage'] for n in matching)))
    for level,count,index in fixed:
        label=by_index[index].find("integer[@id='stage_name']")
        if label is None:label=by_index[index].find("list[@id='rounds']/record/integer[@id='stage_name']")
        if label is None:raise ValueError('Existing stage label required')
        ET.SubElement(info,'record',level=str(level),number_teams=str(count),stage_name=label.get('value'),
                      type='winner' if level==0 else 'stage_achievement')
    return root,rows

def strip_rankings(root):
    root=copy.deepcopy(root)
    for parent in root.iter():
        for child in list(parent):
            if child.tag=='list' and child.get('id') in ('ranking_levels','ranking_level_info'):parent.remove(child)
    # Formatting is not part of the sporting contract.
    def normalized(node):return(node.tag,tuple(sorted(node.attrib.items())),(node.text or '').strip(),tuple(normalized(c) for c in node))
    return normalized(root)

def prepare(package,graph,output):
    import workbench as wb
    package=Path(package).resolve();output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run directory required')
    graph_path=Path(graph);node_report=json.loads(graph_path.read_text(encoding='utf-8-sig'))
    if node_report['status']!='PASS_OWNED_GRAPH_READBACK_NOT_ENGINE_CALL':raise ValueError('Owned graph readback required')
    deployment_path=package/'uefa-deployment.json';deployment=json.loads(deployment_path.read_text(encoding='utf-8-sig'))
    output.mkdir(parents=True,exist_ok=False);inputs={str(graph_path):wb.digest(graph_path),str(deployment_path):wb.digest(deployment_path)}
    all_rows=[];files=[]
    for uid in CUPS:
        item=deployment['Cups'][str(uid)];source=(package/item['Path']).resolve()
        if wb.digest(source)!=item['Sha256']:raise ValueError('Actual reviewed source XML differs')
        inputs[str(source)]=wb.digest(source);raw=source.read_bytes();root,rows=transform(raw,node_report['nodes'])
        if strip_rankings(ET.fromstring(raw))!=strip_rankings(root):raise ValueError('Unrelated sporting/money content changed')
        ET.indent(root,space='  ');target=output/str(uid)/source.name;target.parent.mkdir()
        ET.ElementTree(root).write(target,encoding='utf-8',xml_declaration=True)
        all_rows.extend(rows);files.append(dict(cup=uid,path=str(target),sha256=wb.digest(target)))
    if len(all_rows)!=68:raise ValueError('All34 modern cup stages must have two explicit rank records')
    if any(wb.digest(Path(p))!=h for p,h in inputs.items()):raise ValueError('Inputs changed')
    report=dict(status='ALL34_KO_AND3_LEAGUE_RANKING_XML_PROTOTYPE_NOT_PACKAGED_NOT_FM_PROVEN',input_pins=inputs,
                files=files,round_rank_cases=all_rows,game_writes=0,source_overwrites=0,ready_for_release=False,
                limits=['Counts bound to captured season graph;annual metadata count adaptation still pending',
                        'Shared qualifier achievement label uses first existing path label;generic labels need review',
                        'Existing serialized stages are not repaired by XML alone',
                        'Native parser,full league-stage completion and final podium require fresh FM tests'])
    wb.dump_new(output/'RESULT.json',report);return report

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',required=True);p.add_argument('--graph',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=prepare(a.package,a.graph,a.output);print(json.dumps({k:v for k,v in r.items() if k not in ('input_pins','round_rank_cases','files')}))
