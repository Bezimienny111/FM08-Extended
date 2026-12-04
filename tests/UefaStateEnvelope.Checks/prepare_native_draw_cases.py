"""Build owned native-draw fixtures from the pinned reference; never modify it."""
import hashlib
import json
from pathlib import Path
import struct
import sys


def main():
    source, output = Path(sys.argv[1]), Path(sys.argv[2])
    wanted = (1301394, 1301396, 99000001)
    stages = {}
    uid = stage = None
    for raw in source.read_text(encoding="utf-8-sig").splitlines():
        parts = raw.split(" status=", 1)[0].split()
        if not parts:
            continue
        if parts[0] == "comp":
            uid, stage = int(parts[2]), None
            # Preserve the upstream file; FM08's appended database record must
            # use a UID after its original87M tail, before generated100M UIDs.
            if uid == 31051584:
                uid = 99000001
        elif parts[0] == "stage" and uid in wanted:
            stage = int(parts[1])
            stages[(uid, stage)] = {"teams": int(parts[3]), "plan": {}, "have": 0}
        elif parts[:2] == ["phase", "plan"] and uid in wanted and stage is not None:
            d = stages[(uid, stage)]
            row = int(parts[2])
            if row in d["plan"]:
                raise ValueError("Duplicate plan row")
            d["plan"][row] = [int(x) for x in parts[3:]]
        elif parts[:2] == ["phase", "draw"] and uid in wanted and stage is not None:
            d = stages[(uid, stage)]
            command = parts[2]
            if command == "groups":
                d["groups"] = int(parts[3]); d["have"] |= 1
            elif command == "pots":
                for key, i in (("pots", 3), ("block", 5), ("per_pot", 7), ("split", 9)):
                    d[key] = -1 if parts[i] == "-" else int(parts[i])
                d["have"] |= 2
            elif command == "days":
                for key, i in (("home", 4), ("run", 6), ("first_w", 8), ("first", 9), ("last_w", 11), ("last", 12)):
                    d[key] = int(parts[i])
                d["have"] |= 4
            elif command == "seed":
                d["holder"] = int(parts[5]); d["have"] |= 8
            elif command == "association":
                d["own"], d["other"] = int(parts[4]), int(parts[6]); d["have"] |= 16
            elif command == "deadlock" and parts[3] == "backtrack":
                d["have"] |= 32
            else:
                raise ValueError("Unknown draw directive")
    records = []
    manifest = []
    for comp in wanted:
        found = [(key, d) for key, d in stages.items() if key[0] == comp and d["plan"]]
        if len(found) != 1:
            raise ValueError("Expected one league-phase plan per cup")
        (comp, stage), d = found[0]
        days = 6 if comp == 99000001 else 8
        if sorted(d["plan"]) != list(range(days)) or d["have"] != 63:
            raise ValueError("Incomplete league phase")
        matrix = [0] * 1024
        for row, cells in d["plan"].items():
            if len(cells) != 36:
                raise ValueError("Expected36 slots")
            matrix[row * 64:row * 64 + 36] = cells
        fields = [d[k] for k in ("have", "groups", "pots", "block", "per_pot", "split", "home", "run",
                                 "first_w", "first", "last_w", "last", "holder", "own", "other")]
        record = struct.pack("<5i1024b15i", comp, stage, d["teams"], days, 36, *matrix, *fields)
        assert len(record) == 1104
        records.append(record)
        manifest.append({"CompetitionUid": comp, "ReferenceStage": stage, "Teams": 36,
                         "Matchdays": days, "LeagueFixtures": 18 * days})
    output.mkdir(parents=True, exist_ok=True)
    with (output / "draw-input.bin").open("xb") as f:
        f.write(struct.pack("<III", 0x55445257, 1104, 3) + b"".join(records))
    with (output / "draw-input.json").open("x", encoding="utf-8") as f:
        json.dump({"Source": str(source), "Sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                   "Records": manifest, "Entrants": "SYNTHETIC_IN_NATIVE_CHECK_RUNNER_NOT_REAL_UEFA_ENTRANTS"}, f, indent=2)
    # Bind the DLL to precisely the fixture matrix also used by the private
    # resource compiler. Only entrant-to-slot assignments change each season.
    rows = [struct.unpack_from("<1024b", record, 20) for record in records]
    header = "#pragma once\nstatic const signed char fm08_uefa_phase_plan_cells[3][1024] = {\n"
    header += ",\n".join("{" + ",".join(map(str, row)) + "}" for row in rows) + "\n};\n"
    # Complete pointer-free solver records for game-thread annual activation;
    # do not reconstruct a second set of draw-rule constants by hand.
    templates = []
    for record, cells in zip(records, rows):
        prefix = list(struct.unpack_from("<5i", record))
        prefix[1] = 0  # reserved modern native league-phase index
        tail = struct.unpack_from("<15i", record, 1044)
        templates.append("{" + ",".join(map(str, prefix)) + ",{"
                         + ",".join(map(str, cells)) + "}," + ",".join(map(str, tail)) + "}")
    header += "static const complg_draw_t fm08_uefa_phase_draw_templates[3] = {\n"
    header += ",\n".join(templates) + "\n};\n"
    (output / "Fm08UefaPhasePlans.h").write_text(header, encoding="ascii")
    if len(sys.argv) > 3:
        game=Path(sys.argv[3]);image=game.read_bytes()
        expected="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d"
        if hashlib.sha256(image).hexdigest()!=expected:
            raise ValueError("RNG fixture requires the pinned FM08 source EXE")
        pe=struct.unpack_from("<I",image,0x3c)[0];optional=pe+24
        base=struct.unpack_from("<I",image,optional+28)[0]
        table=optional+struct.unpack_from("<H",image,pe+20)[0]
        sections=struct.unpack_from("<H",image,pe+6)[0]
        pieces=[];proof=[]
        for va,size in [(0xf56630,0x220),(0xf569b0,0x50),(0x112fd70,0x60)]:
            for index in range(sections):
                _,rva,rawsize,raw=struct.unpack_from("<IIII",image,table+index*40+8)
                if rva<=va-base and va-base+size<=rva+rawsize:
                    offset=raw+va-base-rva;break
            else:raise ValueError("Unbacked source RNG slice")
            code=image[offset:offset+size];pieces.append(struct.pack("<II",va,size)+code)
            proof.append({"Va":hex(va),"Size":size,"Offset":offset,"Sha256":hashlib.sha256(code).hexdigest()})
        with (output/"rng-engine-input.bin").open("xb") as file:
            file.write(struct.pack("<IIII",0x524e4746,1,3,0)+b"".join(pieces))
        with (output/"rng-engine-input.json").open("x",encoding="utf-8") as file:
            json.dump({"Source":str(game),"Sha256":expected,"Scope":"SHIPPED_CODE_COPY_IN_OWNED_X86_TEST_ONLY_NO_LIVE_RNG_CALL", "Pieces":proof},file,indent=2)
    print("Prepared3 league-phase records")


if __name__ == "__main__":
    main()
