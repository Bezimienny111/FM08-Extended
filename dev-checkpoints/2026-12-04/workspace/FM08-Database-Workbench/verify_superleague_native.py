"""Independently read a technical SUPERLEAGUE copy; no FM launch or installation."""
import argparse
import csv
import json
from pathlib import Path
import struct
import club_overview
import conversion_audit as audit
import conversion_native
import database_inspect
import ext_profile
import nation_export
import native_export
import relation_snapshot
import superleague_native
import workbench as wb


def csv_rows(path):
    with path.open(encoding='utf-8-sig',newline='') as stream:
        return list(csv.DictReader(stream))


def verify_club_rows(before, after, uids, target_index):
    old = {int(r['TeamUID']):r for r in before}
    new = {int(r['TeamUID']):r for r in after}
    if len(old)!=len(before) or len(new)!=len(after) or set(old)!=set(new) or not set(uids)<=set(old):
        raise ValueError('Native TEAM coverage or uniqueness differs')
    changed=[]
    for uid,row in old.items():
        expected=dict(row)
        if uid in uids:
            expected['CurrentDivisionIndex']=str(target_index)
        if new[uid]!=expected:
            raise ValueError('Unplanned native TEAM field changed: '+str(uid))
        if new[uid]!=row:changed.append(uid)
    if set(changed)!=set(uids):raise ValueError('Not every approved membership changed')
    return sorted(changed)


