"""Compile private FM08 UEFA league-phase resources; never install them.

The caller supplies the actual draw matrices, dates and explicit financial
policy. There are no implicit monetary defaults or modifications to source EFA.
The native host must supply the solver-ordered entrant list. These resources
alone do not replace stock European setup, progression or ranking callbacks.
"""
from __future__ import annotations

import copy
import datetime as dt
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import xml.etree.ElementTree as E


UIDS = (1301394, 1301396, 99000001)
MEMBERS = ("eur/eur_champions_cup.xml", "eur/eur_europa_league.xml", "eur/eur_conference_league.xml")
MONTHS = ("", "jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec")
WEEKDAYS = ("mon", "tue", "wed", "thu", "fri", "sat", "sun")


def classic_finance_policy():
    """Explicit opt-in: approved classic amounts, not modern UEFA proposals.

    ENTRY and complete TV are native Finance adapter obligations. The generic
    league parser does not consume appearance_money; writing it into XML must
    never be presented as retaining a paid entry fee. Conference remains0.
    This helper does not modify an archive or activate an existing deployment.
    """
    decision = "User18Nov2026: preserve classic CL/EL; extraPO0; CLfinal7m/4mEUR"

    def phase(win, draw):
        return dict(Currency="euro", Appearance=0, Win=win, Draw=draw, Decision=decision)

    def round_money(appearance=0, winner=0, loser=0):
        return dict(Currency="euro", Appearance=appearance, Winner=winner,
                    Loser=loser, Decision=decision)

    return {
        "Mode": "CLASSIC_EXPLICIT_OPT_IN_NATIVE_ENTRY_AND_FULL_TV_REQUIRED",
        "LeaguePhase": {UIDS[0]: phase(600000, 300000),
                        UIDS[1]: phase(40000, 20000), UIDS[2]: phase(0, 0)},
        "Knockout": {
            UIDS[0]: [round_money(), round_money(2200000), round_money(2500000),
                      round_money(3000000), round_money(winner=7000000, loser=4000000)],
            UIDS[1]: [round_money(), round_money(70000), round_money(300000),
                      round_money(600000), round_money(winner=2500000, loser=1500000)],
            UIDS[2]: [round_money() for _ in range(5)]},
        "NativeEntry": {UIDS[0]: dict(Cash=4400000, CurrencyId=7, IncomeClass=3),
                        UIDS[1]: dict(Cash=1000000, CurrencyId=22, IncomeClass=3)},
        "NativeTV": {UIDS[0]: "E1E710 full36 field after completed final; phase0 payment context",
                     UIDS[1]: "E1F640 eight quarterfinalists after final; final/semi supplement"},
        "Qualifying": {
            "CLQ1": round_money(loser=100000), "CLQ2": round_money(loser=100000),
            "CLQ3": round_money(), "CLQ4": round_money(),
            "ELQ1": round_money(70000), "ELQ2": round_money(70000),
            "ELQ3": round_money(), "ELQ4": round_money()},
        "QualifyingWitness": {
            "CLQ1": "Pinned update802 CL XML prel stage_name30: loser100000EUR",
            "CLQ2": "Pinned update802 CL XML prel stage_name31: loser100000EUR",
            "CLQ3": "Pinned update802 stage_name32 has no explicit money; new qualifierPO0",
            "ELQ1": "Pinned E252A0 stage_name149 E2549C: appearance70000EUR",
            "ELQ2": "Pinned E252A0 stage_name150 E25520: appearance70000EUR",
            "ELHistoricalUnmapped": [
                "Optional stage_name21 E253F8: appearance70000EUR",
                "Old proper round stage_name6 E255AF: appearance170000+winner70000EUR"],
            "ELNewRounds": "User19Nov2026: ELQ3/ELQ4 zero; do NOT transfer old stage6 award",
            "ELStage6TransferEnabled": False},
        "ConferenceFinanceEnabled": False,
        "RuntimeIntegration": "REQUIRED: exact native COMP/STAGE credit and persisted receipt book",
    }


