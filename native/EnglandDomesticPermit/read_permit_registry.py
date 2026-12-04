"""Read an authenticated FM08 work-permit decision and the native permit roster."""

import argparse
from collections import Counter
from datetime import datetime, timezone
from pathlib import Path
import json
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "UefaModern"))
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATABASE, DATE, NATION_VTABLE

PERMITS = 0x01924328
PERSON_MANAGER_OFFSET = 0x38
PERSON_TYPES = {0x015AB12C: "player", 0x015E9CDC: "player_and_non_player"}


def decode_decision(raw, generation):
    approved, deferred, unresolved, locked, serial, gen, day, uid, owner, buyer, decision = (
        struct.unpack("<10Ii", raw)
    )
    if locked or (serial and (not gen or min(uid, owner, buyer) <= 0 or decision not in (-1, 0, 1))):
        raise ValueError("Invalid or busy permit decision sample")
    return {
        "ApprovedDecisions": approved, "NativeDeferred": deferred, "Unresolved": unresolved,
        "SampleSerial": serial, "SampleGeneration": gen, "PackedDate": day, "PersonUID": uid,
        "OwnerTeamUID": owner, "BuyerTeamUID": buyer, "PolicyDecision": decision,
        "CurrentGenerationSample": serial > 0 and gen == generation,
    }


def read_registry(reader):
    permit_rows, permit_head = reader.pointer_list(PERMITS, 100_000)
    manager = reader.u32(DATABASE + PERSON_MANAGER_OFFSET)
    main_address, extra_address = manager + 0x10, reader.u32(manager + 4)
    people, main = reader.pointer_list(main_address, 1_000_000)
    extra, extra_head = reader.pointer_list(extra_address, 1_000_000)

    rows = {}
    checked_nations = {}
    checked_types = set()
    for ptr in permit_rows:
        index, counter_a, counter_b, year, nation = struct.unpack("<IHHH2xI", reader.read(ptr, 16))
        # C21650 switches arrays without subtracting the main count from index.
        backing = people if index < len(people) else extra
        if index >= len(backing):
            raise ValueError(f"Permit index {index} is outside the native PERSON arrays")
        person = reader.read(backing[index], 0x1D)
        vt = struct.unpack_from("<I", person)[0]
        uid, person_index = struct.unpack_from("<II", person, 0x14)
        if vt not in PERSON_TYPES or not uid or index != person_index or not person[0x1C] & 4 or uid in rows:
            raise ValueError(f"Invalid or duplicate typed PERSON for permit index {index}")
        if vt not in checked_types:
            if reader.u32(vt + 0x10) != 0x01096C90 or reader.read(0x01096C90, 4) != bytes.fromhex("8b4114c3"):
                raise ValueError("Unexpected PERSON UID getter")
            checked_types.add(vt)

        if nation not in checked_nations:
            country = reader.read(nation, 0x18)
            if struct.unpack_from("<I", country)[0] != NATION_VTABLE:
                raise ValueError("Permit nation has the wrong native type")
            checked_nations[nation] = struct.unpack_from("<I", country, 0x14)[0]

        rows[uid] = {
            "PersonIndex": index, "PersonType": PERSON_TYPES[vt], "NationUID": checked_nations[nation], "Year": year,
            "Counter4": counter_a, "Counter6": counter_b,
        }

    # The capture requires stable pointer-list identity and native game state.
    for address, head in ((PERMITS, permit_head), (main_address, main), (extra_address, extra_head)):
        if reader.read(address, 16) != struct.pack(
            "<4I", head["Vtable"], head["Data"], head["Count"], head["Capacity"]
        ):
            raise ValueError("Native registry changed during capture")
    if reader.u32(DATABASE + PERSON_MANAGER_OFFSET) != manager or reader.u32(manager + 4) != extra_address:
        raise ValueError("Native PERSON registry changed during capture")
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pid", type=int, required=True)
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--person-uid", type=int, help="Select a UID if comparing before or after a trial")
    parser.add_argument("--baseline", action="store_true", help="Read existing permits without a decision observer")
    args = parser.parse_args()
    proof = json.loads((args.package / "READY_PRIVATE_OBSERVER.json").read_text(encoding="utf-8-sig"))
    reader = PrivateReadOnly(args.pid, args.package / "native/Fm08UefaDraw.dll", proof["NativeDllSha256"])
    try:
        load_address = reader.exports["fm08_uefa_private_modern_load_control"]
        before = reader.read(load_address, 64)
        load = struct.unpack("<16i", before)
        if load[2] != 7 or load[3] <= 0 or load[4] or load[11] != 2 or load[13] != 1 or load[15] != 1:
            raise ValueError("Pause in an authenticated enhanced career before reading")
        date = reader.u32(DATE)
        decision = None
        if not args.baseline:
            if not proof["DomesticPermitActualDecisionTrial"]:
                raise ValueError("Use a package with the permit trial or select baseline explicitly")
            install = reader.exports["fm08_private_domestic_permit_install_result"]
            if reader.u32(install) != 1:
                raise ValueError("Native permit decision hook is not installed")
            address = reader.exports["fm08_domestic_permit_diagnostics"]
            sample = reader.read(address, 44)
            decision = decode_decision(sample, load[3])
        rows = read_registry(reader)
        if not args.baseline and (reader.read(address, 44) != sample or reader.u32(install) != 1):
            raise ValueError("Permit sample changed during the read")
        if reader.read(load_address, 64) != before or reader.u32(DATE) != date:
            raise ValueError("Career state changed during capture")
    finally:
        reader.close()
    watched = args.person_uid or (decision["PersonUID"] if decision and decision["CurrentGenerationSample"] else None)
    report = {
        "Status": "PASSIVE_NATIVE_PERMIT_REGISTRY_READBACK", "PID": args.pid, "LoadGeneration": load[3],
        "NativeDate": date, "ModuleSHA256": proof["NativeDllSha256"], "UTC": datetime.now(timezone.utc).isoformat(),
        "Decision": decision, "SelectedPersonUID": watched,
        "SelectedExistingPermit": rows.get(watched), "RegistryCount": len(rows),
        "CountsByNationUID": dict(Counter(row["NationUID"] for row in rows.values())),
        "RegistryByPersonUID": rows,
    }
    with args.output.open("x", encoding="utf-8") as f:
        json.dump(report, f, indent=2)
        f.write("\n")
    print(json.dumps({k: v for k, v in report.items() if k != "RegistryByPersonUID"}))


if __name__ == "__main__":
    main()