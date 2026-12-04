"""Preserve F before further play, then use the actual matched controller reader."""
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path
import workbench as wb

sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

load = lambda p: json.loads(p.read_text(encoding='utf-8-sig'))
run = wb.HERE / 'runs/reputation-diagnostic-save-f-20261202-a'
run.mkdir(exist_ok=False)
save = wb.ROOT / 'Dane/games/UEFA_REPUTATION_DIAG_F.fm'
sha = wb.digest(save)
companion = save.parent / '.fm08-uefa' / (sha + '.uefa')
ch = wb.digest(companion)
preserved = run / 'preserved'
(preserved / '.fm08-uefa').mkdir(parents=True)
local = preserved / save.name
lc = preserved / '.fm08-uefa' / companion.name
shutil.copyfile(save, local)
shutil.copyfile(companion, lc)
assert wb.digest(save) == wb.digest(local) == sha
assert wb.digest(companion) == wb.digest(lc) == ch
wb.dump_new(run / 'PRESERVED.json', dict(Save=str(save), SaveSha256=sha,
    Companion=str(companion), CompanionSha256=ch,
    PreservedSave=str(local), PreservedCompanion=str(lc), SourceUnchanged=True))

package = wb.ROOT / 'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-Diagnostics'
dp = package / 'uefa-deployment.json'
d = load(dp)
reader = wb.HERE / 'runs/ucl-awards-audit-20261201-a/reader/FmLauncher.Tests.dll'
p = subprocess.run(['dotnet', str(reader), str(local), str(dp), str(run / 'decoded')], capture_output=True)
(run / 'reader.stdout').write_bytes(p.stdout)
(run / 'reader.stderr').write_bytes(p.stderr)
assert p.returncode == 0, 'Actual matched reader refused; exact checkpoint and output preserved'
a = load(run / 'decoded/AWARDS.json')
book = load(run / 'decoded/section-1.json')['Value']
frame = (run / 'decoded/section-6.bin').read_bytes()
prior = wb.HERE / 'runs/reputation-diagnostic-save-e-20261202-a'
old = load(prior / 'decoded/AWARDS.json')
assert a['CareerId'] == old['CareerId'] == '7a3c321b-6e62-40b7-8af2-b59fee327711'
assert a['World'] == old['World'] and a['RulesSha256'].lower() == d['RulesSha256']
assert a['Season'] == 2008 and a['Sequence'] > old['Sequence']
assert book['NativeCheckpoint']['NativeSaveDate'] == 131596535
assert len(frame) == 8227540
assert len(a['Years']) == 2 and a['Years'][0] == old['Years'][0]
assert [y['Season'] for y in a['Years']] == [2007, 2008]
assert [y['Credits'] for y in a['Years']] == [501, 287]
for year in a['Years']:
    paid = [r for r in year['Awards'] if r['Paid']]
    assert len(paid) == year['Credits']
    assert len({tuple(r[k] for k in ('TeamUid', 'CompetitionUid', 'Stage', 'Kind')) for r in paid}) == len(paid)
observed = wb.HERE / 'runs/reputation-diagnostic-second-qualifiers-20261202-a'
proof = load(observed / 'SECOND_QUALIFIERS_PASS.json')
assert frame[64404:] == (observed / 'current-finance2.bin').read_bytes()
assert frame[33380:33380+25964] == (observed / 'native/qualifying.bin').read_bytes()
slots = struct.unpack_from('<108i', frame, 140)
assert len(set(slots)) == 108
for i, phase in enumerate(proof['PhaseClubs']):
    assert set(slots[i*36:i*36+36]) == set(phase['Uids'])
    stage = next(s for s in book['Stages'] if s['Key'] == dict(CompetitionUid=phase['Cup'], Season=2008, Stage=0))
    assert len(stage['EntrantUids']) == 36 and set(stage['EntrantUids']) == set(phase['Uids'])
qual = load(run / 'decoded/section-4.json')['Value']['QualifyingSeasons']
current = next(q for q in qual if q['Season'] == 2008)
assert len(current['Rounds']) == 19
assert sum(len(q['Results']) for q in current['Rounds']) == 212
oldqual = load(prior / 'decoded/section-4.json')['Value']['QualifyingSeasons']
assert next(q for q in qual if q['Season'] == 2007) == next(q for q in oldqual if q['Season'] == 2007)

rep_path = wb.HERE / 'runs/ucl-awards-deferral-resume-20261201-a/reputation-20261202T132832901766Z/RESULT.json'
rep = load(rep_path)
assert rep['Pid'] == 25464 and rep['PackedDate'] == 131596535
r = PrivateReadOnly(25464, package / d['Module']['Path'], d['Module']['Sha256'])
try:
    assert r.u32(DATE) == 131596535
    at = r.exports['fm08_uefa_private_modern_capture']
    raw = r.read(at, 32)
    h = struct.unpack('<8I', raw)
    assert h[:3] == (5, 8235508, 0) and h[3] > 0 and h[5] == a['NativeWatermark'] and h[6:] == (1, 0)
    assert r.large(at+32, len(frame)) == frame
    for row in proof['Targets']:
        # Reuse only identities already bound by this paused process's canonical read.
        current_row = next(v for v in rep['Rows'] if v['Uid'] == row['Uid'])
        tp = current_row['TeamPointer']
        assert r.u32(tp+0x14) == row['Uid'] and r.u32(tp+0x3C) == 0
        assert struct.unpack('<H', r.read(tp+0x70, 2))[0] == row['After']
    assert r.read(at, 32) == raw and r.u32(DATE) == 131596535
finally:
    r.close()
pins = [Path(__file__), dp, reader, run/'PRESERVED.json', run/'decoded/AWARDS.json',
        run/'decoded/section-1.json', run/'decoded/section-4.json', run/'decoded/section-6.bin',
        prior/'decoded/AWARDS.json', prior/'decoded/section-4.json',
        observed/'SECOND_QUALIFIERS_PASS.json', observed/'current-finance2.bin', observed/'native/qualifying.bin', rep_path]
result = dict(Status='PASS_F_MATCHED_788_CREDITS_212_TIES_108_PHASE_CLUBS_AND_FULL_NATIVE_FRAME',
    SaveSha256=sha, CompanionSha256=ch, CareerId=a['CareerId'], Season=2008,
    SaveDate=131596535, Sequence=a['Sequence'], NativeWatermark=a['NativeWatermark'],
    NativeCaptureHeader=list(h), NativeFrameExact=True, TotalCredits=788,
    Prior501CreditsExact=True, Prior2007QualifyingArchiveExact=True,
    Current212TiesRetained=True, All108PhaseClubsExact=True, All26CurrentReputationsExact=True,
    GameWrites=0, SourceDatabaseWrites=0, PackageChanges=0,
    InputPins={str(p): wb.digest(p) for p in pins},
    Limits=['Returned-credit archive is not an independent whole-club cash-ledger proof',
            'F native reputation persistence needs a later fresh-process reload',
            'Five annual root-count metadata differences remain; arithmetic candidate is not installed'])
wb.dump_new(run/'SUMMARY.json', result)
print(json.dumps({k:v for k,v in result.items() if k not in ('InputPins', 'Limits')}))
