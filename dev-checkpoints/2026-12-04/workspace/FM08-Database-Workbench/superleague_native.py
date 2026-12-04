"""New technical SUPERLEAGUE copy: one COMP and current divisions only; never installs."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
import struct
import zlib
import conversion_audit as audit
import conversion_language
import conversion_native
import conversion_stage
import ext_profile
import pilot_candidates
import superleague_pilot
import workbench as wb

CHANGED = {'client_db.dat', 'server_db.dat', 'lang_db.dat'}
LABELS_EN = ['Workbench Superleague Pilot', 'WB Superleague', 'WSL']
LABELS_PL = ['Superliga - próba warsztatu', 'Superliga - próba', 'WSL']


def sha(data):
    return hashlib.sha256(data).hexdigest()


def patch_memberships(data, rows, members, target_index):
    if type(target_index) is not int or target_index < 0:
        raise ValueError('Nonnegative native target COMP index required')
    by_uid = {r['TeamUID']: r for r in rows}
    if len(by_uid) != len(rows) or len({m['team_uid'] for m in members}) != len(members):
        raise ValueError('Duplicate TEAM identity in membership plan')
    changes = []
    for member in members:
        row = by_uid.get(member['team_uid'])
        if row is None:
            raise ValueError('Missing bound native TEAM')
        start, footer = row['RecordStart'], row['RecordFooter']
        if (start < 8 or footer < start+37 or footer+8 > len(data) or data[start] != 10 or
                struct.unpack_from('<ii', data, footer) != (row['TeamIndex'], row['TeamUID']) or
                struct.unpack_from('<i', data, start+7)[0] != row['CurrentDivisionIndex']):
            raise ValueError('TEAM source offset,identity or current division differs')
        if row['CurrentDivisionIndex'] == target_index:
            raise ValueError('Target membership already applied')
        changes.append(dict(uid=row['TeamUID'], at=start+7,
                            before=row['CurrentDivisionIndex'], after=target_index))
    output = conversion_native.edits(data, [(r['at'], 4, struct.pack('<i', r['after'])) for r in changes])
    inverse = conversion_native.edits(output, [(r['at'], 4, struct.pack('<i', r['before'])) for r in changes])
    if inverse != data:
        raise ValueError('Membership inverse changed protected TEAM bytes')
    return output, changes


def native_buffers(source, count, rows, members, uid, country_index):
    schema = audit.load_pure(audit.COMP_SCHEMA, 'superleague_native_comp')
    original = {name:audit.native_body(source/name) for name in ('client_db.dat', 'server_db.dat')}
    ct = schema.find_client_comp_table(original['client_db.dat'], count)
    st = schema.find_server_comp_table(original['server_db.dat'], ct)
    donor = next((r for r in st['records'] if r['uid'] == 45), None)
    if (donor is None or donor['variable_count'] != 0 or len(donor['raw']) != 68 or
            donor['raw'][19] != 0 or struct.unpack_from('<i', donor['raw'], 24)[0] != country_index):
        raise ValueError('Source-local simple Scottish top-level COMP donor required')
    new_server = schema.clone_server_comp_record(st, 45, uid, level=0)
    if new_server[:60] != donor['raw'][:60]:
        raise ValueError('Unexpected donor setting/history change')
    server_members, changes = patch_memberships(original['server_db.dat'], rows, members, count)
    expanded = {
        'client_db.dat':schema.append_record(original['client_db.dat'], ct, schema.client_mirror_of_server_record(new_server)),
        'server_db.dat':schema.append_record(server_members, st, new_server)}
    after_ct = schema.find_client_comp_table(expanded['client_db.dat'], count+1)
    after_st = schema.find_server_comp_table(expanded['server_db.dat'], after_ct)
    proofs = {}; buffers = {}
    for name, table in [('client_db.dat',after_ct),('server_db.dat',after_st)]:
        last = table['records'][-1]
        if last['uid'] != uid or last['index'] != count:
            raise ValueError('Appended COMP identity/index differs')
        reverted = conversion_native.edits(expanded[name], [
            (table['count_offset'],4,struct.pack('<i',count)),
            (last['start'],last['end']-last['start'],b'')])
        if name == 'server_db.dat':
            reverted = conversion_native.edits(reverted, [(r['at'],4,struct.pack('<i',r['before'])) for r in changes])
        if reverted != original[name]:
            raise ValueError('Full native inverse changed unrelated source bytes')
        buffers[name] = (source/name).read_bytes()[:9]+zlib.compress(expanded[name])
        proofs[name] = dict(full_source_inverse_exact=True, compressed_sha256=sha(buffers[name]),
                            expanded_sha256=sha(expanded[name]), new_record_hex=last['raw'].hex())
    return buffers, dict(files=proofs, membership_changes=changes, native_index=count,
                         new_comp_uid=uid, donor_comp_uid=45, donor_country_index=country_index,
                         donor_scope='TECHNICAL_CANDIDATE_SCO_GENERIC_NOT_FINAL_APPROVED_HOST_OR_RULES'), [r['uid'] for r in ct['records']]


def language_buffer(raw, source_uids, uid):
    schema = audit.load_pure(audit.COMP_SCHEMA, 'superleague_language_comp')
    encoded = []; proof = []
    for lang, before in audit.language_blocks(raw):
        table = schema.find_language_comp_table(before, source_uids)
        donor = next(r for r in table['records'] if r['uid'] == 45)
        labels = LABELS_PL if lang == 18 else LABELS_EN
        record = schema.make_language_comp_record(uid, labels, donor['suffixes'])
        after = schema.append_record(before, table, record)
        actual = schema.find_language_comp_table(after, [*source_uids,uid]); added = actual['records'][-1]
        reverted = conversion_native.edits(after, [
            (actual['count_offset'],4,struct.pack('<i',len(source_uids))),
            (added['start'],added['end']-added['start'],b'')])
        if reverted != before or added['names'] != labels or added['suffixes'] != donor['suffixes']:
            raise ValueError('LANG new label/inverse differs')
        proof.append(dict(language=lang, full_source_inverse_exact=True,
                          expanded_sha256=sha(after), new_record_hex=record.hex()))
        encoded.append((lang,zlib.compress(after)))
    packed = conversion_language.pack_archive(raw, encoded)
    for (lang, data), row in zip(audit.language_blocks(packed), proof, strict=True):
        if lang != row['language'] or sha(data) != row['expanded_sha256']:
            raise ValueError('Recompressed LANG readback differs')
    return packed, dict(languages=proof, compressed_sha256=sha(packed))


def prepare(draft_path, overview, audit_path, nations_path, registry_path):
    import source_team_gate as team_gate
    draft_path, overview, audit_path, nations_path = (Path(p).resolve() for p in
                                                    (draft_path,overview,audit_path,nations_path))
    draft = ext_profile.read_json(draft_path); source = Path(draft['source']).resolve()
    before = wb.inventory(source)
    policy = ext_profile.read_json(pilot_candidates.POLICY); superleague_pilot.policy_check(policy)
    source_teams=team_gate.restore(draft.get('source_team_gate'),before,policy['club_selection']['team_uids'])
    if (draft.get('status') != 'PASS_SOURCE_BOUND_PILOT_DRAFT_NOT_INSTALLABLE' or
            draft['source_files'] != before or draft['policy_sha256'] != wb.digest(pilot_candidates.POLICY) or
            draft['overview_sha256'] != wb.digest(overview/'RESULT.json') or
            draft['source_audit_sha256'] != wb.digest(audit_path)):
        raise ValueError('Exact current source-bound pilot draft required')
    conversion_stage.validate_registry(registry_path, source, before)
    info = ext_profile.read_json(overview/'RESULT.json'); typed = ext_profile.read_json(audit_path)
    nation = ext_profile.read_json(nations_path)
    if any(Path(r['source']).resolve() != source or r['source_files'] != before for r in [info,typed,nation]):
        raise ValueError('Overview/audit/NATION report belongs to another source')
    if (info['csv_sha256'] != wb.digest(overview/'clubs.csv') or
            info['native_report_sha256'] != wb.digest(overview/'native-clubs.json') or
            info['nations_sha256'] != wb.digest(nations_path)):
        raise ValueError('Bound native club/NATION report changed')
    with (overview/'clubs.csv').open(encoding='utf-8',newline='') as stream:
        selected = pilot_candidates.approved_rows(list(csv.DictReader(stream)), policy['club_selection'],source_teams=source_teams)
    if ([r['team_uid'] for r in draft['members']] != policy['club_selection']['team_uids'] or
            any(int(r['DivisionUID']) != m['expected_division_uid'] for r,m in zip(selected,draft['members'],strict=True))):
        raise ValueError('Draft changed the approved current membership')
    countries = [r for r in nation['rows'] if r['Uid'] == 793]
    if len(countries) != 1:
        raise ValueError('Typed Scottish technical country reference missing')
    native = ext_profile.read_json(overview/'native-clubs.json')['Rows']
    buffers, native_proof, uids = native_buffers(source, typed['native_comp']['count'], native,
        draft['members'], draft['draft_competition_uid'], countries[0]['Index'])
    buffers['lang_db.dat'], language_proof = language_buffer((source/'lang_db.dat').read_bytes(), uids, draft['draft_competition_uid'])
    if wb.inventory(source) != before:
        raise ValueError('Source changed during memory preparation')
    proof = dict(schema=1,status='PASS_SUPERLEAGUE_MEMORY_TRANSFORM_INVERSE_NOT_DB_DELIVERY',
                 source=str(source),source_files=before,draft_sha256=wb.digest(draft_path),
                 builder_sha256=wb.digest(Path(__file__)),native=native_proof,language=language_proof,
                 xml_runtime_installed=False,game_accessed=False,si_verified=False)
    return buffers, proof


def stage(draft, overview, source_audit, nations, registry, output):
    output = Path(output).resolve()
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():
        raise ValueError('New stage directory under Workbench/runs required')
    buffers, proof = prepare(draft, overview, source_audit, nations, registry)
    source = Path(proof['source']); files = proof['source_files']
    destination = output/'WorkbenchSuperleague'
    name_xml = destination.name+'.xml'
    mappings = {name:conversion_stage.target_for(name,source.name) for name in files if name not in CHANGED}
    reserved = {name_xml,'manifest.json','SHA256SUMS.txt','WORKBENCH_TECHNICAL_FIXTURE.json'}
    if len(set(mappings.values())) != len(mappings) or set(mappings.values()) & reserved:
        raise ValueError('Technical copy metadata collides with source')
    xml = conversion_stage.metadata((source/(source.name+'.xml')).read_bytes(),destination.name)
    output.mkdir(parents=True,exist_ok=False); wb.dump_new(output/'MEMORY_PROOF.json',proof)
    destination.mkdir(exist_ok=False)
    for name, relative in mappings.items():
        target = destination/relative; target.parent.mkdir(parents=True,exist_ok=True)
        with (source/name).open('rb') as incoming, target.open('xb') as outgoing:
            shutil.copyfileobj(incoming,outgoing,1024*1024)
        if wb.digest(target) != files[name]['sha256']:
            raise ValueError('Copied file/provenance differs')
    for name,data in buffers.items():
        with (destination/name).open('xb') as stream: stream.write(data)
        if wb.digest(destination/name) != sha(data): raise ValueError('Transform file readback differs')
    with (destination/name_xml).open('xb') as stream: stream.write(xml)
    wb.dump_new(destination/'manifest.json',dict(Name=destination.name,Variant='SUPERLEAGUE',
        RequiresModernUefaModule=False,RequiresSeparateExperimentalRuntime=True,
        Status='TECHNICAL_DATA_ONLY_NOT_FOR_GAME_OR_RELEASE',Source=str(source),SourcePins=files,
        SiVerified=False,RuntimeVerified=False,CompatibilityCatalogFinalized=False))
    wb.dump_new(destination/'WORKBENCH_TECHNICAL_FIXTURE.json',dict(schema=1,purpose='NOT_FOR_GAME_OR_RELEASE',
        scope='One new COMP and20currentdivision edits; old previous/euro memberships preserved; all other competition suppression UNIMPLEMENTED',SI='PENDING',FM='PENDING'))
    sums = wb.inventory(destination)
    with (destination/'SHA256SUMS.txt').open('x',encoding='utf-8') as stream:
        for name,value in sums.items(): stream.write(value['sha256']+'  '+name+'\n')
    if wb.inventory(source) != files: raise ValueError('Source changed during technical copy')
    result = dict(schema=1,status='TECHNICAL_SUPERLEAGUE_COPY_WRITTEN_NATIVE_READBACK_PENDING',
                  source=str(source),source_files=files,destination=str(destination),
                  output_files=wb.inventory(destination),copied_source_mapping=mappings,
                  memory_proof_sha256=wb.digest(output/'MEMORY_PROOF.json'),
                  changed_dat_hashes={name:wb.digest(destination/name) for name in CHANGED},
                  comp_uid=proof['native']['new_comp_uid'],membership_changes=20,
                  source_overview=str(Path(overview).resolve()),source_nations=str(Path(nations).resolve()),
                  SI='PENDING',FM='PENDING',runtime_ready=False,game_accessed=False)
    wb.dump_new(output/'COPY_PROOF.json',result)
    return result


if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ['draft','overview','source-audit','nations','source-registry','output']:p.add_argument('--'+arg,required=True)
    a=p.parse_args();r=stage(a.draft,a.overview,a.source_audit,a.nations,a.source_registry,a.output)
    print(json.dumps(dict(status=r['status'],destination=r['destination'],runtime_ready=False)))
