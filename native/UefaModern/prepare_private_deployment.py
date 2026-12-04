"""Physical private runtime copy. Creates files only; never touches source assets.

Schema1 keeps the historical internal fixed108 diagnostic. Schema2 requires
explicit complete-qualifier resources, source pins and initial titleholders;
it produces a private user-test package, never a public release.
"""
from __future__ import annotations
import argparse
import datetime as dt
import hashlib
import json
from pathlib import Path
import shutil


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def resource_financial_policy(resources, modern_proof=None):
    """Do not ship modern XML with the old CL/EL-only receipt implementation."""
    path = resources / "ANNUAL_POLICY.json"
    if not path.is_file():
        raise ValueError("Complete annual resource policy manifest required")
    policy = json.loads(path.read_text(encoding="utf-8-sig"))
    mode = policy.get("RequiredFinancialPolicy",1)
    if mode == 2 and modern_proof is not None:
        if modern_proof.get("Status") != "PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM":
            raise ValueError("Modern private runtime requires its matching compiled binding proof")
        return mode
    if mode != 1:
        raise ValueError("Modern financial policy2 runtime/receipts are not implemented yet; staging XML alone is not a deployable financial package")
    return mode


def validate_initial_season_bundle(first_draw_bytes, domestic_bytes):
    """New packages require BOTH approved dates; frozen copies keep old readers.

    This verifies source identity/mapping only, not engine pre-start simulation.
    Do not infer early-start support merely from a successfully prepared copy.
    """
    draw = json.loads(first_draw_bytes.decode("utf-8-sig"))
    domestic = json.loads(domestic_bytes.decode("utf-8-sig"))
    expected = {2006: "2025/26", 2007: "2026/27"}
    if draw.get("Schema") != 2 or domestic.get("Schema") != 1:
        raise ValueError("New multi-date package requires schema2 first-DRAW plus explicit domestic seasons; schema1 DRAW is frozen-companion compatibility only")

    def seasons(value, label):
        rows = value.get("Seasons")
        if not isinstance(rows, list) or len(rows) != 2 or not all(isinstance(r, dict) for r in rows):
            raise ValueError(label + " requires exactly native2006 and2007")
        keys = [r.get("NativeSeason") for r in rows]
        if any(type(k) is not int for k in keys) or set(keys) != set(expected):
            raise ValueError(label + " has missing, repeated or unapproved native seasons")
        return {r["NativeSeason"]: r for r in rows}

    draws, countries = seasons(draw, "First-DRAW"), seasons(domestic, "Initial domestic")
    coverage = {}
    for native, modern in expected.items():
        data = draws[native].get("Data")
        if not isinstance(data, dict) or data.get("Schema") != 1 or data.get("SourceSeason") != modern:
            raise ValueError("Missing/swapped first-DRAW for native" + str(native))
        source = countries[native]
        if source.get("CompetitionSeason") != modern:
            raise ValueError("Missing/swapped domestic source for native" + str(native))
        holders = source.get("Titleholders")
        if (not isinstance(holders, list) or len(holders) != 3
                or not all(isinstance(h, dict) for h in holders)
                or {h.get("CompetitionUid") for h in holders} != {1301394, 1301396, 99000001}
                or any(type(h.get("TeamUid")) is not int or h["TeamUid"] <= 0 for h in holders)
                or len({h["TeamUid"] for h in holders}) != 3):
            raise ValueError("Three sourced season-specific titleholders required for native" + str(native))
        # Use the emitted domestic source, not an older reviewed candidate list:
        # the latter omitted Malta and the EL titleholder in the January trial.
        draw_rows = data.get("Rows")
        domestic_rows = source.get("Countries")
        if not isinstance(draw_rows, list) or not isinstance(domestic_rows, list):
            raise ValueError("First-DRAW and compiled domestic candidate rows required")
        known = {r.get("TeamUid"): r.get("NationUid") for r in draw_rows if isinstance(r, dict)}
        required = {}
        for country in domestic_rows:
            if not isinstance(country, dict) or not isinstance(country.get("LeagueTable"), list):
                raise ValueError("Compiled initial domestic country/table required")
            for uid in country["LeagueTable"] + [country.get("MainCupWinner"), country.get("LeagueCupWinner")]:
                if uid is not None:
                    if type(uid) is not int or uid <= 0 or required.get(uid, country.get("NationUid")) != country.get("NationUid"):
                        raise ValueError("Invalid/ambiguous compiled initial candidate identity")
                    required[uid] = country.get("NationUid")
        missing = [uid for uid, nation in required.items() if known.get(uid) != nation]
        missing += [h["TeamUid"] for h in holders if h["TeamUid"] not in known]
        if missing:
            raise ValueError("First-DRAW missing/wrong-nation compiled candidates/titleholders for native"
                             + str(native) + ": " + ",".join(map(str, sorted(set(missing)))))
        coverage[str(native)] = len(set(required) | {h["TeamUid"] for h in holders})
    return {"Schema": 2, "NativeSeasonMappings": {str(k): v for k, v in expected.items()},
            "CompiledCandidateCoverage": coverage,
            "EarlierMatches": "ENGINE_SIMULATION_REQUIRED_NOT_PROVED_BY_SOURCE_PREFLIGHT"}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--workspace", type=Path, default=Path(r"J:\FM08dev"))
    parser.add_argument("--controller", type=Path, required=True)
    parser.add_argument("--native", type=Path, required=True)
    parser.add_argument("--database", type=Path, required=True)
    parser.add_argument("--resources", type=Path)
    parser.add_argument("--runtime-seed", type=Path)
    parser.add_argument("--annual-config", type=Path)
    parser.add_argument("--modern-money-config", type=Path)
    args = parser.parse_args()
    workspace = args.workspace.resolve()
    research = workspace / "FmLauncher/data/research/UEFA_MODERN_PORT_20261117"
    output = workspace / ("UEFA_Private_" + dt.datetime.now().strftime("%Y%m%d_%H%M%S%f"))
    if args.annual_config and (not args.resources or not args.runtime_seed):
        raise ValueError("Schema2 requires explicit qualifier resources and startup seed; never auto-use old fixed108 assets")
    resources = args.resources.resolve() if args.resources else Path((research / "ACTIVE_RESOURCES.txt").read_text(encoding="utf-8-sig").strip())
    modern_money = None
    modern_sources = []
    modern_proof = None
    if args.modern_money_config:
        if not args.annual_config:
            raise ValueError("Modern money requires complete first/annual qualification sources")
        modern_money = json.loads(args.modern_money_config.read_text(encoding="utf-8-sig"))
        if set(modern_money) != {"Rates", "Approval", "RuntimeProof"}:
            raise ValueError("Explicit pinned rates, approval and compiled runtime proof required")
        for key, item in modern_money.items():
            path = (args.modern_money_config.resolve().parent / item["Path"]).resolve()
            if not path.is_file() or path.is_symlink() or sha(path).lower() != item["Sha256"].lower():
                raise ValueError("Modern financial source missing, linked or changed: " + key)
            if key == "RuntimeProof":
                modern_proof = json.loads(path.read_text(encoding="utf-8-sig"))
            relative = Path("modern-money") / (key + path.suffix)
            modern_sources.append((path, relative))
            modern_money[key] = {"Path": str(relative), "Sha256": item["Sha256"]}
        if (modern_proof.get("Status") != "PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM"
                or modern_proof.get("NativeDllSha256", "").lower() != sha(args.native / "Fm08UefaDraw.dll")
                or modern_proof.get("ControllerSha256", "").lower() != sha(args.controller / "UefaPrivate.dll")
                or modern_proof.get("RatesSha256", "").lower() != modern_money["Rates"]["Sha256"].lower()
                or modern_proof.get("ApprovalSha256", "").lower() != modern_money["Approval"]["Sha256"].lower()
                or modern_proof.get("NativeDispatch") != "PASS"
                or modern_proof.get("ManagedMoneySaveLoad") != "PASS"):
            raise ValueError("Modern runtime proof does not bind this compiled native/controller/policy pair")
    if args.annual_config:
        financial_mode = resource_financial_policy(resources, modern_proof)
        if (financial_mode == 2) != (modern_money is not None):
            raise ValueError("Modern resources and modern money must be explicitly selected together")
    seed = args.runtime_seed.resolve() if args.runtime_seed else Path((research / "ACTIVE_RUNTIME_SEED.txt").read_text(encoding="utf-8-sig").strip())
    database = args.database.resolve()
    if database.parent != workspace / "Dane/db" or not database.name.startswith("TEST_X"):
        raise ValueError("Expected an explicit prepared TEST_X database")
    if args.annual_config and not database.name.endswith("EXT"):
        raise ValueError("Full UEFA qualifiers require the explicit EXT database, never the classic track")
    dbfiles = [{"Path": str(p.relative_to(database)), "Sha256": sha(p)} for p in sorted(database.rglob("*")) if p.is_file()]
    if not dbfiles:
        raise ValueError("Missing explicit prepared database")
    database_hash = hashlib.sha256(json.dumps(dbfiles, sort_keys=True).encode()).hexdigest()
    annual = None
    initial_bundle = None
    annual_sources = []
    if args.annual_config:
        annual = json.loads(args.annual_config.read_text(encoding="utf-8-sig"))
        if set(annual) != {"ReferenceData", "CountryRegistry", "FirstDraw", "InitialHolderTeams", "InitialDomesticResults"}:
            raise ValueError("Explicit annual policy/registry/draw/titleholder AND initial domestic source configuration required")
        if set(annual["InitialHolderTeams"]) != {"1301394", "1301396", "99000001"} or len(set(annual["InitialHolderTeams"].values())) != 3:
            raise ValueError("Three distinct approved titleholders required")
        for key in ("ReferenceData", "CountryRegistry", "FirstDraw", "InitialDomesticResults"):
            item = annual[key]
            path = (args.annual_config.resolve().parent / item["Path"]).resolve()
            if not path.is_file() or path.is_symlink() or sha(path).lower() != item["Sha256"].lower():
                raise ValueError("Annual source missing, linked or changed: " + key)
            relative = Path("annual-input") / (key + path.suffix)
            annual_sources.append((path, relative))
            annual[key] = {"Path": str(relative), "Sha256": item["Sha256"]}
        original_inputs = {relative.stem: path for path, relative in annual_sources}
        initial_bundle = validate_initial_season_bundle(
            original_inputs["FirstDraw"].read_bytes(), original_inputs["InitialDomesticResults"].read_bytes())
    override = Path("data/updates/update-802/data/comps.efa")
    if output.exists():
        raise ValueError("Refusing an existing private deployment")
    files = [(workspace / "fm.exe", Path("game/fm.exe"))]
    for name in ("dbghelp.dll", "msvcp71.dll", "msvcr71.dll", "unicows.dll"):
        files.append((workspace / name, Path("game") / name))
    for source in sorted((workspace / "data").rglob("*")):
        if source.is_file():
            relative = source.relative_to(workspace)
            files.append((resources / "comps.efa" if relative == override else source, Path("game") / relative))
    for name in ("UefaPrivate.dll", "UefaPrivate.runtimeconfig.json"):
        files.append((args.controller / name, Path(name)))
    files.append((args.native / "Fm08UefaDraw.dll", Path("Fm08UefaDraw.dll")))
    files.extend((seed / name, Path(name)) for name in ("runtime-seed.bin", "runtime-seed.json"))
    names = {1301394: "eur_champions_cup.xml", 1301396: "eur_europa_league.xml", 99000001: "eur_conference_league.xml"}
    files.extend((resources / name, Path(name)) for name in names.values())
    files.extend(annual_sources)
    files.extend(modern_sources)
    for source, _ in files:
        if not source.is_file() or source.is_symlink():
            raise ValueError(f"Missing or linked input: {source}")
    required = sum(source.stat().st_size for source, _ in files)
    if shutil.disk_usage(workspace).free < required + 1024**3:
        raise ValueError("Insufficient space for a physical private copy and 1 GiB reserve")
    output.mkdir()
    inventory = []
    for source, relative in files:
        destination = output / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        with source.open("rb") as incoming, destination.open("xb") as outgoing:
            shutil.copyfileobj(incoming, outgoing)
        digest = sha(source)
        if sha(destination) != digest:
            raise ValueError(f"Private copy readback mismatch: {relative}")
        inventory.append({"Source": str(source), "Path": str(relative), "Sha256": digest, "Bytes": destination.stat().st_size})
    def entry(relative):
        path = Path(relative)
        return {"Path": str(path), "Sha256": sha(output / path)}
    rules_payload = (b"FM08_UEFA_PRIVATE_FULLQUAL_WORLD4_POLICY2_V3\0" if modern_money else
                     b"FM08_UEFA_PRIVATE_FULLQUAL_WORLD3_V2\0" if annual else b"FM08_UEFA_PRIVATE_FIXED108_V1\0")
    rules_payload += (output / "runtime-seed.bin").read_bytes() + b"".join((output / name).read_bytes() for name in names.values())
    if annual:
        rules_payload += json.dumps(annual, sort_keys=True, separators=(",", ":")).encode("utf-8")
    if modern_money:
        rules_payload += json.dumps(modern_money, sort_keys=True, separators=(",", ":")).encode("utf-8")
    rules = hashlib.sha256(rules_payload).hexdigest()
    manifest = {"Schema": 3 if modern_money else 2 if annual else 1,
                "Status": "PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE" if modern_money else
                          "PRIVATE_FULL_QUALIFICATION_USER_TEST_PACKAGE" if annual else "INTERNAL_DIAGNOSTIC_NOT_USER_TEST_PACKAGE", "Database": database.name,
                "Game": entry("game/fm.exe"), "Module": entry("Fm08UefaDraw.dll"), "Seed": entry("runtime-seed.bin"),
                "SeedJson": entry("runtime-seed.json"), "Helper": {"Path": str(workspace / "Launcher_0.1.3_R23/FmLauncher.dll"),
                "Sha256": sha(workspace / "Launcher_0.1.3_R23/FmLauncher.dll")}, "Resources": entry(Path("game") / override),
                "Cups": {str(uid): entry(name) for uid, name in names.items()}, "RulesSha256": rules,
                "DatabaseSourceSha256": database_hash, "Journals": "journals", "Arguments": "--windowed"}
    if annual:
        manifest["Annual"] = annual
        manifest["InitialSeasonBundle"] = initial_bundle
    if modern_money:
        manifest["ModernMoney"] = modern_money
    for name, content in (("private-deployment.json", manifest), ("COPY_READBACK.json", inventory), ("DATABASE_INPUT.json", dbfiles)):
        with (output / name).open("x", encoding="utf-8") as stream:
            json.dump(content, stream, indent=2)
    with (output / "Start-Private.cmd").open("x", encoding="ascii") as stream:
        stream.write('@echo off\r\ncd /d "%~dp0"\r\ndotnet "%~dp0UefaPrivate.dll" "%~dp0private-deployment.json"\r\npause\r\n')
    print(json.dumps({"Output": str(output), "Files": len(inventory), "Bytes": required,
                      "Status": manifest["Status"], "SourceFilesModified": False}))


if __name__ == "__main__":
    main()
