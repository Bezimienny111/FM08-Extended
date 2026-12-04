"""Assemble source-era runtime inputs with relative paths; not a launcher or SI admission."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import competition_inventory as ci
import conversion_audit as audit
import conversion_finalize as final
import ext_profile as ep
import runtime_pair_checks as runtime
import season_inputs as si
import workbench as wb

STATUS='SOURCE_ERA_RUNTIME_INPUT_BUNDLE_NOT_DATABASE_GAME_OR_LAUNCHER_ADMITTED'
DEPLOYMENT_STATUS='SOURCE_ERA_INPUT_BUNDLE_NOT_SI_OR_LAUNCHER_ADMITTED'
ROLES=set(ep.MAIN_ROLES)|{'Cup:'+str(uid) for uid in ep.CUPS}|{'Annual:'+x for x in ep.ANNUAL_ROLES}|{'ModernMoney:'+x for x in ep.MONEY_ROLES}
PREFIX=b'FM08_UEFA_SOURCE_ERA_FULLQUAL_WORLD4_POLICY2_V1\0'


def need(ok,reason):
    if not ok:raise ValueError(reason)


def local(root,name):
    need(isinstance(name,str) and name and not Path(name).is_absolute() and '..' not in Path(name).parts,'Relative contained payload path required')
    root=Path(root).resolve();path=(root/name).resolve()
    need(root in path.parents and path.is_file() and not path.is_symlink(),'Missing or escaping payload file')
    return path


def fingerprint(pins,era):
    need(set(pins)==ROLES and all(isinstance(x.get('Sha256'),str) and len(x['Sha256'])==64 and all(c in '0123456789abcdef' for c in x['Sha256']) for x in pins.values()),'Exact16role hashes required')
    need(isinstance(era,dict) and set(era)=={'Schema','Policy','SourceDatabaseSha256','NativeSeasonMappings'} and type(era['Schema']) is int and era['Schema']==1 and era['Policy']==si.POLICY,'Explicit source-era policy required')
    need(isinstance(era['SourceDatabaseSha256'],str) and len(era['SourceDatabaseSha256'])==64 and all(c in '0123456789abcdef' for c in era['SourceDatabaseSha256']),'Original source database hash required')
    si.bindings_check(era['NativeSeasonMappings'])
    policy=dict(Schema=1,Policy='PRESERVE_SOURCE_ERA_V1',SourceEra=era,ActiveInputSha256={role:p['Sha256'] for role,p in pins.items()})
    raw=json.dumps(policy,sort_keys=True,separators=(',',':'),allow_nan=False).encode('utf-8')
    return hashlib.sha256(PREFIX+raw).hexdigest()


def archive_check(path,xmls):
    parser=audit.load_pure(ci.EFA_READER,'source_era_bundle_efa')
    members=parser.parse(Path(path).read_bytes())['members'];matched={}
    for uid,file in xmls.items():
        name='eur/'+Path(file).name
        need(name in members and members[name]==Path(file).read_bytes(),'Resource EFA/XML content differs: '+name)
        matched[str(uid)]=dict(member=name,sha256=hashlib.sha256(members[name]).hexdigest())
    return dict(members=len(members),cup_xml_exact=matched)


def deployment(pins,era,rules,holders):
    need(set(holders)==set(map(str,ep.CUPS)) and len(set(holders.values()))==3 and all(type(u) is int and u>0 for u in holders.values()),'Three explicit source-era titleholders required')
    d=dict(Schema=3,Status=DEPLOYMENT_STATUS,Cups={str(uid):pins['Cup:'+str(uid)] for uid in ep.CUPS},RulesSha256=rules,
        DatabaseSourceSha256=None,Journals='journals',Arguments='--windowed',
        Annual={**{key:pins['Annual:'+key] for key in ep.ANNUAL_ROLES},'InitialHolderTeams':holders,'SourceEraDatabaseSha256':era['SourceDatabaseSha256']},
        InitialSeasonBundle=dict(Schema=2,NativeSeasonMappings=era['NativeSeasonMappings'],EarlierMatches='ENGINE_SIMULATION_REQUIRED_NOT_PROVED_BY_INPUT_CHECKS'),
        ModernMoney={key:pins['ModernMoney:'+key] for key in ep.MONEY_ROLES})
    d.update({key:pins[key] for key in ep.MAIN_ROLES});return d


def verify(folder):
    folder=Path(folder).resolve();receipt=ep.read_json(folder/'BUNDLE.json');root=folder/'payload'
    need(type(receipt.get('schema')) is int and receipt['schema']==1 and receipt.get('status')==STATUS,'Explicit unadmitted runtime bundle required')
    need(all(receipt.get(k) is False for k in ('database_materialized','game_assets_materialized','launcher_admitted','conversion_ready')),'Input bundle cannot claim final database/game/launcher admission')
    expected=receipt['payload_files'];actual=wb.inventory(root)
    need(actual==expected,'Payload file set/hash changed')
    pins=receipt['active_inputs'];need(set(pins)==ROLES,'Exact runtime role set required')
    seen=set();paths={}
    for role,pin in pins.items():
        need(set(pin)=={'Path','Sha256'},'Unknown runtime pin fields')
        file=local(root,pin['Path']);need(str(file).casefold() not in seen,'Aliased runtime roles');seen.add(str(file).casefold())
        need(wb.digest(file)==pin['Sha256'],'Runtime input changed: '+role);paths[role]=file
    d=ep.read_json(root/'uefa-deployment.candidate.json');era=receipt['source_era']
    rules=fingerprint(pins,era)
    need(receipt.get('rules_sha256')==rules,'Bundle rules fingerprint differs from actual input bindings')
    need(d==deployment(pins,era,rules,receipt['initial_holder_teams']),'Candidate deployment differs from frozen input bindings')
    for role in ('Annual:FirstDraw','Annual:InitialDomesticResults','SeedJson'):
        need(ep.read_json(paths[role]).get('SourceEra')==era,'Actual source-era dataset/seed differs from bundle declaration')
    proof=ep.read_json(paths['ModernMoney:RuntimeProof'])
    need(proof.get('Status')=='PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM' and proof.get('NativeDispatch')==proof.get('ManagedMoneySaveLoad')=='PASS','Fresh owned pair proof required')
    for field,role in (('ControllerSha256','Helper'),('NativeDllSha256','Module'),('RatesSha256','ModernMoney:Rates'),('ApprovalSha256','ModernMoney:Approval')):
        need(proof[field]==pins[role]['Sha256'],'Runtime proof differs from payload '+role)
    need(paths['Helper']==root/'FmLauncher.dll','Helper assembly layout differs')
    need(not (root/'FmLauncher.exe').exists() and not (root/'UefaLauncherPackage.json').exists() and not (root/'database-catalog.json').exists(),'Input-only bundle unexpectedly exposes active launcher metadata')
    need(paths['Game'].suffix=='.image','Unadmitted game image must remain opaque data')
    need(d['DatabaseSourceSha256'] is None and d['Status']!= 'PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE','Prepared inputs cannot masquerade as finalized deployment')
    resources=archive_check(paths['Resources'],{uid:paths['Cup:'+str(uid)] for uid in ep.CUPS})
    need(wb.inventory(root)==expected,'Payload changed during closure validation')
    return dict(status='PASS_RELATIVE_RUNTIME_INPUT_CLOSURE_AND_EFA_XML_NOT_FINAL_PACKAGE',runtime_inputs=len(paths),rules_sha256=rules,resources=resources,game_started=False,launcher_admitted=False)


def prepare(review,pair,output):
    review,pair,output=map(lambda p:Path(p).resolve(),(review,pair,output))
    need(not output.exists() and (wb.HERE/'runs').resolve() in output.parents,'New runtime bundle under Workbench/runs required')
    r=ep.read_json(review)
    need(r.get('status')=='PREPARED_ISOLATED_SI_REVIEW_NATIVE_IDENTITY_NOT_SI_OR_RUNTIME_ADMITTED' and r['builder_sha256']==wb.digest(Path(final.__file__)),'Current conversion SI review required')
    for p,h in r['input_pins'].items():need(wb.digest(Path(p))==h,'Conversion review input changed')
    _,copy,profile,_=final.checked_stage(r['stage'],r['baseline_export']);seed,candidate=final.checked_seed(r['seed_report'],copy,profile);consumer=final.checked_consumer(r['consumer_report'])
    checked=ep.read_json(pair);need(checked.get('status')=='PASS_EXACT_OWNED_CONTROLLER_NATIVE_POLICY_CHECKS_NO_FM_OR_DEPLOYMENT','Actual owned runtime pair checks required')
    for p,h in checked['inputs'].items():need(wb.digest(Path(p))==h,'Owned runtime-check input changed')
    for name,h in checked['outputs'].items():need(wb.digest(pair.parent/name)==h,'Owned runtime-check output changed')
    proof=pair.parent/'runtime-binding-proof.json';need(wb.digest(proof)==checked['proof_sha256'],'Runtime proof pin changed')
    proof_data=ep.read_json(proof);need(proof_data['ControllerSha256']==consumer['controller_sha256']==r['private_controller_sha256'],'Controller/seed-aware conversion consumer differs')
    need(seed['source_era']==r['source_era'],'Original source-era binding differs')
    sources={role:Path(row['source_path']) for role,row in profile['active_artifacts'].items()}
    sources.update(Helper=Path(consumer['controller']),Module=pair.parent/'native/Fm08UefaDraw.dll',Seed=Path(r['seed_report']).parent/'runtime-seed.bin',SeedJson=Path(r['seed_report']).parent/'runtime-seed.json')
    sources.update({'Annual:FirstDraw':candidate.parent/'FirstDraw.json','Annual:InitialDomesticResults':candidate.parent/'InitialDomesticResults.json','ModernMoney:RuntimeProof':proof})
    need(set(sources)==ROLES,'Source role coverage differs')
    source_pins={role:dict(path=str(p),sha256=wb.digest(p),bytes=p.stat().st_size) for role,p in sources.items()}
    ancillary={name:runtime.BASE_PACKAGE/name for name in ('FmLauncher.deps.json','FmLauncher.runtimeconfig.json')}
    dependency_pins={name:wb.digest(p) for name,p in ancillary.items()}
    native=proof_data['NativeDllSha256'];need(source_pins['Module']['sha256']==native,'Actual copied native DLL differs')
    archive_check(sources['Resources'],{uid:sources['Cup:'+str(uid)] for uid in ep.CUPS})
    initial=ep.read_json(sources['Annual:InitialDomesticResults']);season=next(s for s in initial['Seasons'] if s['NativeSeason']==2007)
    holders={str(h['CompetitionUid']):h['TeamUid'] for h in season['Titleholders']}
    need(shutil.disk_usage(wb.HERE).free>sum(v['bytes'] for v in source_pins.values())+1024**3,'Runtime inputs require physical copies plus1GiB reserve')
    root=output/'payload';root.mkdir(parents=True,exist_ok=False);pins={}
    for role,src in sources.items():
        relative='FmLauncher.dll' if role=='Helper' else 'images/fm.exe.image' if role=='Game' else 'inputs/'+role.replace(':','/')+'/'+src.name
        dst=root/relative;dst.parent.mkdir(parents=True,exist_ok=True)
        with src.open('rb') as incoming,dst.open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing,1024*1024)
        need(wb.digest(dst)==source_pins[role]['sha256'],'Runtime copy readback differs');pins[role]=dict(Path=relative,Sha256=source_pins[role]['sha256'])
    for name,src in ancillary.items():
        with src.open('rb') as incoming,(root/name).open('xb') as outgoing:shutil.copyfileobj(incoming,outgoing)
        need(wb.digest(root/name)==dependency_pins[name],'Managed dependency metadata changed')
    rules=fingerprint(pins,r['source_era']);wb.dump_new(root/'uefa-deployment.candidate.json',deployment(pins,r['source_era'],rules,holders))
    need(all(wb.digest(src)==source_pins[role]['sha256'] for role,src in sources.items()) and all(wb.digest(p)==dependency_pins[name] for name,p in ancillary.items()),'Runtime input changed during copy')
    game_root=sources['Game'].parent
    receipt=dict(schema=1,status=STATUS,source_era=r['source_era'],active_inputs=pins,rules_sha256=rules,initial_holder_teams=holders,payload_files=wb.inventory(root),
        source_artifacts=source_pins,managed_dependency_pins=dependency_pins,review=str(review),review_sha256=wb.digest(review),runtime_pair=str(pair),runtime_pair_sha256=wb.digest(pair),
        game_asset_source=str(game_root),game_asset_status='FULL_OWNED_GAME_COPY_REQUIRED_AT_FINALIZATION_NOT_MATERIALIZED',
        database_materialized=False,game_assets_materialized=False,launcher_admitted=False,conversion_ready=False,builder_sha256=wb.digest(Path(__file__)),source_writes=0,game_started=False,
        pending=['Actual SI/post-SI readback and final database manifest/inventory binding','Full owned game asset materialization and separate stock-game prerequisite for whole-module UI','Exact source-era target revision,final catalog/launcher deployment and FM acceptance'])
    wb.dump_new(output/'BUNDLE.json',receipt);verified=verify(output);wb.dump_new(output/'VERIFICATION.json',verified)
    return receipt


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('prepare')
    for name in ('review','runtime-pair','output'):a.add_argument('--'+name,required=True)
    a=sub.add_parser('verify');a.add_argument('--bundle',required=True)
    a=p.parse_args();r=prepare(a.review,a.runtime_pair,a.output) if a.command=='prepare' else verify(a.bundle)
    print(json.dumps(dict(status=r['status'],launcher_admitted=False,game_started=False)))
