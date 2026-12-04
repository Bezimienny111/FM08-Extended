"""Bind the frozen first-season draw to native ranking metadata, without downloads.

Creates a NEW output directory. No database, EFA, save or launcher is changed.
The binary is pointer-free input data, not a complete runtime configuration.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct

from prepare_entrants import FIELDS, OFFICIAL
from prepare_resources import draw_records


def need(ok, message):
    if not ok:
        raise ValueError(message)


def load(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def prepare(entrants_path, slots_path, plans_path):
    entrants = load(entrants_path)["Entrants"]
    slots = load(slots_path)["Cups"]
    plans = draw_records(plans_path)
    need(len(entrants) == len({r["TeamUid"] for r in entrants}) == 108, "Invalid 108-club field")
    need(len(slots) == 3, "Expected three frozen draws")
    result, records = [], []
    for code, (uid, _, _, pots) in FIELDS.items():
        field = {r["TeamUid"]: r for r in entrants if r["CompetitionUid"] == uid}
        published = {name: i + 1 for i, name in enumerate("|".join(pots).split("|"))}
        draws = [r for r in slots if r["CompetitionUid"] == uid]
        need(len(draws) == 1 and len(field) == 36, "Missing or ambiguous cup")
        teams = draws[0]["SlotTeamUids"]
        need(len(teams) == len(set(teams)) == 36 and set(teams) == set(field), "Draw field mismatch")
        counts = Counter(r["CoefficientX1000"] for r in field.values())
        for r in field.values():
            if r["ProjectSubstitute"]:
                need(counts[r["CoefficientX1000"]] == 1,
                     "Substitute coefficient tie requires an official D8 decision")
            else:
                need(r["UEFAName"] in published, "Missing published coefficient tie order")
        # Published UEFA pot ordering resolves equal coefficients; UID/name is
        # never a tiebreak. A substituted club is allowed only at a unique coef.
        order = sorted(field.values(), key=lambda r: (-r["CoefficientX1000"],
                       published.get(r["UEFAName"], 0)))
        tie_order = {r["TeamUid"]: i + 1 for i, r in enumerate(order)}
        matrix = plans[uid]["Matrix"]
        games = len(matrix)
        rows = []
        for slot, team_uid in enumerate(teams):
            opponents = [teams[abs(day[slot]) - 1] for day in matrix]
            need(len(set(opponents)) == games and team_uid not in opponents, "Repeated/self opponent")
            row = {"TeamUid": team_uid, "CoefficientX1000": field[team_uid]["CoefficientX1000"],
                   "CoefficientTieOrder": tie_order[team_uid], "OpponentUids": opponents,
                   "DisciplinePoints": -1}
            rows.append(row)
        for row in rows:
            for opponent in row["OpponentUids"]:
                need(row["TeamUid"] in next(r["OpponentUids"] for r in rows if r["TeamUid"] == opponent),
                     "Asymmetric opponent graph")
        # Fm08UefaRank.h: uid, 7 observed stats, discipline, coefficient, tie rank,
        # eight opponent UID slots. Observed stats remain zero, cards UNAVAILABLE.
        packed = b"".join(struct.pack("<19i", r["TeamUid"], *([0] * 7), -1,
                          r["CoefficientX1000"], r["CoefficientTieOrder"],
                          *r["OpponentUids"], *([0] * (8 - games))) for r in rows)
        records.append(struct.pack("<3I", uid, games, 0) + packed)
        result.append({"CompetitionUid": uid, "Games": games, "SlotTeamUids": teams,
                       "PairDecisions": 0, "RankingRows": rows,
                       "PairTable": [cell for day in matrix for cell in day]})
    return result, struct.pack("<3I", 0x55534544, 1, 3) + b"".join(records)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--entrants", required=True, type=Path)
    parser.add_argument("--slots", required=True, type=Path)
    parser.add_argument("--plans", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    need(not args.output.exists(), "Refusing existing output directory")
    cups, binary = prepare(args.entrants, args.slots, args.plans)
    need(len(binary) == 8256, "Unexpected native ranking transport size")
    sources = {str(p.resolve()): hashlib.sha256(p.read_bytes()).hexdigest()
               for p in (args.entrants, args.slots, args.plans, Path(__file__),
                         Path(__file__).with_name("prepare_entrants.py"),
                         Path(__file__).with_name("prepare_resources.py"))}
    document = {"Schema": 1, "Status": "FIRST_SEASON_METADATA_BOUND_NOT_INSTALLED",
                "Cups": cups, "Sources": sources, "PublishedTieSources": OFFICIAL,
                "TiePolicy": "Published UEFA order for equal coefficients; substitute must have unique coefficient",
                "Discipline": "-1 until exact native per-match coverage is complete",
                "BracketDecisions": "0 is the frozen deterministic first-test bracket, not a claim of random draw"}
    args.output.mkdir(parents=True)
    (args.output / "runtime-seed.json").write_text(json.dumps(document, indent=2, ensure_ascii=True) + "\n", encoding="utf-8")
    (args.output / "runtime-seed.bin").write_bytes(binary)
    print(json.dumps({"Output": str(args.output), "Cups": 3, "Clubs": 108,
                      "Bytes": len(binary), "Status": document["Status"]}))


if __name__ == "__main__":
    main()
