"""Prepare a source-bound closed-league draft; never edits databases or game files."""
import argparse
import csv
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import conversion_audit as audit
import ext_profile
import pilot_candidates
import workbench as wb
import source_team_gate as team_gate


def policy_check(policy):
    if (policy.get('schema') != 1 or policy.get('divisions') != 1 or
            policy.get('teams') != 20 or policy.get('round_robin_legs') != 2 or
            policy.get('matchdays') != 38 or policy.get('promotion') is not False or
            policy.get('relegation') is not False or
            policy.get('official_competitions_other_than_superleague') is not False or
            policy.get('uefa_competitions') is not False or
            policy.get('national_team_competitions') is not False):
        raise ValueError('Approved closed one20club pilot policy required')
    leagues = policy.get('leagues', [])
    if (len(leagues) != 1 or leagues[0].get('parallel_level') != 0 or
            leagues[0].get('team_uids') != policy.get('club_selection', {}).get('team_uids') or
            any(leagues[0].get(k) != policy[k] for k in
                ('teams', 'round_robin_legs', 'matchdays', 'promotion', 'relegation'))):
        raise ValueError('Pilot league disagrees with its approved policy')


def fixture_model(uids):
    """Deterministic count oracle only; FM owns the real dates and fixture draw."""
    if len(uids) != 20 or len(set(uids)) != 20 or any(type(u) is not int or u <= 0 for u in uids):
        raise ValueError('Exactly20 distinct positive TEAM UIDs required')
    ring = list(uids)
    first = []
    for day in range(19):
        for i in range(10):
            home, away = ring[i], ring[-i-1]
            if (day+i) % 2:
                home, away = away, home
            first.append(dict(model_round=day+1, home_uid=home, away_uid=away))
        ring = [ring[0], ring[-1], *ring[1:-1]]
    games = first + [dict(model_round=g['model_round']+19,
                          home_uid=g['away_uid'], away_uid=g['home_uid']) for g in first]
    validate_model(games, uids)
    return games


def validate_model(games, uids):
    expected = {(h, a) for h in uids for a in uids if h != a}
    if len(games) != 380 or {(g['home_uid'], g['away_uid']) for g in games} != expected:
        raise ValueError('Model does not contain each oriented pair exactly once')
    if {g['model_round'] for g in games} != set(range(1, 39)):
        raise ValueError('Model round count differs')
    for day in range(1, 39):
        pairs = [g for g in games if g['model_round'] == day]
        participants = [uid for g in pairs for uid in (g['home_uid'], g['away_uid'])]
        if len(participants) != 20 or set(participants) != set(uids):
            raise ValueError('A club plays twice or is missing from a model round')


def stage_fragment(competition_uid):
    if type(competition_uid) is not int or not 0 < competition_uid < 2147483647:
        raise ValueError('Positive signed COMP UID required')
    stage = ET.Element('record', id='leag', index='0', type='league')
    selector = ET.SubElement(ET.SubElement(stage, 'list', id='teams'), 'record')
    ET.SubElement(selector, 'flags', id='id', value='get_division_teams')
    ET.SubElement(selector, 'integer', id='competition', value=str(competition_uid))
    for key, value in [('number_teams', 20), ('number_rounds', 2)]:
        ET.SubElement(stage, 'integer', id=key, value=str(value))
    rules = ET.SubElement(stage, 'list', id='sort_rules')
    for value in ['goal_difference', 'goals_for']:
        ET.SubElement(rules, 'flags', value=value)
    ET.SubElement(stage, 'boolean', id='top_team_are_champions', value='true')
    # Fragment deliberately cannot be installed: host, dates and sporting rules are unresolved.
    ET.indent(stage)
    return ET.tostring(stage, encoding='utf-8', xml_declaration=True)


