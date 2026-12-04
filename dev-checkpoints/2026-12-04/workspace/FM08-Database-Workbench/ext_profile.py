"""Versioned exact UEFA target requirements. No database conversion or game use."""
import argparse
import ast
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import managed_profile_checks as managed
import workbench as wb

CUPS=(1301394,1301396,99000001)
MAIN_ROLES=('Game','Module','Seed','SeedJson','Helper','Resources')
ANNUAL_ROLES=('ReferenceData','CountryRegistry','FirstDraw','InitialDomesticResults')
MONEY_ROLES=('Rates','Approval','RuntimeProof')
TARGETS=wb.HERE/'config/uefa_targets.json'


def read_json(path):return json.loads(Path(path).read_text(encoding='utf-8-sig'))


def resolve_pin(package,pin,scope=None):
    if not isinstance(pin,dict) or set(pin)!={'Path','Sha256'} or not isinstance(pin['Path'],str) or not isinstance(pin['Sha256'],str) or not re.fullmatch('[0-9a-fA-F]{64}',pin['Sha256']):raise ValueError('Explicit bounded artifact path/hash pin required')
    path=(Path(package)/pin['Path']).resolve();scope=Path(scope or wb.ROOT).resolve()
    if path==scope or scope not in path.parents or not path.is_file():raise ValueError('Artifact absent or outside reviewed workspace scope')
    actual=wb.digest(path)
    if actual.lower()!=pin['Sha256'].lower():raise ValueError('Deployment artifact hash mismatch: '+pin['Path'])
    return path


def active_inputs(package):
    package=Path(package).resolve();outer=read_json(package/'UefaLauncherPackage.json')
    if outer.get('Schema')!=1:raise ValueError('Unsupported outer package')
    if any(not isinstance(outer.get(key),str) or not re.fullmatch('[0-9a-fA-F]{64}',outer[key]) for key in ('RulesSha256','GameSha256')):raise ValueError('Explicit outer game/rules hash required')
    for key in ('Catalog','ModernDeployment'):resolve_pin(package,outer[key],package)
    d=read_json(resolve_pin(package,outer['ModernDeployment'],package))
    if d.get('Schema')!=3 or d.get('Status')!='PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE' or set(d.get('Cups',{}))!=set(map(str,CUPS)):raise ValueError('Exact three-cup modern-money deployment required')
    pins={name:d[name] for name in MAIN_ROLES}
    pins.update({'Cup:'+str(uid):d['Cups'][str(uid)] for uid in CUPS})
    pins.update({'Annual:'+key:d['Annual'][key] for key in ANNUAL_ROLES})
    pins.update({'ModernMoney:'+key:d['ModernMoney'][key] for key in MONEY_ROLES})
    if len(pins)!=16:raise ValueError('Incomplete active input set')
    paths={role:resolve_pin(package,pin) for role,pin in pins.items()}
    if outer['RulesSha256']!=d['RulesSha256'] or outer['GameSha256'].lower()!=pins['Game']['Sha256'].lower():raise ValueError('Outer game/rules binding differs from deployment')
    proof=read_json(paths['ModernMoney:RuntimeProof'])
    expected=dict(Status='PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM',NativeDispatch='PASS',ManagedMoneySaveLoad='PASS',
                  ControllerSha256=pins['Helper']['Sha256'],NativeDllSha256=pins['Module']['Sha256'],RatesSha256=pins['ModernMoney:Rates']['Sha256'],ApprovalSha256=pins['ModernMoney:Approval']['Sha256'])
    for key,value in expected.items():
        if not isinstance(proof.get(key),str) or proof[key].lower()!=value.lower():raise ValueError('Runtime pair proof mismatch: '+key)
    if paths['Helper']!=(package/'FmLauncher.dll').resolve():raise ValueError('Controller must be the target package assembly')
    return outer,d,pins,paths


def target_identity(d,pins):
    config=read_json(TARGETS)
    if config.get('schema')!=1:raise ValueError('Unsupported target matrix')
    identity=dict(controller_sha256=pins['Helper']['Sha256'].lower(),native_module_sha256=pins['Module']['Sha256'].lower(),game_sha256=pins['Game']['Sha256'].lower(),rules_sha256=d['RulesSha256'].lower(),rates_sha256=pins['ModernMoney:Rates']['Sha256'].lower(),approval_sha256=pins['ModernMoney:Approval']['Sha256'].lower())
    matches=[row for row in config['targets'] if all(row.get(k)==v for k,v in identity.items())]
    if len(matches)!=1:raise ValueError('Controller/native/rules/policy pair is outside the reviewed target matrix')
    fixed=matches[0].get('active_input_sha256')
    if not isinstance(fixed,dict) or set(fixed)!=set(pins) or any(fixed[role]!=pin['Sha256'].lower() for role,pin in pins.items()):raise ValueError('Active inputs differ from the exact reviewed target revision')
    return matches[0]


