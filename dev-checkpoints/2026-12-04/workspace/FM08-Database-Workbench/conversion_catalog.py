"""Prepare a private catalog candidate from an exact finalized binding; no admission."""
import argparse
import json
from pathlib import Path
import conversion_binding as binding
import conversion_finalize as cf
import ext_profile as ep
import workbench as wb

STATUS='EXACT_SOURCE_ERA_DATABASE_CATALOG_CANDIDATE_NOT_TARGET_OR_LAUNCHER_ADMITTED'


def need(ok,why):
    if not ok:raise ValueError(why)


def catalog(name,rules,files):
    need(isinstance(name,str) and name and Path(name).name==name and name not in ('.','..'),'Contained database basename required')
    need(isinstance(rules,str) and len(rules)==64 and all(c in '0123456789abcdef' for c in rules),'Exact rules digest required')
    rows,_,_=cf.world_inventory(files)
    return dict(Schema=2,Databases=[dict(Name=name,Directory=name,Variant='EXT',Xml=name+'.xml',RulesSha256=rules,Files=rows)],ModernOnlyDirectories=[name])


def verify(folder):
    folder=Path(folder).resolve();r=ep.read_json(folder/'RESULT.json')
    need(r.get('status')==STATUS and r.get('builder_sha256')==wb.digest(Path(__file__)),'Current candidate catalog producer required')
    source=Path(r['binding']);binding.verify(source)
    need(wb.digest(source/'BINDING.json')==r['binding_sha256'],'Catalog binding input changed')
    b=ep.read_json(source/'BINDING.json');db=source/b['Database']['Path'];files=wb.inventory(db)
    need(cf.world_inventory(files)[2]==b['DatabaseSourceSha256']==r['database_world_sha256'],'Catalog final world differs')
    need(ep.read_json(folder/'database-catalog.candidate.json')==catalog(db.name,b['RulesSha256'],files)
         and wb.digest(folder/'database-catalog.candidate.json')==r['catalog_sha256'],'Catalog file/rule pins changed')
    need(r['target_revision']==b['TargetRevision'] and r['catalog_admitted']is False and r['game_started']is False,'Catalog cannot admit a new target or game')
    return dict(status='PASS_EXACT46FILE_CATALOG_CANDIDATE_NOT_TARGET_ADMISSION',database_root=str(db.parent),database=str(db),files=len(files),game_started=False)


def prepare(binding_folder,output):
    source,output=map(lambda p:Path(p).resolve(),(binding_folder,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New candidate catalog under Workbench/runs required')
    binding.verify(source);b=ep.read_json(source/'BINDING.json');db=source/b['Database']['Path'];files=wb.inventory(db)
    need(cf.world_inventory(files)[2]==b['DatabaseSourceSha256'],'Catalog source world differs')
    output.mkdir(parents=True,exist_ok=False);path=output/'database-catalog.candidate.json'
    wb.dump_new(path,catalog(db.name,b['RulesSha256'],files))
    r=dict(schema=1,status=STATUS,binding=str(source),binding_sha256=wb.digest(source/'BINDING.json'),catalog_sha256=wb.digest(path),
        database_world_sha256=b['DatabaseSourceSha256'],target_revision=b['TargetRevision'],builder_sha256=wb.digest(Path(__file__)),
        source_writes=0,game_started=False,catalog_admitted=False,conversion_ready=False)
    wb.dump_new(output/'RESULT.json',r);wb.dump_new(output/'VERIFICATION.json',verify(output));return r


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare');a.add_argument('--binding-folder',required=True);a.add_argument('--output',required=True)
    a=sub.add_parser('verify');a.add_argument('--folder',required=True)
    a=p.parse_args();r=prepare(a.binding_folder,a.output)if a.command=='prepare'else verify(a.folder)
    print(json.dumps(dict(status=r['status'],game_started=False,catalog_admitted=False)))