def verify(run, baseline):
    run,baseline=Path(run).resolve(),Path(baseline).resolve()
    if (wb.HERE/'runs').resolve() not in run.parents or (run/'RESULT.json').exists():
        raise ValueError('Owned unverified stage run required')
    copy=ext_profile.read_json(run/'COPY_PROOF.json');memory=ext_profile.read_json(run/'MEMORY_PROOF.json')
    source,dest=Path(copy['source']),Path(copy['destination'])
    if dest.parent!=run or copy['status']!='TECHNICAL_SUPERLEAGUE_COPY_WRITTEN_NATIVE_READBACK_PENDING':
        raise ValueError('Technical superleague copy proof required')
    if (wb.inventory(source)!=copy['source_files'] or wb.inventory(dest)!=copy['output_files'] or
            wb.digest(run/'MEMORY_PROOF.json')!=copy['memory_proof_sha256']):
        raise ValueError('Source/candidate or memory proof changed')
    manifest=ext_profile.read_json(dest/'manifest.json')
    if (manifest['Variant']!='SUPERLEAGUE' or manifest['RequiresModernUefaModule'] is not False or
            manifest['RequiresSeparateExperimentalRuntime'] is not True or
            any(manifest[k] for k in ['SiVerified','RuntimeVerified','CompatibilityCatalogFinalized'])):
        raise ValueError('Candidate falsely claims runtime/SI admission')
    original=database_inspect.metadata(source/(source.name+'.xml'))
    if database_inspect.metadata(dest/(dest.name+'.xml'))!=dict(original,name=dest.name):
        raise ValueError('Unrelated native XML metadata changed')
    for name,relative in copy['copied_source_mapping'].items():
        if wb.digest(dest/relative)!=copy['source_files'][name]['sha256']:
            raise ValueError('Copied source/provenance differs')
    for name,pin in copy['changed_dat_hashes'].items():
        expected=(memory['language']['compressed_sha256'] if name=='lang_db.dat'
                  else memory['native']['files'][name]['compressed_sha256'])
        if pin!=expected or wb.digest(dest/name)!=pin:
            raise ValueError('Actual transform not bound to full inverse proof')
    schema=audit.load_pure(audit.COMP_SCHEMA,'verify_superleague_comp')
    native=memory['native'];count=native['native_index'];uid=native['new_comp_uid']
    bodies={name:audit.native_body(dest/name) for name in ['client_db.dat','server_db.dat']}
    ct=schema.find_client_comp_table(bodies['client_db.dat'],count+1)
    st=schema.find_server_comp_table(bodies['server_db.dat'],ct)
    for name,table in [('client_db.dat',ct),('server_db.dat',st)]:
        row=table['records'][-1]
        if row['uid']!=uid or row['index']!=count or row['raw'].hex()!=native['files'][name]['new_record_hex']:
            raise ValueError('New native COMP record differs')
        restored=conversion_native.edits(bodies[name],[(table['count_offset'],4,struct.pack('<i',count)),
                                                      (row['start'],row['end']-row['start'],b'')])
        if name=='server_db.dat':
            restored=conversion_native.edits(restored,[(r['at'],4,struct.pack('<i',r['before'])) for r in native['membership_changes']])
        if restored!=audit.native_body(source/name):raise ValueError('Written full native source inverse differs')
    old_uids=[r['uid'] for r in ct['records'][:-1]]
    language=[]
    for (lang,data),(old_lang,before) in zip(audit.language_blocks((dest/'lang_db.dat').read_bytes()),
                                          audit.language_blocks((source/'lang_db.dat').read_bytes()),strict=True):
        if lang!=old_lang:raise ValueError('Language order changed')
        table=schema.find_language_comp_table(data,[*old_uids,uid]);added=table['records'][-1]
        expected=superleague_native.LABELS_PL if lang==18 else superleague_native.LABELS_EN
        if added['uid']!=uid or added['names']!=expected:raise ValueError('New label differs')
        inverse=conversion_native.edits(data,[(table['count_offset'],4,struct.pack('<i',count)),
                                            (added['start'],added['end']-added['start'],b'')])
        if inverse!=before:raise ValueError('Written full language inverse differs')
        language.append(lang)
    prior,_=relation_snapshot.verify(baseline)
    if Path(prior['source']).resolve()!=source or prior['files']!=copy['source_files']:
        raise ValueError('Native baseline export belongs to another source')
    readback=run/'native-readback';native_export.export(dest,readback)
    actual,_=relation_snapshot.verify(readback)
    unchanged=[name for name in prior['exports'] if name.endswith('.csv') and name!='clubs.csv']
    if any(actual['exports'][name]!=prior['exports'][name] for name in unchanged):
        raise ValueError('Protected full native player/relation export differs')
    members={r['uid'] for r in native['membership_changes']}
    changed=verify_club_rows(csv_rows(baseline/'clubs.csv'),csv_rows(readback/'clubs.csv'),members,count)
    nations=nation_export.export(dest,run/'nation-readback')
    old_nations=ext_profile.read_json(copy['source_nations'])
    semantic=lambda rows:[{k:r[k] for k in ['Index','Uid','EnglishNames']} for r in rows]
    if semantic(nations['rows'])!=semantic(old_nations['rows']):raise ValueError('Typed NATION identities changed')
    overview=club_overview.export(dest,run/'club-overview',run/'nation-readback/RESULT.json')
    old_rows=csv_rows(Path(copy['source_overview'])/'clubs.csv');new_rows=csv_rows(run/'club-overview/clubs.csv')
    verify_club_rows([{k:r[k] for k in ['TeamUID','TeamIndex','CurrentDivisionIndex','PreviousDivisionIndex','EuropeanCompetitionIndex','SecondaryDivisionIndex','RegionalDivisionIndex','ReputationRaw','FamilyUID','NationUID','NameEN']} for r in old_rows],
                     [{k:r[k] for k in ['TeamUID','TeamIndex','CurrentDivisionIndex','PreviousDivisionIndex','EuropeanCompetitionIndex','SecondaryDivisionIndex','RegionalDivisionIndex','ReputationRaw','FamilyUID','NationUID','NameEN']} for r in new_rows],members,count)
    if {int(r['TeamUID']) for r in new_rows if r['DivisionUID']==str(uid)}!=members:
        raise ValueError('New league membership not exactly the approved20clubs')
    if wb.inventory(source)!=copy['source_files'] or wb.inventory(dest)!=copy['output_files']:
        raise ValueError('Source/candidate changed during readback')
    result=dict(schema=1,status='PASS_TECHNICAL_SUPERLEAGUE_COPY_NATIVE_READBACK_NOT_SI_OR_FM',
                source=str(source),destination=str(dest),native_competitions=count+1,new_comp_uid=uid,
                native_teams=overview['full_type10_count'],changed_team_uids=changed,
                protected_csv_exact=unchanged,languages=language,full_written_native_and_language_inverse_exact=True,
                nation_identities=len(nations['rows']),source_unchanged=True,game_accessed=False,installed=False,
                SI='PENDING',FM='PENDING',runtime_ready=False,
                evidence_pins={name:wb.digest(run/name) for name in ['MEMORY_PROOF.json','COPY_PROOF.json','native-readback/provenance.json','nation-readback/RESULT.json','club-overview/RESULT.json']})
    wb.dump_new(run/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',required=True);p.add_argument('--baseline-export',required=True)
    a=p.parse_args();r=verify(a.run,a.baseline_export)
    print(json.dumps(dict(status=r['status'],native_teams=r['native_teams'],changed_clubs=len(r['changed_team_uids']),runtime_ready=False)))