def literals(path,names):
    tree=ast.parse(path.read_text(encoding='utf-8-sig'));result={}
    for node in tree.body:
        if isinstance(node,ast.Assign):
            for target in node.targets:
                if isinstance(target,ast.Name) and target.id in names:
                    if target.id in result:raise ValueError('Ambiguous source requirement literal')
                    result[target.id]=ast.literal_eval(node.value)
    if set(result)!=set(names):raise ValueError('Source component layout changed')
    return result


def competition_name_definitions(path):
    # JSON object keys are strings; keep the in-memory contract identical.
    names=literals(path,{'NAMES_EN','NAMES_PL'})
    return {language:{str(uid):values for uid,values in rows.items()} for language,rows in names.items()}


def season_requirements(paths):
    draw=read_json(paths['Annual:FirstDraw']);initial=read_json(paths['Annual:InitialDomesticResults'])
    if draw.get('Schema')!=2 or set(s['NativeSeason'] for s in draw['Seasons'])!={2006,2007} or len(draw['Seasons'])!=2:raise ValueError('Both explicit first-draw seasons required')
    if set(s['NativeSeason'] for s in initial['Seasons'])!={2006,2007} or len(initial['Seasons'])!=2:raise ValueError('Both explicit domestic/titleholder seasons required')
    by_year={s['NativeSeason']:s['Data'] for s in draw['Seasons']};requirements=[];required=set()
    for season in sorted(initial['Seasons'],key=lambda s:s['NativeSeason']):
        year=season['NativeSeason'];modern={2006:'2025/26',2007:'2026/27'}[year];coeff=by_year[year]
        if season['CompetitionSeason']!=modern or coeff['SourceSeason']!=modern:raise ValueError('Swapped initial season inputs')
        uids={uid for country in season['Countries'] for uid in country['LeagueTable']}
        uids.update(country[key] for country in season['Countries'] for key in ('MainCupWinner','LeagueCupWinner') if country.get(key))
        uids.update(h['TeamUid'] for h in season['Titleholders']);required.update(uids)
        if not uids.issubset({r['TeamUid'] for r in coeff['Rows']}):raise ValueError('Initial teams lack matching first-draw coefficients')
        requirements.append(dict(native_season=year,modern_season=modern,required_initial_team_uids=sorted(uids),
                                 first_draw_lookup_team_uids=sorted(r['TeamUid'] for r in coeff['Rows']),
                                 association_uids=sorted(c['NationUid'] for c in season['Countries']),
                                 domestic_league_uids=sorted({c['LeagueUid'] for c in season['Countries'] if c['LeagueUid']>0}),titleholders=season['Titleholders']))
    return requirements,required


def sporting_name_uid(cup,key):
    # Pinned Fm08UefaPickerView.c native_name_uid; aliases are presentation only.
    base={'leag':145,'play':21,'r16x':164,'qfin':17,'sfin':18,'finl':20}
    if key in base:return base[key]
    match=re.fullmatch(r'[cef]([1-4])(?:ch|lg|mn)',key or '')
    if not match:raise ValueError('Unknown target native stage key')
    round=int(match.group(1))
    return (149 if round==1 else 150) if cup==1301396 and round<3 else 6 if round==4 else 29+round


