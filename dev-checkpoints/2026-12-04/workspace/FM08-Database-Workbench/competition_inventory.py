"""Original resource/native competition inventory; XML presence is not activity."""
import argparse
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import conversion_audit as audit
import ext_profile
import workbench as wb

EFA_READER=wb.ROOT/'FM08-Database-Tools/scratch/pol3_efa_r8_20261107.py'


def xml_description(path,raw):
    if len(raw)>8*1024*1024 or b'<!DOCTYPE' in raw.replace(b'\0',b'').upper() or b'<!ENTITY' in raw.replace(b'\0',b'').upper():raise ValueError('Unsupported competition XML')
    root=ET.fromstring(raw)
    if root.tag not in ('properties','record'):raise ValueError('Unknown competition resource root')
    properties={}
    for node in root:
        if node.tag in ('integer','boolean','string','flags') and node.get('id'):
            key=node.get('id')
            if key in properties:raise ValueError('Duplicate top-level competition property')
            properties[key]=dict(type=node.tag,value=node.get('value',node.text or ''))
    identity=root.get('competition')
    if identity is not None and (not identity.isdecimal() or int(identity)<=0):raise ValueError('Invalid XML competition identity')
    return dict(path=path,competition_uid=int(identity) if identity else None,nation_attribute=root.get('nation'),root=root.tag,
                root_attributes=root.attrib,top_level_properties=properties,
                stage_keys=[r.get('id') for r in root.findall("./list[@id='stages']/record")],
                has_fixture_dates=root.find("./list[@id='fixture_dates']") is not None,
                scope='RESOURCE_DESCRIPTION_ONLY_NOT_ACTIVE_COMPETITION_PROOF')


def inventory(profile,source):
    parser=audit.load_pure(EFA_READER,'workbench_efa_inventory');archives=[];by_path={};pins={}
    for relative in parser.SOURCE_PATHS:
        path=wb.ROOT/relative;digest=wb.digest(path)
        if digest!=parser.EXPECTED_SOURCE_SHA256[relative]:raise ValueError('Original source EFA hash differs; do not use active modern runtime as classic')
        pins[str(path)]=digest;archive=parser.parse(path.read_bytes())
        rows=[]
        for name,raw in sorted(archive['members'].items()):
            if not name.endswith('.xml'):raise ValueError('Unreviewed non-XML EFA member')
            row=xml_description(name,raw);rows.append(row);by_path.setdefault(name,[]).append(relative)
        archives.append(dict(path=str(path),sha256=digest,members=rows))
    before=wb.inventory(source);language=audit.load_pure(audit.READERS,'inventory_names')
    tables,_=language.language_tables(next(data for lang,data in audit.language_blocks((source/'lang_db.dat').read_bytes()) if lang==8))
    names={r['uid']:r['names'] for r in tables['comp']};schema=audit.load_pure(audit.COMP_SCHEMA,'inventory_comp')
    native=schema.find_client_comp_table(audit.native_body(source/'client_db.dat'),len(names))
    if [r['uid'] for r in native['records']]!=[r['uid'] for r in tables['comp']]:raise ValueError('Native/LANG COMP identities differ')
    xml_uids={r['competition_uid'] for archive in archives for r in archive['members'] if r['competition_uid']}
    rows=[dict(uid=r['uid'],native_index=r['index'],names=names[r['uid']],standalone_original_xml_identity_present=r['uid'] in xml_uids,
               active='NOT_DETERMINED_FROM_DATABASE_OR_RESOURCE_ENUMERATION') for r in native['records']]
    registry_path=Path(profile['active_artifacts']['Annual:CountryRegistry']['source_path'])
    if wb.digest(registry_path)!=profile['active_artifacts']['Annual:CountryRegistry']['sha256']:raise ValueError('Registry pin differs')
    registry=ext_profile.read_json(registry_path)
    groups=[dict(nation_uid=r['NationUid'],recorded_native_group_status=r['NativeGroupStatus'],canonical_comp_uids=r['CanonicalCompetitionUids'],
                 league_uid=r.get('LeagueUid'),main_cup_uid=r.get('MainCupUid'),league_cup_uid=r.get('LeagueCupUid'),
                 evidence_level=r['EvidenceLevel'],coverage='REVIEWED_UEFA_REGISTRY_NOT_GLOBAL_OR_CURRENT_LIVE_STATE') for r in registry['Rows']]
    if wb.inventory(source)!=before or any(wb.digest(Path(path))!=value for path,value in pins.items()):raise ValueError('Inventory source changed')
    return dict(schema=1,status='READ_ONLY_COMPETITION_RESOURCE_AND_NATIVE_INVENTORY_PARTIAL_D02',source=str(source),source_files=before,
                archives=archives,archive_pins=pins,unique_resource_paths=len(by_path),paths_in_both_archives={k:v for k,v in by_path.items() if len(v)>1},
                standalone_xml_comp_uids=sorted(xml_uids),native_competitions=rows,native_without_standalone_xml=sum(not r['standalone_original_xml_identity_present'] for r in rows),
                reviewed_association_groups=groups,registry_sha256=wb.digest(registry_path),
                parser_pins={str(p.relative_to(wb.ROOT)):wb.digest(p) for p in (EFA_READER,audit.READERS,audit.COMP_SCHEMA,Path(__file__))},
                native_writes=0,game_accessed=False,deactivation_ready=False,
                conclusions=['Removing or hiding XML/menus/database entries is not proof of stopping native fixtures, qualifiers, payouts or callups',
                             'Most native competition identities have no standalone original XML identity; group creation and reset hooks need separate engine analysis',
                             '53-association registry is evidence for UEFA source groups, not complete worldwide/national-team/reserve/junior coverage'],
                remaining_gates=['Global initialization/season reset and save-load ownership map','Native simulation and simplified-fixture suppression checks',
                                 'All continental/world/national/reserve/junior pathways','Approved pilot sporting rules and host','One isolated league pilot then full-cycle no-other-activity proof'])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--profile',required=True);p.add_argument('--source',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    source,output=Path(a.source).resolve(),Path(a.output).resolve()
    if output==source or source in output.parents:raise ValueError('Report must stay outside database')
    # Inventory consumes pinned source/reference artifacts only, never starts the target.
    profile=ext_profile.check(a.profile);r=inventory(profile,source);wb.dump_new(output,r)
    print(json.dumps(dict(status=r['status'],native_competitions=len(r['native_competitions']),original_xml_comp_ids=len(r['standalone_xml_comp_uids']),without_standalone_xml=r['native_without_standalone_xml'],deactivation_ready=False)))
