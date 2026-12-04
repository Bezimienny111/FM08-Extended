"""Summarize one contiguous newgen observer journal by the registered club's country."""

import argparse
from collections import Counter
from datetime import date, timedelta
from hashlib import sha256
import json
from pathlib import Path

from read_factory_observer import REGISTERED_SITES


def unpack_date(packed):
    year, day = packed >> 16, packed & 0xffff
    value = date(year, 1, 1) + timedelta(days=day)
    if value.year != year:
        raise ValueError(f"Invalid native date {packed}")
    return value.isoformat()


def summarize(start, binding, events):
    if start["PID"] != binding["PID"] or start["Generation"] != binding["Generation"]:
        raise ValueError("The country map belongs to another process or world generation")
    if start["ModuleSHA256"] != binding["ModuleSHA256"]:
        raise ValueError("The country map belongs to a different private module")

    country_by_club = binding["NativeClubCountryByUID"]
    counters, excluded = Counter(), Counter()
    bands_by_country, clubs_by_country = {}, {}
    missing_clubs = set()
    seen = set()

    for sequence, event in enumerate(events, start["StartSequence"] + 1):
        if event["Sequence"] != sequence:
            raise ValueError(f"Missing or repeated observer sequence {sequence}")
        if event["UID"] in seen or event["UID"] <= 0:
            raise ValueError(f"Missing or repeated player UID at {sequence}")
        seen.add(event["UID"])
        if not start["StartGameDate"] <= event["PackedDate"] <= start["EndGameDate"]:
            raise ValueError(f"Factory event outside the selected season at {sequence}")
        receipt = event.get("Registration")
        if receipt is None:
            excluded[f'{event["Caller"]:08X}'] += 1
            continue
        if REGISTERED_SITES.get(event["Caller"]) != receipt["Site"] or event["Family"] != 2:
            raise ValueError(f"Unknown seasonal registration at {sequence}")

        counters["Registered"] += 1
        for key in ("FullContract", "SameAbility", "TrialApplied", "TrialRefused"):
            counters[key] += receipt.get(key, False)
        if not receipt["FullContract"] or not (1 <= event["CA"] <= event["PA"] <= 200):
            counters["InvalidForCalibration"] += 1
            continue
        club = receipt["ClubUID"]
        country = country_by_club.get(str(club))
        if country is None:
            counters["UnmappedCountry"] += 1
            missing_clubs.add(club)
            continue
        band = sum(event["PA"] >= limit for limit in (140, 160, 180, 190))
        bands_by_country.setdefault(country, [0] * 5)[band] += 1
        clubs_by_country.setdefault(country, set()).add(club)

    return {
        "FactoryEvents": len(events),
        "LastSequence": start["StartSequence"] + len(events),
        "LatestEventDate": unpack_date(events[-1]["PackedDate"]) if events else None,
        "Registered": counters["Registered"],
        "FullContract": counters["FullContract"],
        "SameAbility": counters["SameAbility"],
        "TrialApplied": counters["TrialApplied"],
        "TrialRefused": counters["TrialRefused"],
        "InvalidForCalibration": counters["InvalidForCalibration"],
        "UnmappedCountry": counters["UnmappedCountry"],
        "UnmappedClubUIDs": sorted(missing_clubs),
        "UnregisteredByFactoryReturn": dict(sorted(excluded.items())),
        "Bands": [[1, 139], [140, 159], [160, 179], [180, 189], [190, 200]],
        "NativePABandsByCountryUID": dict(sorted(bands_by_country.items())),
        "ClubCountsByCountryUID": {
            uid: len(clubs) for uid, clubs in sorted(clubs_by_country.items())
        },
    }


def verify_terminal(start, summary, terminal):
    if terminal["Status"] != "PASS_FULL_SEASON_CONTIGUOUS":
        raise ValueError("Observer did not finish the full season")
    if (terminal["PID"], terminal["Generation"]) != (start["PID"], start["Generation"]):
        raise ValueError("Terminal result belongs to a different game or generation")
    if (terminal["LastNativeDate"] < start["EndGameDate"]
            or terminal["NativeCount"] != summary["LastSequence"]
            or terminal["NativeRegistration"]["Matched"] != summary["Registered"]
            or terminal["NativeRegistration"]["Unmatched"]
            or terminal["BusyDrops"] or terminal["InvalidReads"]
            or terminal["JournalSHA256"] != summary["JournalSHA256"]):
        raise ValueError("Journal does not reconcile with the terminal native counters")
    return unpack_date(terminal["LastNativeDate"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("window", type=Path)
    parser.add_argument("--terminal", type=Path, help="Require the terminal native result to match this journal")
    args = parser.parse_args()
    start = json.loads((args.window / "START.json").read_bytes())
    binding = json.loads((args.window / "CLUB_COUNTRY_BINDING.json").read_bytes())
    journal = (args.window / "EVENTS.jsonl").read_bytes()
    if journal and not journal.endswith(b"\n"):
        raise ValueError("Incomplete last journal row. Read again after the observer publishes it.")
    events = [json.loads(line) for line in journal.splitlines()]
    summary = summarize(start, binding, events)
    labels_path = args.window / "COUNTRY_LABELS.json"
    if labels_path.is_file():
        labels = json.loads(labels_path.read_bytes())["NamesByNativeUID"]
        summary["CountryLabels"] = {
            uid: labels[str(uid)] for uid in summary["NativePABandsByCountryUID"]
        }
    summary["JournalSHA256"] = sha256(journal).hexdigest()
    summary["Coverage"] = "Contiguous journal prefix. Reconcile with terminal native counters for full-season coverage."
    if args.terminal is not None:
        terminal_raw = args.terminal.read_bytes()
        summary["TerminalNativeDate"] = verify_terminal(start, summary, json.loads(terminal_raw))
        summary["TerminalSHA256"] = sha256(terminal_raw).hexdigest()
        summary["Coverage"] = "Full season, reconciled with the terminal native counters."
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()