def prepare(overview, source_audit, competition_uid, output, teams=None):
    overview, source_audit, output = (Path(p).resolve() for p in (overview, source_audit, output))
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():
        raise ValueError('New draft folder under Workbench/runs required')
    overview_file = overview/'RESULT.json'
    proof = ext_profile.read_json(overview_file)
    policy = ext_profile.read_json(pilot_candidates.POLICY)
    policy_check(policy)
    source = Path(proof['source']).resolve()
    before = wb.inventory(source)
    if (proof.get('status') != 'PASS_FULL_RANGE_TYPE10_OVERVIEW_IDENTITY_CANDIDATES_NOT_SELECTION' or
            proof.get('source_files') != before or
            wb.digest(overview/'clubs.csv') != proof['csv_sha256']):
        raise ValueError('Current bound club overview required')
    selection = policy['club_selection']
    proposal_file = Path(selection['proposal_path'])
    if (wb.digest(overview_file) != selection['overview_sha256'] or
            wb.digest(proposal_file) != selection['proposal_sha256']):
        raise ValueError('Approved proposal or overview changed')
    proposal = ext_profile.read_json(proposal_file)
    if (proposal['source_files'] != before or
            [r['uid'] for r in proposal['proposed']] != selection['team_uids'] or
            Path(selection['source']).resolve() != source):
        raise ValueError('Approved membership belongs to another source')
    typed = ext_profile.read_json(source_audit)
    if Path(typed['source']).resolve() != source or typed['source_files'] != before:
        raise ValueError('Native COMP audit belongs to another source')
    inspector = audit.load_pure(audit.COMP_SCHEMA, 'superleague_pilot_comp_schema')
    table = inspector.find_client_comp_table(audit.native_body(source/'client_db.dat'), typed['native_comp']['count'])
    if competition_uid in {r['uid'] for r in table['records']}:
        raise ValueError('Draft COMP UID is already occupied; never repurpose it')
    fragment = stage_fragment(competition_uid)
    with (overview/'clubs.csv').open(encoding='utf-8', newline='') as stream:
        rows = list(csv.DictReader(stream))
    if not teams:raise ValueError('Explicit source TEAM model is required for a new pilot draft')
    team_binding,source_teams=team_gate.checked(teams,before,selection['team_uids'])
    selected = pilot_candidates.approved_rows(rows, selection,source_teams=source_teams)
    games = fixture_model(selection['team_uids'])
    members = []
    for row in selected:
        members.append(dict(team_uid=int(row['TeamUID']), name=row['NameEN'],
                            family_uid=int(row['FamilyUID']), nation_uid=int(row['NationUID']),
                            expected_division_uid=int(row['DivisionUID']),
                            proposed_division_uid=competition_uid,
                            nationality_changes=False, identity_changes=False))
    if wb.inventory(source) != before:
        raise ValueError('Source changed during preparation')
    result = dict(schema=1, status='PASS_SOURCE_BOUND_PILOT_DRAFT_NOT_INSTALLABLE',
                  source=str(source), source_files=before,
                  policy_sha256=wb.digest(pilot_candidates.POLICY),
                  overview_sha256=wb.digest(overview_file),
                  source_audit_sha256=wb.digest(source_audit),
                  source_team_gate=team_binding,
                  builder_sha256=wb.digest(Path(__file__)),
                  draft_competition_uid=competition_uid, uid_allocated_in_database=False,
                  members=members, stages=1, table_type='league',
                  promotion=False, relegation=False, model_fixture_count=len(games),
                  model_matchdays=38, home_and_away_games_per_club=[19, 19],
                  model_is_native_fixture_draw=False, xml_is_installable=False,
                  native_writes=0, game_accessed=False,
                  required_before_install=['Host/init/reset feasibility', 'New COMP and names with independent native readback',
                    'Approved registration,substitutions,discipline and economics', 'Native calendar and date policy',
                    'Club membership/current and previous division semantics', 'Small database retention',
                    'Other competition/UEFA/national/reserve activity suppression', 'SI/newcareer/save/season tests'])
    output.mkdir(parents=True, exist_ok=False)
    with (output/'league-stage.fragment.xml').open('xb') as stream:
        stream.write(fragment)
    with (output/'fixture-count-model.csv').open('x', encoding='utf-8', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=['model_round', 'home_uid', 'away_uid'])
        writer.writeheader(); writer.writerows(games)
    result['outputs'] = wb.inventory(output)
    wb.dump_new(output/'PLAN.json', result)
    return result


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--overview', required=True); p.add_argument('--source-audit', required=True)
    p.add_argument('--competition-uid', required=True, type=int); p.add_argument('--output', required=True)
    p.add_argument('--teams',required=True)
    a = p.parse_args()
    result = prepare(a.overview, a.source_audit, a.competition_uid, a.output,a.teams)
    print(json.dumps(dict(status=result['status'], clubs=len(result['members']),
                          model_fixtures=result['model_fixture_count'], xml_is_installable=False)))
