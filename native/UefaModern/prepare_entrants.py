"""Freeze the approved first-season field against X41; no downloads or DB writes.

Numerical coefficients come from the retained mirror tables. Published UEFA pot
orders cross-check the unmodified field. Rangers is an explicitly approved
project substitution, and the Conference field is then seeded again.
"""
import argparse
from decimal import Decimal
import hashlib
import html
import json
from pathlib import Path
import re
import struct


FIELDS = {
    "cl": (1301394, "UCL", 9, [
        "Bayern München|Real Madrid|Paris|Liverpool|Inter|Man City|Arsenal|Barcelona|Atleti",
        "B. Dortmund|Roma|Sporting CP|Aston Villa|Porto|Man Utd|Club Brugge|Real Betis|PSV",
        "Feyenoord|Lille|Bodø/Glimt|Napoli|Leipzig|Villarreal|Fenerbahçe|Shakhtar|Galatasaray",
        "Slavia Praha|S. Bratislava|Stuttgart|AEK Athens|LASK|Como|Lens|Viking|Sabah"]),
    "el": (1301396, "UEL", 9, [
        "Leverkusen|Benfica|Juventus|Milan|Lyon|AZ Alkmaar|Olympiacos|Real Sociedad|Marseille",
        "Ferencváros|Viktoria Plzeň|Union SG|GNK Dinamo|Salzburg|Celtic|Sparta Praha|Rennes|Anderlecht",
        "Sturm Graz|Lech Poznań|Crystal Palace|Bournemouth|Sunderland|Celje|Jagiellonia|Omonia|Celta",
        "Hoffenheim|Beşiktaş|Torreense|H. Beer-Sheva|N.E.C.|OFI Crete|Lillestrøm|Levski Sofia|Ararat-Armenia"]),
    "co": (99000001, "UECL", 6, [
        "Atalanta|Braga|Ajax|Freiburg|Monaco|Copenhagen",
        "Midtjylland|Crvena Zvezda|Gent|Panathinaikos|Pafos|Brighton",
        "Lugano|Getafe|KuPS Kuopio|Twente|L. Red Imps|Borac",
        "Sint-Truidense|Brann|Hearts|Kairat Almaty|Trabzonspor|Univ. Craiova",
        "Riga|Hajduk Split|Jablonec|Nordsjælland|Aarhus|Inter Escaldes",
        "Thun|CSKA Sofia|Kauno Žalgiris|Mjällby|Iberia Tbilisi|Egnatia"]),
}
OFFICIAL = {
    "cl": "https://www.uefa.com/uefachampionsleague/news/02a8-21717d0c6cb5-03a9a5ff1552-1000--champions-league-league-phase-draw-pots-confirmed/",
    "el": "https://www.uefa.com/uefaeuropaleague/news/02a8-21736c090a44-d0fdd9f91599-1000--europa-league-league-phase-draw-pots-confirmed/",
    "co": "https://www.uefa.com/uefaconferenceleague/news/02a8-21737b647a3a-5340384ad5f6-1000--conference-league-league-phase-draw-pots-confirmed/",
}
RANGERS_COEFFICIENT_SOURCE = "https://www.uefa.com/uefachampionsleague/news/02a2-1fdbe8841243-cc2d911740ee-1000--shakhtar-earn-automatic-place-in-2026-27-league-phase-tha/"
NEW_UIDS = {"Sabah": 1800400001, "Ararat-Armenia": 1800400002,
            "Iberia Tbilisi": 1800400003, "Pafos": 1800400004,
            "Riga": 1800400005, "Kauno Žalgiris": 1800110093}


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def load(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def coefficients(path, groups):
    tables = re.findall(r"<table\b.*?</table>", path.read_text(encoding="utf-8"), re.S)
    result = []
    for table in tables[:groups]:
        rows = []
        for row in re.findall(r"<tr\b.*?</tr>", table, re.S)[1:]:
            cells = re.findall(r"<td\b[^>]*>(.*?)</td>", row, re.S)
            if not cells:
                continue
            clean = lambda value: html.unescape(re.sub("<[^>]+>", " ",
                re.sub(r"<sup\b.*?</sup>", "", value, flags=re.S))).strip()
            need(len(cells) == 2, "Coefficient table shape changed")
            label, score = map(clean, cells)
            need(re.fullmatch(r"\d+\.\d{3}", score), "Invalid coefficient precision")
            rows.append((label, int(Decimal(score) * 1000)))
        result.append(rows)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    w = args.workspace.resolve()
    root = w / "FmLauncher/data/research/UEFA_MODERN_PORT_20261117"
    original = root / "DATABASE/entrants-readonly-20261118-105110719529"
    cached = root / "seed-sources-20261118-112651698261"
    teams_path = root / "DATABASE/X41-readback-20261118-110614892568/teams.json"
    links = load(original / "league-phase-links-v2.json")
    catalog = load(original / "club-families-en8.json")
    teams = load(teams_path)
    additions = load(w / "Dane/db/TEST_X41/UEFA_CLUB_PREPARATION.json")["Clubs"]
    nations = {n["names"][2]: n for n in catalog["Nations"]}
    families = {x["uid"]: x for x in catalog["Families"]}
    for club in additions:
        families[club["UID"]] = {"index": club["FamilyIndex"],
            "Nation": nations[club["Nation"]], "EnglishNames": [club["Name"]]}
    by_uid = {}
    for team in teams:
        by_uid.setdefault(team["UID"], []).append(team)
    by_name = {(x["Competition"], x["UEFAName"]): x for x in links}
    all_rows, records = [], []
    source_manifest = load(cached / "SOURCES.json")
    for cup, (uid, code, block, pot_names) in FIELDS.items():
        html_path = cached / (cup + ".html")
        source = next(x for x in source_manifest if x["Cup"] == cup)
        need(hashlib.sha256(html_path.read_bytes()).hexdigest() == source["SHA256"], "Cached coefficient source changed")
        pots = coefficients(html_path, len(pot_names))
        cup_rows = []
        for pot, (names, values) in enumerate(zip(pot_names, pots), 1):
            names = names.split("|")
            need(len(names) == len(values) == block, "Published pot/table size mismatch")
            for name, (mirror_name, coefficient) in zip(names, values):
                # Explicit positional alias ledger accompanies the frozen HTML.
                entry = by_name[(code, name)]
                club_uid = NEW_UIDS.get(name, entry.get("ClubUid"))
                nation = entry["Association"]
                substitute = name == "L. Red Imps"
                if substitute:
                    name, club_uid, nation, coefficient = "Rangers", 1570, "SCO", 59250
                need(club_uid in families, "Club family missing: " + name)
                family = families[club_uid]
                matches = [t for t in by_uid.get(club_uid, []) if t["Family"] == family["index"]]
                need(len(matches) == 1, "TEAM identity ambiguous: " + name)
                actual_nation = family["Nation"]["names"][2]
                need(actual_nation == {"ROU": "ROM"}.get(nation, nation), "Association mismatch: " + name)
                cup_rows.append({"CompetitionUid": uid, "UEFAName": name,
                    "TeamUid": club_uid, "FamilyIndex": family["index"],
                    "TeamIndex": matches[0]["Index"], "NationUid": family["Nation"]["uid"],
                    "Association": nation, "CoefficientX1000": coefficient,
                    "PublishedPotBeforeSubstitution": None if substitute else pot,
                    "CoefficientMirrorLabel": None if substitute else mirror_name,
                    "ProjectSubstitute": substitute})
        need(len(cup_rows) == len({r["TeamUid"] for r in cup_rows}) == 36, "Field not36 unique native teams")
        holder = next((x["TeamUid"] for x in cup_rows if cup == "cl" and x["UEFAName"] == "Paris"), 0)
        cup_rows.sort(key=lambda x: (x["TeamUid"] != holder if holder else False,
                                    -x["CoefficientX1000"], x["TeamUid"]))
        for rank, row in enumerate(cup_rows):
            row["SeedRank"] = rank + 1
            row["Pot"] = rank // block + 1
            # Conference substitution changes pots; other two must match UEFA.
            need(cup == "co" or row["Pot"] == row["PublishedPotBeforeSubstitution"], "UEFA pot mismatch")
        all_rows.extend(cup_rows)
        records.append(struct.pack("<2i", uid, holder) + b"".join(struct.pack("<3i", r["TeamUid"],
            r["NationUid"], r["CoefficientX1000"]) for r in cup_rows))
    need(len(all_rows) == len({x["TeamUid"] for x in all_rows}) == 108, "Cross-cup duplicate")
    need(not args.output.exists(), "Refusing existing output")
    args.output.mkdir(parents=True)
    data = {"Schema": 1, "Database": "TEST_X41", "Entrants": all_rows,
        "Sources": source_manifest, "OfficialPotSources": OFFICIAL,
        "RangersCoefficientSource": RANGERS_COEFFICIENT_SOURCE,
        "NumericalEvidence": "Retained mirror tables, cross-checked against published UEFA pot membership; Rangers59.250 official UEFA",
        "TiePolicy": "Pinned OpenFM coefficient descending, UID ascending; CL holder first",
        "UserDecision": {"FirstTest": "Rangers replaces Lincoln Red Imps; Conference pots recomputed",
            "Permanent": "Highest UEFA coefficient among eliminated final-round Conference qualifiers",
            "FairPlayAccess": False, "Status": "APPROVED_BY_USER"},
        "TechnicalStatus": "108_NATIVE_IDENTITIES_BOUND_NOT_GAMEPLAY_TESTED"}
    (args.output / "entrants.json").write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    (args.output / "entrants.bin").write_bytes(struct.pack("<3I", 0x55454E54, 36, 3) + b"".join(records))
    print(json.dumps({"Output": str(args.output), "Entrants": len(all_rows),
        "RangersPot": next(x["Pot"] for x in all_rows if x["UEFAName"] == "Rangers")}, ensure_ascii=True))


if __name__ == "__main__":
    main()
