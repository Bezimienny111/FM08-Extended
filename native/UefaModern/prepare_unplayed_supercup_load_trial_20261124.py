"""Prepare a pinned existing-save trial; never starts, stops or changes FM."""
from pathlib import Path
from datetime import datetime
import argparse
import hashlib
import json
import shutil

ROOT = Path(r'J:\FM08dev')
UI = ROOT / 'FmLauncher/data/research/UEFA_UI_20261124'
F = ROOT / 'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
OLD = ROOT / 'UEFA_Private_20261124_165136282959'
BUILD = ROOT / 'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-171229889'
CTRL = ROOT / 'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/private-controller-20261124-162450798'
SOURCE = UI / 'supercup-source-owned-20261124-1712300100728/RESULT.json'
BIND = UI / 'supercup-source-owned-20261124-1714095430789/RESULT.json'
STAGE = F / 'stage-dispatch-owned-20261124-1714077083987/RESULT.json'

def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))

def sha(p):
    with p.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

def write(p, value):
    p.write_bytes(json.dumps(value, indent=2).encode('utf-8'))

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--auth', type=Path, required=True)
    parser.add_argument('--managed', type=Path, required=True)
    parser.add_argument('--static', type=Path, required=True)
    args = parser.parse_args()
    build, ctrl, source, bind, stage, auth, managed, static = map(read, (
        BUILD / 'RESULT.json', CTRL / 'BUILD.json', SOURCE, BIND, STAGE,
        args.auth, args.managed, args.static))
    assert build['Status'] == 'PASS'
    assert source['Result']['Checks'] == 45
    assert bind['Status'] == 'PASS_OWNED_SCOPED_BINDING_NOT_FM'
    assert int(stage['StageChecks']) == 83 and int(stage['ScopeChecks']) == 1150
    assert static['InstallerSites'] == 53 and static['Entire53ArraysPreserved']
    assert sha(BUILD / 'Fm08UefaDraw.dll') == '4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f'
    assert sha(BUILD / 'Fm08UefaDraw.map') == '08eb103b2456f13bfbbb1d3053ad1ee8749e7a1e70d6b0c4708a591c219f719b'
    for path, digest in build['Sources'].items():
        assert sha(Path(path)) == digest, path
    for row in ctrl['Sources']:
        assert sha(Path(row['Path'])).lower() == row['Sha256'].lower(), row['Path']
    for path, digest in bind['Hashes'].items():
        assert sha(Path(path)) == digest, path
    assert auth['Status'] == 'AUTHENTICATED_MODERN_SAVE_FINANCE_QUALIFIERS_CARDS_EXACT_TO_PASSIVE_CAPTURE'
    assert Path(auth['Save']).name == 'UEFA_X49_JUNE_D.fm'
    assert sha(Path(auth['Save'])) == auth['SaveSha256']
    assert auth['NativeSaveDate'] == ((2007 << 16) | 242)
    receipts = sum(row['Credits'] for row in auth['FinancialYears'])
    assert receipts == 790 and managed['Checks'] == 14 and managed['NativeReceipts'] == receipts
    old = read(OLD / 'private-deployment.json')
    inventory = read(OLD / 'DATABASE_INPUT.json')
    assert sha(OLD / 'DATABASE_INPUT.json') == old['DatabaseSourceSha256'] == old['DatabaseInput']['Sha256']
    for row in inventory:
        assert sha(Path(old['DatabaseInput']['Path']) / row['Path']) == row['Sha256']
    out = ROOT / ('UEFA_Private_' + datetime.now().strftime('%Y%m%d_%H%M%S%f'))
    out.mkdir()
    for name in ('UefaPrivate.dll', 'UefaPrivate.runtimeconfig.json'):
        shutil.copyfile(CTRL / name, out / name)
    shutil.copyfile(OLD / 'DATABASE_INPUT.json', out / 'DATABASE_INPUT.json')
    previous_proof = Path(old['ModernMoney']['RuntimeProof']['Path'])
    proof = read(previous_proof)
    proof.update(NativeDllSha256=sha(BUILD / 'Fm08UefaDraw.dll'), ControllerSha256=sha(out / 'UefaPrivate.dll'),
        NativeBuild=str(BUILD), ControllerBuild=str(CTRL), ControllerSources=ctrl['Sources'],
        NativeSourcePins=build['Sources'], NativeDispatchEvidence=str(STAGE),
        ManagedMoneySaveLoadEvidence=str(args.managed), PreviousProofPreserved=str(previous_proof))
    scope = {
        'Status': 'SOURCE_OWNED_READY_NOT_FM', 'Source45': str(SOURCE), 'Binding35': str(BIND),
        'Static53': str(args.static), 'ProtectedSaveAuth': str(args.auth),
        'ActualSource': 'Canonical same-year CL/EL/Conference native histories after phase rollover; same-year Conference discriminates actual completed season from initial historical input',
        'Guards': 'All three history identities/years and canonical TEAMs; CL winner equals frozen holder. Missing/conflicting actual records refuse. First-season reviewed source remains separate.',
        'Preservation': 'Correct existing pair and fixture remain unchanged. No reset, RNG, payout or history edit from source read. Played-current guard retained.',
        'Runtime': 'PENDING existing unplayed JUNE_D load; owned callbacks do not establish native history-reader runtime'
    }
    proof['SuperCup'] = scope
    proof['EvidenceLimit'] = 'New unplayed native history source is source/owned only. Existing played C runtime and UI history acceptance retained separately.'
    write(out / 'runtime-binding-proof.json', proof)
    old['Module'] = {'Path': str(BUILD / 'Fm08UefaDraw.dll'), 'Sha256': sha(BUILD / 'Fm08UefaDraw.dll')}
    old['ModernMoney']['RuntimeProof'] = {'Path': str(out / 'runtime-binding-proof.json'), 'Sha256': sha(out / 'runtime-binding-proof.json')}
    old['ProtectedReturnCheckpoint'] = old['ProtectedOldCheckpoint']
    old['ProtectedOldCheckpoint'] = {'Path': auth['Save'], 'Sha256': auth['SaveSha256']}
    old['SuperCup'] = scope
    old['UnplayedSuperCupHistorySource'] = scope
    old['PlayedSuperCupLoadGuard']['Runtime'] = str(F / 'annual-progress-retry-20261124-165611-512220/EXACT_C_LOAD_PLAYED_SC_FIX_ACCEPTED.json')
    old['TrialScope'] = 'Load existing UEFA_X49_JUNE_D.fm and pause only: preserve correct unplayed SC pair, one fixture, all790 receipts, qualifier/card bytes. No new career/editor/holiday until readback.'
    write(out / 'private-deployment.json', old)
    pins = []
    def inspect(value):
        if isinstance(value, dict):
            if isinstance(value.get('Path'), str) and isinstance(value.get('Sha256'), str):
                path = Path(value['Path'])
                if path.is_file():
                    assert sha(path) == value['Sha256'], str(path)
                    pins.append(str(path))
            for item in value.values():
                inspect(item)
        elif isinstance(value, list):
            for item in value:
                inspect(item)
    inspect(old)
    write(out / 'PREFLIGHT.json', {'Status': 'PASS_COMBINED_SOURCE_OWNED_NOT_FM', 'Files': len(pins),
        'DatabaseFiles': len(inventory), 'NativeBuild': str(BUILD), 'ControllerBuild': str(CTRL),
        'Static53': str(args.static), 'Stage': str(STAGE), 'Source45': str(SOURCE),
        'ManagedSaveLoad': str(args.managed), 'ProtectedSaveAuth': str(args.auth)})
    write(out / 'READY.json', {'Status': 'READY_NOT_STARTED_USER_CLOSE_REQUIRED',
        'ControllerSHA256': sha(out / 'UefaPrivate.dll'), 'NativeSHA256': sha(BUILD / 'Fm08UefaDraw.dll'),
        'ProtectedSave': auth['Save'], 'NativeReceipts': receipts, 'NewCareerRequired': False,
        'EditorRequired': False, 'FreshRuntime': 'PENDING', 'PreviousGameUntouched': True})
    print(out)

if __name__ == '__main__':
    main()