def modern_finance_policy(rates_path):
    """User-approved2026/27 amounts; STAGED resources, never an installation.

    XML covers native match/KO awards only. Entry, league-rank redistribution,
    conditional cross-cup qualifying fees and TV require the versioned runtime.
    Old ABI1 cannot be represented as supporting this policy by changing XML.
    """
    facts = json.loads(rates_path.read_text(encoding="utf-8-sig"))
    require(facts["Currency"] == "EUR" and facts["Status"] == "OFFICIAL_RATES_USER_APPROVED_IMPLEMENTATION_PENDING",
            "Explicit approved modern rate facts required")
    require(facts["TVDecision"].startswith("USER_APPROVED_NATIVE_RANK50_V1"), "TV policy approval missing")
    approval_path = rates_path.parent / "APPROVED_FINANCE_POLICY.json"
    approval = json.loads(approval_path.read_text(encoding="utf-8-sig"))
    semantic = json.dumps(dict(Rates=facts["Rates"],Qualification=facts["Qualification"]),sort_keys=True,separators=(",",":"))
    require(approval["TVModel"] == "NATIVE_RANK50_V1"
            and hashlib.sha256(semantic.encode()).hexdigest() == approval["OfficialRateSemanticSha256"]
            and facts["Source"]["Sha256"] == approval["OfficialPdfSha256"], "Approved financial source/rates differ")
    require(hashlib.sha256((rates_path.parent / "UEFA_CIRCULAR_48_2026.pdf").read_bytes()).hexdigest() == facts["Source"]["Sha256"],
            "Official modern source pin changed")
    decision = "User20Nov2026: full UEFA2026/27 premiums and native-ranking50/50 TV"

    def money(appearance=0, winner=0, loser=0):
        return dict(Currency="euro", Appearance=appearance, Winner=winner, Loser=loser, Decision=decision)

    phase, knockout, entry, ranks = {}, {}, {}, {}
    for uid,key in zip(UIDS,("CL","EL","CONF")):
        rate = facts["Rates"][key]
        require(all(isinstance(amount,int) and 0 < amount <= 1000000000 for amount in rate.values()), "Invalid official monetary rate")
        phase[uid] = dict(Currency="euro", Appearance=0, Win=rate["LeagueWin"], Draw=rate["LeagueDraw"], Decision=decision)
        knockout[uid] = [money(rate[field]) for field in ("KnockoutPlayoff","Round16","Quarterfinal","Semifinal")]
        # Final totals: winner receives finalist amount plus additional winner
        # amount. Do not misread the extra EUR6.5m/6m/3m as the full winner fee.
        knockout[uid].append(money(winner=rate["Finalist"]+rate["WinnerAdditional"],loser=rate["Finalist"]))
        # Pinned native EUR ID7 for ALL modern entry fees. Legacy EL's ID22 was
        # CHF, explicitly NOT a valid currency to reuse for modern EUR4.31m.
        entry[uid] = dict(Cash=rate["Participation"],CurrencyId=7,IncomeClass=3)
        ranks[uid] = dict(ShareEUR=rate["RankShareBase"],Shares=666,
            DrawSavingsEUR=rate["LeagueDraw"],Top8ExtraEUR=rate["Top8Extra"],Places9To16ExtraEUR=rate["Places9To16Extra"])
    return dict(Mode="MODERN2026_APPROVED_AMOUNTS_STAGED_REQUIRES_FINANCE_POLICY2_RUNTIME",
        PolicyId=2, Source=facts["Source"],SourceFactsSha256=hashlib.sha256(rates_path.read_bytes()).hexdigest(),
        ApprovalSha256=hashlib.sha256(approval_path.read_bytes()).hexdigest(),
        LeaguePhase=phase,Knockout=knockout,NativeEntry=entry,NativeLeagueRanking=ranks,
        NativeTV=dict(Model="NATIVE_RANK50_V1",PoolsEUR={uid:facts["Rates"][key]["ValuePillarPool"] for uid,key in zip(UIDS,("CL","EL","CONF"))},Shares=666),
        # Route-conditional fees must be calculated once by the annual host
        # after actual cross-cup progression. No unconditional XML fees/refunds.
        Qualifying={key:money() for key in ("CLQ1","CLQ2","CLQ3","CLQ4","ELQ1","ELQ2","ELQ3","ELQ4")},
        NativeQualifying=facts["Qualification"],ConferenceFinanceEnabled=True,
        RuntimeIntegration="REQUIRED_POLICY2_NOT_IMPLEMENTED_BY_THIS_RESOURCE_GENERATOR",
        LegacyPaidReceipts="preserve original policy; never reprice or duplicate after load")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def efa_module(workspace):
    path = workspace / "FM08-Database-Tools/scratch/pol3_efa_r8_20261107.py"
    spec = importlib.util.spec_from_file_location("verified_efa", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def replace_member(efa, archive, name, content):
    """Append new payload and retarget one copied index leaf; retain old bytes."""
    require(name in archive["members"], "Replacement member does not exist")
    require(isinstance(content, bytes), "Replacement content must be bytes")
    result = copy.deepcopy(archive)
    directory = result["tree"]
    parts = name.split("/")
    for part in parts[:-1]:
        matches = [row for row in directory["directories"] if row["name"] == part]
        require(len(matches) == 1, "Ambiguous directory")
        directory = matches[0]
    matches = [row for row in directory["files"] if row["name"] + row["extension"] == parts[-1]]
    require(len(matches) == 1, "Ambiguous replacement leaf")
    row = matches[0]
    row.update(offset=len(result["data"]), size=len(content), stored_size=len(content))
    result["data"] += content
    result["members"][name] = content
    parsed = efa.parse(efa.repack(result))
    require(all(parsed["members"][key] == value for key, value in archive["members"].items() if key != name),
            "Replacement changed an unrelated resource")
    require(parsed["members"][name] == content, "Replacement readback differs")
    return parsed


def draw_records(path):
    """Read the already-verified reference matrix container, not live pointers."""
    raw = path.read_bytes()
    require(len(raw) == 12 + 3 * 1104, "Draw input length differs")
    require(struct.unpack_from("<III", raw) == (0x55445257, 1104, 3), "Unsupported draw input")
    result = {}
    for i in range(3):
        at = 12 + i * 1104
        uid, stage, teams, days, slots = struct.unpack_from("<5i", raw, at)
        require(uid in UIDS and uid not in result and teams == slots == 36, "Draw identity differs")
        require(days == (6 if uid == UIDS[2] else 8), "Unexpected matchday count")
        cells = struct.unpack_from("<1024b", raw, at + 20)
        matrix = [list(cells[day * 64:day * 64 + 36]) for day in range(days)]
        validate_matrix(matrix)
        result[uid] = {"ReferenceStage": stage, "Matrix": matrix}
    require(set(result) == set(UIDS), "All three cups are required")
    return result


def validate_matrix(matrix):
    require(len(matrix) in (6, 8), "Expected 6 or 8 matchdays")
    seen = [set() for _ in range(36)]
    homes = [0] * 36
    for row in matrix:
        require(len(row) == 36, "Expected 36 slots")
        for team, value in enumerate(row):
            require(type(value) is int and 1 <= abs(value) <= 36, "Invalid opponent")
            other = abs(value) - 1
            require(other != team and other not in seen[team], "Self or repeated opponent")
            require(row[other] == (-(team + 1) if value > 0 else team + 1), "Asymmetric pair")
            seen[team].add(other)
            homes[team] += value > 0
    require(all(value == len(matrix) // 2 for value in homes), "Unbalanced home/away totals")


def add(parent, tag, key=None, value=None, **attributes):
    if key is not None:
        attributes["id"] = key
    if value is not None:
        attributes["value"] = str(value)
    return E.SubElement(parent, tag, {key: str(value) for key, value in attributes.items()})


def compile_league_phase(uid, matrix, dates, money):
    """Native XML shape only. Caller must complete modern KO/ranking host."""
    require(uid in UIDS, "Unknown competition")
    validate_matrix(matrix)
    count = 6 if uid == UIDS[2] else 8
    require(len(matrix) == len(dates) == count, "Date/matrix count differs")
    parsed_dates = [dt.date.fromisoformat(value) for value in dates]
    require(parsed_dates == sorted(set(parsed_dates)), "Dates must be unique and ordered")
    first_year = parsed_dates[0].year
    require(all(dt.date(first_year, 7, 1) <= day <= dt.date(first_year + 1, 6, 30) for day in parsed_dates),
            "Dates outside one FM season")
    require(set(money) == {"Currency", "Appearance", "Win", "Draw", "Decision"}, "Explicit financial policy required")
    require(money["Currency"] in ("euro", "pound_sterling") and money["Decision"], "Currency/decision missing")
    require(all(type(money[key]) is int and 0 <= money[key] <= 100000000 for key in ("Appearance", "Win", "Draw")),
            "Invalid money; no implicit template defaults")

    root = E.Element("properties", {"competition": str(uid)})
    root.append(E.Comment("PRIVATE PROTOTYPE: requires UEFA native host; not a standalone rules update."))
    add(root, "integer", "version", 1)
    # Root parser D6C240 string-compares the type through table015F54D0;
    # unlike stage enum parser D6DD90, it does NOT accept numeric21/22.
    add(root, "integer", "type", "club_champions_cup" if uid == UIDS[0] else "cup_winners_cup")
    add(root, "integer", "level", 0)
    add(root, "integer", "year", first_year)
    add(root, "integer", "base_year", first_year)
    add(root, "integer", "year_interval", 1)
    add(root, "integer", "discipline_index", 0)
    add(root, "record", "date_range", start_month="jul", start_year_offset=0, end_month="jun", end_year_offset=1)
    stages = add(root, "list", "stages")
    stage = add(stages, "record", "leag", index=0, type="league")
    add(stage, "integer", "stage_name", 145)
    add(stage, "integer", "number_teams", 36)
    add(stage, "integer", "number_rounds", 1)
    # Confirmed DD2010 key mxlg -> byte +0x10, not an invented native field.
    add(stage, "integer", "max_league_games", count)
    add(stage, "flags", "priority", "continental_cup_high")
    add(stage, "flags", "subs_rules", "three_from_seven")
    add(stage, "flags", "fixture_order", "straight")
    add(stage, "flags", "tv_type", "satellite")
    sort = add(stage, "list", "sort_rules")
    add(sort, "flags", value="goal_difference")
    add(sort, "flags", value="goals_for")
    stage.append(E.Comment("Modern remaining tie-breaks require the host; these two native keys are only the prefix."))
    stage.append(E.Comment("Entrants are supplied in solver slot order by the native host, not selected from a domestic division."))
    add(stage, "integer", "points_for_win", 3)
    add(stage, "integer", "points_for_draw", 1)
    for key, source in (("appearance_money", "Appearance"), ("win_prize_money", "Win"), ("draw_prize_money", "Draw")):
        add(stage, "record", key, cash=money[source], currency=money["Currency"])

    # DD0140 requires an actual stage schedule. Without it LEAGUE_SETTINGS+70
    # remains zero and DD3750 reads date[0] through50E1A0 (live X43 warning).
    native_schedule = add(add(stage, "list", "schedule"), "record")
    for key, day in (("start_date", parsed_dates[0]), ("end_date", parsed_dates[-1])):
        add(native_schedule, "record", key, day_of_week=WEEKDAYS[day.weekday()],
            day_of_month=day.day, month=MONTHS[day.month], year=day.year)
    add(native_schedule, "integer", "number_dates", count)
    add(native_schedule, "string", "check_clashes", "domestic")
    match_days = add(native_schedule, "list", "match_days")
    for weekday in sorted({d.weekday() for d in parsed_dates}):
        day = add(match_days, "record")
        add(day, "string", "day_of_week", WEEKDAYS[weekday])
        add(day, "integer", "time", 1945)
    date_list = add(native_schedule, "list", "dates")
    fixture_dates = add(root, "list", "fixture_dates")
    for i, day in enumerate(parsed_dates):
        attributes = dict(day_of_week=WEEKDAYS[day.weekday()], day_of_month=day.day,
                          month=MONTHS[day.month], year=day.year, time=1945)
        add(date_list, "record", **attributes)
        add(fixture_dates, "record", main_stage_name=145, info_2=i, **attributes)

    schedules = add(root, "list", "league_fixtures")
    schedule = add(schedules, "record", stage_name=145, index=0, year=first_year)
    add(schedule, "boolean", "alternate_home_and_away", "false")
    fixtures = add(schedule, "list", "league_fixtures")
    for row, day in zip(matrix, parsed_dates):
        for slot, value in enumerate(row):
            if value > 0:
                # D71B20 rebases these explicit pair dates from COMP+E6,
                # which is2000 in the pinned generic ctor, to COMP+D8/current
                # season. Stage schedule DD0140 instead uses base_year/+14A.
                add(fixtures, "record", day_of_week=WEEKDAYS[day.weekday()], day_of_month=day.day,
                    month=MONTHS[day.month], year=2000+day.year-first_year, home_team=slot, away_team=value - 1, time=1945)
    E.indent(root, space="  ")
    content = E.tostring(root, encoding="utf-8", xml_declaration=True)
    check = E.fromstring(content)
    require(len(check.findall("list[@id='league_fixtures']/record/list/record")) == count * 18, "Fixture count readback differs")
    return content


KO_STAGES = (("play", 21, 16, 2), ("r16x", 164, 16, 2),
             ("qfin", 17, 8, 2), ("sfin", 18, 4, 2), ("finl", 20, 2, 1))


def append_knockout_chain(league_xml, dates, money):
    """One native CUP_STAGE per modern round; native bracket adapter required.

    The native XML witnesses are CL's fixed_draw/do_not_swap_teams and U20's
    requirements(stage=...). No stock qualification/draw selector may silently
    replace the separately validated modern rank-band bracket.
    """
    root = E.fromstring(league_xml)
    uid = int(root.get("competition", "-1"))
    require(uid in UIDS, "Unknown competition")
    stages = root.find("list[@id='stages']")
    require(stages is not None and len(stages) == 1 and stages[0].get("id") == "leag",
            "Expected a league-only input, not an already extended resource")
    first_year = int(root.find("integer[@id='year']").get("value"))
    pair_rows = root.findall("list[@id='league_fixtures']/record/list/record")
    source_year = min(int(x.get("year")) for x in pair_rows)
    league_dates = [dt.date(first_year+int(x.get("year"))-source_year, MONTHS.index(x.get("month")), int(x.get("day_of_month")))
                    for x in pair_rows]
    require(league_dates, "League fixtures missing")
    require(len(dates) == len(money) == 5, "All five knockout rounds required")
    parsed = []
    previous_end = max(league_dates)
    for (_, _, _, legs), days, payment in zip(KO_STAGES, dates, money):
        require(len(days) == legs, "Wrong leg date count")
        actual = [dt.date.fromisoformat(x) for x in days]
        require(actual == sorted(set(actual)) and actual[0] > previous_end
                and actual[-1] <= dt.date(first_year + 1, 6, 30), "Overlapping/out-of-season knockout dates")
        require(set(payment) == {"Currency", "Appearance", "Winner", "Loser", "Decision"}, "Explicit KO payment policy required")
        require(payment["Currency"] in ("euro", "pound_sterling") and payment["Decision"], "KO currency/decision missing")
        require(all(type(payment[x]) is int and 0 <= payment[x] <= 100000000
                    for x in ("Appearance", "Winner", "Loser")), "Invalid KO payment")
        previous_end = actual[-1]
        parsed.append(actual)
    fixture_dates = root.find("list[@id='fixture_dates']")
    if fixture_dates is None:
        fixture_dates = add(root, "list", "fixture_dates")
    previous_id = "leag"
    for index, ((stage_id, name, teams, legs), days, payment) in enumerate(zip(KO_STAGES, parsed, money), 1):
        stage = add(stages, "record", stage_id, index=index, type="cup")
        require_list = add(stage, "list", "requirements")
        add(require_list, "record", stage=previous_id)
        stage.append(E.Comment("Native host supplies exact bracket pairs; no fallback stock selector."))
        rounds = add(stage, "list", "rounds")
        round_node = add(rounds, "record")
        add(round_node, "integer", "stage_name", name)
        draw_day = days[0] - dt.timedelta(days=1)
        require(draw_day > (max(league_dates) if index == 1 else parsed[index - 2][-1]),
                "Draw must follow completion of previous round")
        add(round_node, "record", "draw_date", day_of_week=WEEKDAYS[draw_day.weekday()],
            day_of_month=draw_day.day, month=MONTHS[draw_day.month], year=draw_day.year, time=1200)
        for leg, day in enumerate(days):
            attributes = {"main_stage_name": name}
            if legs == 2:
                attributes["sub_stage_name"] = 3 + leg
            date_node = add(round_node, "record", "date" if leg == 0 else "date_2", **attributes)
            add(date_node, "flags", "match_rules", "extra_time, pen" if leg == legs - 1 else "")
            add(fixture_dates, "record", day_of_week=WEEKDAYS[day.weekday()], day_of_month=day.day,
                month=MONTHS[day.month], year=day.year, time=1945, **attributes)
        for key, value in (("number_legs", legs), ("number_replays", 0),
                           ("number_teams", teams), ("number_matches", teams // 2)):
            add(round_node, "integer", key, value)
        add(round_node, "flags", "draw_rules", "fixed_draw, do_not_swap_teams, allow_fixed_draw_viewing")
        add(round_node, "flags", "subs_rules", "three_from_seven")
        add(round_node, "flags", "priority", "continental_cup_high")
        add(round_node, "flags", "stadium_rules", "host" if legs == 1 else "home")
        add(round_node, "flags", "tv_type", "satellite")
        for key, source in (("appearance_money", "Appearance"), ("winner_prize_money", "Winner"),
                            ("loser_prize_money", "Loser")):
            add(round_node, "record", key, cash=payment[source], currency=payment["Currency"])
        previous_id = stage_id
    E.indent(root, space="  ")
    return E.tostring(root, encoding="utf-8", xml_declaration=True)


def qualifying_layout(shape):
    """Same frozen22-node contract as UefaQualificationPlan/native graph.

    Resource compilation is not allocation or a draw. Validate every incoming
    and outgoing seat before turning this already selected shape into XML.
    """
    require(len(shape) == 4 and all(type(x) is int for x in shape), "Four integer shape fields required")
    n, m, k, j = shape
    require(36 <= n <= 44 and 8 <= m <= 16 and 0 <= k <= 256 and 0 <= j <= 512, "Unsupported qualifying shape")
    l, c = m - 8, n - 28
    e = k - 22 + 2 * l
    q = 164 + 4 * l - 2 * e - j
    sizes = [(2*c, 2*c), (24, 52-n), (12, 0), (10, 4), (2*m-16, 2*m-16), (8, 16-m), (4, 0),
             (2*e, 2*e), (22-2*l, 44-4*l-k), (14, 3), (12, 0), (24, 5),
             (j-q, j-q), (82+2*l, q), (52, 0), (38, 5), (2*c-16, 0), (8, 0), (10, 0),
             (36, 29), (36, 13), (36, 0)]
    flows = [(0,0,1,c),(1,0,2,12),(2,0,3,6),(3,0,19,5),(4,0,5,l),(5,0,6,4),(6,0,19,2),
             (0,1,16,2*c-16),(0,1,17,16-c),(1,1,10,12),(2,1,11,6),(3,1,20,5),
             (4,1,9,l),(5,1,20,4),(6,1,20,2),(7,0,8,e),(8,0,9,11-l),(9,0,11,7),
             (10,0,11,6),(11,0,20,12),(7,1,13,e),(8,1,14,11-l),(9,1,15,7),(10,1,18,6),
             (11,1,21,12),(12,0,13,(j-q)//2),(13,0,14,41+l),(14,0,15,26),(15,0,21,19),
             (16,0,17,c-8),(17,0,18,4),(18,0,21,5)]
    require(all(count >= 0 for _, _, _, count in flows), "Negative qualifying transfer")
    flows = [f for f in flows if f[3]]
    ids = ("c1ch", "c2ch", "c3ch", "c4ch", "c2lg", "c3lg", "c4lg",
           "e1mn", "e2mn", "e3mn", "e3ch", "e4mn", "f1mn", "f2mn", "f3mn", "f4mn", "f2ch", "f3ch", "f4ch")
    names = (30,31,32,6,31,32,6,149,150,32,32,6,30,31,32,6,31,32,6)
    nodes = []
    for i, (teams, fresh) in enumerate(sizes):
        cup = 0 if i < 7 or i == 19 else 1 if i < 12 or i == 20 else 2
        stage = 0 if i >= 19 else i+6 if i < 7 else i-1 if i < 12 else i-6
        require(0 <= fresh <= teams <= 128 and teams % 2 == 0, "Invalid qualifying round size")
        require(fresh + sum(f[3] for f in flows if f[2] == i) == teams, "Unbalanced incoming qualifiers")
        require(sum(f[3] for f in flows if f[0] == i and not f[1]) == (teams//2 if i < 19 else 0),
                "Unbalanced qualifying winners")
        require(sum(f[3] for f in flows if f[0] == i and f[1]) == (teams//2 if i < 12 else 0),
                "Unbalanced qualifying losers")
        nodes.append(dict(Node=i, Cup=cup, Uid=UIDS[cup], Index=stage, Teams=teams, Direct=fresh,
                          Id=ids[i] if i < 19 else "leag", Name=names[i] if i < 19 else 145))
    return nodes, flows


def append_qualifying_chain(xmls, shape, calendar, money):
    """Compile all19 qualifying nodes before an isolated annual FM test.

    Native gate defers qualifiers until actual resolved fields exist, including
    the explicit full-first-season mode. The completion adapter retries all3
    selectors after activation. The before-allocation host updates round sizes
    from that season's actual graph; keep every19-node template stage present.
    XML requirements express native feeder dependencies, including OTHER cups;
    they do not choose winners or invent substitute clubs. Native construction,
    empty-index handling and annual calendar still require gameplay validation.
    """
    require(set(xmls) == set(UIDS), "All three full phase resources required")
    nodes, flows = qualifying_layout(shape)
    require(set(calendar) == set(money) == set(range(19)), "Explicit calendar and money required for all19 nodes")
    roots = {uid: E.fromstring(content) for uid, content in xmls.items()}
    years = {int(root.find("integer[@id='year']").get("value")) for root in roots.values()}
    require(len(years) == 1, "Qualifying resources have different base years")
    year = years.pop()
    phase_first = {}
    for uid, root in roots.items():
        require(root.get("competition") == str(uid), "Qualifying resource identity mismatch")
        stages = root.find("list[@id='stages']")
        require(stages is not None and [int(x.get("index")) for x in stages] == list(range(6)),
                "Qualifiers require exactly phase0 and knockout1..5, without previous qualifiers")
        # This phase0 barrier is enforced by the host, including frozen first
        # season; a static requirement for missing first-year qualifiers blocks it.
        require(stages[0].find("list[@id='requirements']") is None, "Phase0 requires the native annual readiness gate")
        rows = root.findall("list[@id='league_fixtures']/record/list/record")
        require(rows, "Missing actual phase fixture template")
        epoch = min(int(x.get("year")) for x in rows)
        phase_first[uid] = min(dt.date(year + int(x.get("year")) - epoch,
                                      MONTHS.index(x.get("month")), int(x.get("day_of_month"))) for x in rows)
    parsed = {}
    for node in nodes[:19]:
        i = node["Node"]; row = calendar[i]; payment = money[i]
        require(set(row) == {"Draw", "Legs"} and len(row["Legs"]) == 2, "Two-leg qualifier calendar required")
        draw = dt.date.fromisoformat(row["Draw"]); legs = [dt.date.fromisoformat(d) for d in row["Legs"]]
        require(legs == sorted(set(legs)) and dt.date(year,6,1) <= draw < legs[0]
                and dt.date(year,7,1) <= legs[0] and legs[-1] < phase_first[node["Uid"]], "Invalid qualifier dates")
        require(set(payment) == {"Currency", "Appearance", "Winner", "Loser", "Decision"}
                and payment["Currency"] in ("euro", "pound_sterling") and payment["Decision"]
                and all(type(payment[x]) is int and 0 <= payment[x] <= 100000000 for x in ("Appearance","Winner","Loser")),
                "Explicit valid qualifying money required; no implicit defaults")
        parsed[i] = draw, legs
    for source, _, target, _ in flows:
        end = parsed[source][1][-1]
        start = parsed[target][1][0] if target < 19 else phase_first[nodes[target]["Uid"]]
        require(end < start, "Cross-cup feeder finishes after target first leg")
    for node in nodes[:19]:
        if not node["Teams"]:
            continue  # sparse native index remains reserved; do not make zero-team ties
        i = node["Node"]; uid = node["Uid"]; root = roots[uid]; draw, legs = parsed[i]
        stage = add(root.find("list[@id='stages']"), "record", node["Id"], index=node["Index"], type="cup")
        stage.append(E.Comment("Native host supplies resolved actual qualifiers and updates this round's counts before allocation; full first and annual seasons require the explicit owner."))
        dependencies = sorted({source for source, _, target, _ in flows if target == i})
        if dependencies:
            requirements = add(stage, "list", "requirements")
            for source in dependencies:
                feeder = nodes[source]; attrs = {"stage": feeder["Id"]}
                if feeder["Uid"] != uid: attrs["comp"] = feeder["Uid"]
                add(requirements, "record", **attrs)
        round_node = add(add(stage, "list", "rounds"), "record")
        add(round_node, "integer", "stage_name", node["Name"])
        # Proven legacy name6 avoids colliding with the distinct modern9..24
        # playoff name21. Its displayed qualifying label can be modernized later.
        add(round_node, "record", "draw_date", day_of_week=WEEKDAYS[draw.weekday()],
            day_of_month=draw.day, month=MONTHS[draw.month], year=draw.year, time=1200)
        fixture_dates = root.find("list[@id='fixture_dates']")
        for leg, day in enumerate(legs):
            attrs = dict(main_stage_name=node["Name"], sub_stage_name=3+leg)
            date = add(round_node, "record", "date" if leg == 0 else "date_2", **attrs)
            add(date, "flags", "match_rules", "extra_time, pen" if leg else "")
            add(fixture_dates, "record", day_of_week=WEEKDAYS[day.weekday()], day_of_month=day.day,
                month=MONTHS[day.month], year=day.year, time=1945, **attrs)
        for key, value in (("number_legs",2),("number_replays",0),("number_teams",node["Teams"]),("number_matches",node["Teams"]//2)):
            add(round_node,"integer",key,value)
        for key, value in (("draw_rules","fixed_draw, do_not_swap_teams, allow_fixed_draw_viewing"),
                           ("subs_rules","three_from_seven"),("priority","continental_cup_high"),
                           ("stadium_rules","home"),("tv_type","satellite")):
            add(round_node,"flags",key,value)
        payment = money[i]
        for key, source in (("appearance_money","Appearance"),("winner_prize_money","Winner"),("loser_prize_money","Loser")):
            add(round_node,"record",key,cash=payment[source],currency=payment["Currency"])
    result = {}
    for uid, root in roots.items():
        dates = root.find("list[@id='fixture_dates']"); unique = {}
        for row in dates:
            unique.setdefault(tuple(sorted(row.attrib.items())), row)
        dates[:] = sorted(unique.values(), key=lambda row:(int(row.get("year")), MONTHS.index(row.get("month")),
                           int(row.get("day_of_month")), int(row.get("time","0"))))
        E.indent(root,space="  "); result[uid] = E.tostring(root,encoding="utf-8",xml_declaration=True)
    return result


def build_annual_classic_resources(workspace, phase_resources, output, financial_policy=None):
    """New complete19-node template with the approved classic XML payments.

    Runtime owns actual annual counts before ROUND_SETTINGS allocation; this
    deliberately nonsparse template reserves every possible qualifying index.
    Entry and TV are paid ONLY by FinancialWorld, not duplicated in these XMLs.
    """
    policy = financial_policy if financial_policy is not None else classic_finance_policy()
    shape = [42, 10, 24, 106]
    xmls, source_pins = {}, {}

    def payment(parent, key, amount, currency):
        row = parent.find(f"record[@id='{key}']")
        require(row is not None, "Missing explicit existing XML payment: " + key)
        row.set("cash", str(amount)); row.set("currency", currency)

    for uid, member in zip(UIDS, MEMBERS):
        source = phase_resources / Path(member).name
        content = source.read_bytes()
        source_pins[str(source)] = hashlib.sha256(content).hexdigest()
        root = E.fromstring(content)
        stages = root.findall("list[@id='stages']/record")
        require(root.get("competition") == str(uid) and len(stages) == 6
                and [int(s.get("index")) for s in stages] == list(range(6)), "Expected explicit complete phase/KO resource input")
        phase = policy["LeaguePhase"][uid]
        for key, name in (("appearance_money", "Appearance"), ("win_prize_money", "Win"), ("draw_prize_money", "Draw")):
            payment(stages[0], key, phase[name], phase["Currency"])
        for stage, money in zip(stages[1:], policy["Knockout"][uid]):
            rounds = stage.findall("list[@id='rounds']/record")
            require(len(rounds) == 1, "One explicit KO round required")
            for key, name in (("appearance_money", "Appearance"), ("winner_prize_money", "Winner"), ("loser_prize_money", "Loser")):
                payment(rounds[0], key, money[name], money["Currency"])
        E.indent(root, space="  ")
        xmls[uid] = E.tostring(root, encoding="utf-8", xml_declaration=True)
    years = {int(E.fromstring(x).find("integer[@id='year']").get("value")) for x in xmls.values()}
    require(len(years) == 1, "All three template years must agree")
    year = years.pop()
    groups = [0, 1, 2, 3, 1, 2, 3, 0, 1, 2, 2, 3, 0, 1, 2, 3, 1, 2, 3]
    nodes, _ = qualifying_layout(shape)
    calendar, payments = {}, {}
    for node, group in zip(nodes[:19], groups):
        i = node["Node"]
        first = dt.date(year, 7, 10) + dt.timedelta(days=14 * group + (0 if i < 7 else 2))
        calendar[i] = dict(Draw=(first - dt.timedelta(days=6)).isoformat(), Legs=[first.isoformat(), (first + dt.timedelta(days=7)).isoformat()])
        if node["Cup"] == 0:
            key = "CLQ" + str({30: 1, 31: 2, 32: 3, 6: 4}[node["Name"]])
        elif node["Cup"] == 1:
            key = "ELQ" + str({149: 1, 150: 2, 32: 3, 6: 4}[node["Name"]])
        else:
            key = None
        payments[i] = dict(policy["Qualifying"][key]) if key else dict(Currency="euro", Appearance=0, Winner=0, Loser=0,
            Decision="Modern route-conditional fees require host" if policy.get("PolicyId")==2 else "Conference prototype disabled by user")
    compiled = append_qualifying_chain(xmls, shape, calendar, payments)
    manifest = build_private_archive(workspace, workspace / "data/updates/update-802/data/comps.efa", compiled, output, qualifying_shape=shape)
    require(manifest["QualifyingXmlStagesPerCup"] == [7, 5, 7], "Every19-node template stage must survive compilation")
    for path, digest in source_pins.items():
        require(hashlib.sha256(Path(path).read_bytes()).hexdigest() == digest, "Original phase resource changed")
    summary = dict(Status="COMPILED_NOT_FM_VALIDATED", TemplateMode="ALL19_NODES_NATIVE_HOST_REBINDS_COUNTS_BEFORE_ALLOCATION",
                   SourcePhaseResources=source_pins, FinancePolicy=policy, QualifyingCalendar=calendar, QualifyingPayments=payments,
                   NativeEntryAndTVRequired=True, ConferenceFinanceEnabled=policy["ConferenceFinanceEnabled"],
                   RequiredFinancialPolicy=policy.get("PolicyId",1),RuntimeFinancialImplementationProven=False,
                   ArchiveSha256=manifest["OutputSha256"])
    with (output / "ANNUAL_POLICY.json").open("x", encoding="utf-8") as stream:
        json.dump(summary, stream, indent=2)
    return summary


def build_annual_modern_resources(workspace, phase_resources, output, rates_path):
    """Explicit modern staging entry point; original classic builder unchanged."""
    return build_annual_classic_resources(workspace,phase_resources,output,modern_finance_policy(rates_path))


def build_private_archive(workspace, source_path, xmls, output, qualifying_shape=None):
    require(set(xmls) == set(UIDS), "Refusing a partial one-cup archive")
    require(not output.exists(), "Private output already exists")
    stage_counts = []
    for uid, content in xmls.items():
        root = E.fromstring(content)
        require(root.get("competition") == str(uid), "Resource identity mismatch")
        stage_counts.append(len(root.findall("list[@id='stages']/record")))
    if qualifying_shape is None:
        require(stage_counts in ([1, 1, 1], [6, 6, 6]), "All three resources must have the same complete phase scope")
    else:
        nodes, _ = qualifying_layout(qualifying_shape)
        for uid, content in xmls.items():
            root = E.fromstring(content); stages = root.findall("list[@id='stages']/record")
            expected = {n["Index"]: n for n in nodes[:19] if n["Uid"] == uid and n["Teams"]}
            require(len(stages) == 6+len(expected) and len({s.get("index") for s in stages}) == len(stages),
                    "Partial or duplicated qualifying resource scope")
            require({int(s.get("index")) for s in stages} == set(range(6)) | set(expected), "Wrong native qualifier stage indexes")
            for s in stages[6:]:
                n = expected[int(s.get("index"))]
                require(s.get("id") == n["Id"] and s.get("type") == "cup"
                        and int(s.find("list[@id='rounds']/record/integer[@id='number_teams']").get("value")) == n["Teams"],
                        "Qualifying XML differs from frozen native graph")
    full_chain = stage_counts[0] >= 6
    source_raw = source_path.read_bytes()
    efa = efa_module(workspace)
    require(hashlib.sha256(source_raw).hexdigest() == efa.EXPECTED_SOURCE_SHA256["data/updates/update-802/data/comps.efa"],
            "Source archive is not the pinned FM08 update-802 archive")
    original = efa.parse(source_raw)
    result = original
    for uid, member in zip(UIDS, MEMBERS):
        if member in result["members"]:
            result = replace_member(efa, result, member, xmls[uid])
        else:
            result = efa.add_member(result, member, xmls[uid])
    data = efa.repack(result)
    checked = efa.parse(data)
    require(all(checked["members"][name] == value for name, value in original["members"].items() if name != MEMBERS[0]),
            "An unrelated stock member changed")
    output.mkdir(parents=True, exist_ok=False)
    with (output / "comps.efa").open("xb") as handle:
        handle.write(data)
    for uid, member in zip(UIDS, MEMBERS):
        with (output / Path(member).name).open("xb") as handle:
            handle.write(xmls[uid])
    manifest = {"Status": ("PRIVATE_ALL_PHASE_RESOURCES_ONLY_NOT_INSTALLABLE_GAMEPLAY" if full_chain
                           else "PRIVATE_LEAGUE_PHASE_RESOURCES_ONLY_NOT_INSTALLABLE_GAMEPLAY"),
                "Source": str(source_path), "SourceSha256": hashlib.sha256(source_raw).hexdigest(),
                "OutputSha256": hashlib.sha256(data).hexdigest(), "StockMembersPreservedExceptCL": True,
                "AddedMembers": list(MEMBERS[1:]), "RequiredNativeHost": True, "KnockoutXmlStagesPerCup": 5 if full_chain else 0,
                "QualifyingShape": list(qualifying_shape) if qualifying_shape is not None else None,
                "QualifyingXmlStagesPerCup": [count-6 for count in stage_counts] if qualifying_shape is not None else [0,0,0],
                "Pending": ["native setup/ordered entrants", "modern ranking suffix",
                            "knockout progression and bracket", "companion export/restore", "FM runtime verification"]}
    with (output / "RESULT.json").open("x", encoding="utf-8") as handle:
        json.dump(manifest, handle, indent=2)
    require(source_path.read_bytes() == source_raw, "Source changed during compilation")
    require(efa.parse((output / "comps.efa").read_bytes())["members"] == checked["members"], "Disk readback differs")
    return manifest