def build(package,reference_ext,output=None):
    package,reference_ext=Path(package).resolve(),Path(reference_ext).resolve()
    outer,d,pins,paths=active_inputs(package);target=target_identity(d,pins)
    native_managed_checks=managed.check(package)
    seasons,required=season_requirements(paths)
    if d.get('InitialSeasonBundle',{}).get('NativeSeasonMappings')!={'2006':'2025/26','2007':'2026/27'}:raise ValueError('Deployment season bundle differs from actual data')
    seed=read_json(paths['SeedJson']);seed_teams={uid for cup in seed['Cups'] for uid in cup['SlotTeamUids']}
    retention=reference_ext/'edt/uefa_initial_candidates.ddt';text=retention.read_text(encoding='utf-8-sig')
    lines=text.splitlines();matches=[re.fullmatch(r'"RETAIN_PLAYERS"\s+"([1-9][0-9]*)"',line.strip()) for line in lines]
    if not all(matches):raise ValueError('Unknown retention directive requires separate review')
    ids=[int(m.group(1)) for m in matches]
    if len(ids)!=len(set(ids)) or set(ids)!=required:raise ValueError('Retention does not exactly cover both initial input seasons')
    named=reference_ext/'edt/uefa_initial_banga_named.ddt'
    # Preserve the exact reviewed directive; do not synthesize a new alias.
    named_text=named.read_text(encoding='utf-8-sig').strip()
    if not re.fullmatch(r'"RETAIN_PLAYERS"\s+"[^"\r\n]+"',named_text):raise ValueError('Invalid named retention input')
    rounds=wb.ROOT/'FM08-Database-Tools/operations/stage_uefa_round_names.py'
    comp_names=wb.ROOT/'FM08-Database-Tools/operations/stage_uefa_competition_names.py'
    definitions=literals(rounds,{'NAMES','ROUND_NAMES'});names=competition_name_definitions(comp_names)
    labels=[dict(uid=row[0],template_uid=row[1],english=list(row[2:4]),polish=list(row[4:6])) for row in definitions['NAMES']]
    if [r['uid'] for r in labels]!=list(range(186,200)):raise ValueError('Reviewed label UID contract changed')
    xml=[]
    for uid in CUPS:
        tree=ET.parse(paths['Cup:'+str(uid)]);root=tree.getroot()
        if root.get('competition')!=str(uid):raise ValueError('XML competition identity mismatch')
        stages=[]
        for stage in root.findall("./list[@id='stages']/record"):
            key=stage.get('id');values=[int(n.get('value')) for n in stage.findall("./integer[@id='stage_name']")+stage.findall("./list[@id='rounds']/record/integer[@id='stage_name']")]
            expected=sporting_name_uid(uid,key)
            if not values or any(n!=expected for n in values):raise ValueError('XML sporting name differs from original native stage contract')
            stages.append(dict(key=key,index=int(stage.get('index')),sporting_name_uid=expected,display_name_uid=definitions['ROUND_NAMES'].get(key,expected),xml_name_uids=values))
        if not stages:raise ValueError('Missing native stages')
        xml.append(dict(uid=uid,root_attributes=root.attrib,stages=stages))
    catalog=read_json(resolve_pin(package,outer['Catalog'],package));entries=[row for row in catalog['Databases'] if row['Directory']==reference_ext.name and row['Variant']=='EXT']
    if len(entries)!=1 or entries[0]['RulesSha256']!=d['RulesSha256']:raise ValueError('Reference EXT has no exact target catalog entry')
    entry=entries[0];reference_pins={}
    for pin in entry['Files']:
        path=resolve_pin(reference_ext,pin,reference_ext);reference_pins[pin['Path']]=dict(sha256=pin['Sha256'].lower(),bytes=path.stat().st_size)
    metadata=read_json(reference_ext/'manifest.json')
    if metadata.get('Variant')!='EXT' or metadata.get('Name')!=entry['Name']:raise ValueError('Reference EXT declaration differs from catalog')
    components={
        'conference_record':'FM08-Database-Tools/operations/prepare_uefa_enhanced.py',
        'competition_names':str(comp_names.relative_to(wb.ROOT)),
        'stage_name_records_and_languages':str(rounds.relative_to(wb.ROOT)),
        'picker_presentation_contract':'FmLauncher/native/UefaModern/Fm08UefaPickerView.c',
        'club_creation_and_common_changes':'FM08-Database-Tools/operations/prepare_uefa_clubs.py',
        'launcher_catalog_finalization':'FmLauncher/src/FmLauncher/GameDatabaseCatalog.cs',
        'runtime_input_consumer':'FmLauncher/src/FmLauncher/UefaPrivateProgram.cs'}
    component_rows={key:dict(path=path,sha256=wb.digest(wb.ROOT/path),execution_admission='SOURCE_IDENTIFIED_NOT_ADMITTED_BY_THIS_PROFILE') for key,path in components.items()}
    profile=dict(schema=1,status='EXACT_TARGET_REQUIREMENTS_AND_MANAGED_INPUTS_PASS_DB_CONVERSION_PENDING',profile_id=target['id'],
        target_matrix_sha256=wb.digest(TARGETS),target=target,source_package=str(package),reference_ext=str(reference_ext),
        package_pins={name:wb.digest(package/name) for name in ('UefaLauncherPackage.json','uefa-deployment.json','database-catalog.json')},
        active_artifacts={role:dict(source_path=str(path),sha256=pins[role]['Sha256'].lower(),bytes=path.stat().st_size,delivery_path='payload/'+role.replace(':','/')+'/'+path.name) for role,path in paths.items()},
        managed_validation=native_managed_checks,
        data_requirements=dict(comp_uids=list(CUPS),preserve_supercup_uid=1301397,preserve_inactive_intertoto_uid=1301398,
            competition_names=names,stage_names=labels,stage_key_names=definitions['ROUND_NAMES'],cup_xml=xml,
            stage_name_policy='PRESERVE_ORIGINAL_SPORTING_NAME_UIDS_IN_XML;186..199_ARE_PRESENTATION_ALIASES_ONLY',
            legacy_round_writer_limit='REUSE_NATIVE_AND_LANG_FUNCTIONS_ONLY;DO_NOT_INSTALL_ITS_REWRITTEN_XML_OUTPUT',
            language_policy=dict(english_id=8,polish_id=18,other_languages='EN',reference_writer_language_blocks=20,preserve_existing_stage_ids=list(range(1,186))),
            seasons=seasons,required_initial_team_uids=sorted(required),technical_seed_team_uids=sorted(seed_teams),
            seed_not_in_initial_inputs=sorted(seed_teams-required),native_history_policy='PRESERVE_FM08_COEFFICIENT_HISTORIES_FIRST_DRAW_INPUTS_SEPARATE',
            retention=dict(numeric_file='edt/uefa_initial_candidates.ddt',numeric_sha256=wb.digest(retention),team_uids=sorted(ids),named_file='edt/uefa_initial_banga_named.ddt',named_sha256=wb.digest(named),named_directive=named_text,runtime_small_db_retention='SEPARATE_FM_GATE_NOT_PROVED_BY_DDT_TEXT'),
            database_source_binding='REBUILD_FROM_NEW_FINALIZED_SOURCE_INVENTORY_DO_NOT_COPY_LEGACY_SAVE_BINDING',
            foreign_sporting_identity='EXPLICIT_ERA_AND_UID_MAPPING_REQUIRED_DO_NOT_AUTO_INSERT_CURRENT_CLUBS_IN_HISTORICAL_DATABASE'),
        reference_catalog_entry=entry,reference_catalog_file_pins=reference_pins,components=component_rows,
        finalization_requirements=['Typed COMP/TEAM/PERSON/STAGE_NAME/LANG checks and collisions','Explicit sporting era and two-season source UID mapping','Own new CLASSIC/EXT common changes where club data changes','Inverse protected-field readback','SI save and independent post-SI readback','New inventory/catalog/deployment hash finalization','Portable active artifacts only, no research-directory dependencies','FM new-career/small-database/save-load/qualifying/next-season tests'],
        conversion_ready=False,database_writes=0,game_started=False,builder_sha256=wb.digest(Path(__file__)))
    # Revalidate active pins after native managed readers; no mutable-input snapshot.
    active_inputs(package)
    for name,pin in reference_pins.items():
        if wb.digest(reference_ext/name)!=pin['sha256']:raise ValueError('Reference database changed during profile preparation')
    if output is not None:
        output=Path(output).resolve()
        if any(output==p or p in output.parents for p in (package,reference_ext)):raise ValueError('Profile must be a new report outside sources')
        wb.dump_new(output,profile)
    return profile


def check(path):
    profile=read_json(path)
    if profile.get('schema')!=1:raise ValueError('Unsupported conversion profile schema')
    actual=build(profile['source_package'],profile['reference_ext'])
    if actual!=profile:raise ValueError('Target profile or its pinned inputs changed; create a new profile version')
    return profile


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('build');a.add_argument('--package',required=True);a.add_argument('--reference-ext',required=True);a.add_argument('--output',required=True)
    a=sub.add_parser('check');a.add_argument('--profile',required=True)
    a=p.parse_args();r=build(a.package,a.reference_ext,a.output) if a.command=='build' else check(a.profile)
    print(json.dumps(dict(status=r['status'],profile=r['profile_id'],active_artifacts=len(r['active_artifacts']),required_teams=len(r['data_requirements']['required_initial_team_uids']),conversion_ready=False),indent=2))
