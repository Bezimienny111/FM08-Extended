"""Preserve C and verify the actual saved four-year count book after annual publication."""
import argparse
import json
import shutil
import subprocess
import zlib
from pathlib import Path
import era_consumer as ec
import workbench as wb
from reputation_rankinfo_live_read import binding, load


def check(package, save, output):
    package, save, output = (Path(p).resolve() for p in (package, save, output))
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    d, native, module, _, _, _ = binding(package)
    annual_dir = wb.HERE / 'runs/reputation-rankinfo-annual2010-20261203-a'
    annual = load(annual_dir / 'RESULT.json')
    assert annual['CountRows'] == 132 and annual['CreditsUnchanged'] == 1506
    assert all(wb.digest(Path(p)) == h for p, h in annual['InputPins'].items())
    reader_dir = wb.HERE / 'runs/reputation-rankinfo-save-a-20261203-c/reader'
    receipt = load(reader_dir / 'build.json')
    assert receipt['controller_sha256'] == d['Helper']['Sha256']
    assert all(wb.digest(reader_dir / name) == digest for name, digest in receipt['outputs'].items())
    reader = reader_dir / 'FmLauncher.Tests.dll'
    save_sha = wb.digest(save)
    companion = save.parent / '.fm08-uefa' / (save_sha + '.uefa')
    companion_sha = wb.digest(companion)
    output.mkdir()
    preserved = output / 'preserved'
    (preserved / '.fm08-uefa').mkdir(parents=True)
    local, local_companion = preserved / save.name, preserved / '.fm08-uefa' / companion.name
    shutil.copyfile(save, local)
    shutil.copyfile(companion, local_companion)
    assert wb.digest(local) == save_sha and wb.digest(local_companion) == companion_sha
    wb.dump_new(output / 'PRESERVED.json', dict(Save=str(save), SaveSha256=save_sha,
        Companion=str(companion), CompanionSha256=companion_sha,
        PreservedSave=str(local), PreservedCompanion=str(local_companion)))
    def run(args, name):
        p = subprocess.run(list(map(str, args)), capture_output=True)
        (output / (name + '.stdout')).write_bytes(p.stdout)
        (output / (name + '.stderr')).write_bytes(p.stderr)
        assert p.returncode == 0, 'Retained failed check: ' + name
        return json.loads(p.stdout)
    run([ec.DOTNET, reader, local, package / 'uefa-deployment.json', output / 'decoded'], 'readback')
    decoded = output / 'decoded'
    before = wb.HERE / 'runs/reputation-rankinfo-save-b-20261203-a/decoded'
    awards, old = load(decoded / 'AWARDS.json'), load(before / 'AWARDS.json')
    assert awards['CareerId'] == old['CareerId'] and awards['World'] == old['World']
    assert awards['Season'] == 2009 and awards['Sequence'] > old['Sequence'] and awards['Years'] == old['Years']
    assert sum(y['Credits'] for y in awards['Years']) == 1506
    runs, old_runs = load(decoded / 'section-1.json')['Value'], load(before / 'section-1.json')['Value']
    assert runs['NativeCheckpoint']['NativeSaveDate'] == annual['PackedDate']
    # Annual coefficient closure materializes the already-played qualifying archive.
    key = lambda s: tuple(s['Key'][k] for k in ('CompetitionUid', 'Season', 'Stage'))
    prior_stages = {key(s): s for s in old_runs['Stages'] if s['Key']['Season'] <= 2009}
    retained_stages = {key(s): s for s in runs['Stages'] if s['Key']['Season'] <= 2009}
    assert all(retained_stages[k] == s for k, s in prior_stages.items())
    prior_seeding = load(before / 'section-4.json')['Value']
    qualifying = next(s for s in prior_seeding['QualifyingSeasons'] if s['Season'] == 2009)
    uids = (1301394, 1301396, 99000001)
    expected = {(uids[r['Key']['Cup']], 2009, r['NativeStage']): r for r in qualifying['Rounds']}
    added = retained_stages.keys() - prior_stages.keys()
    assert added == expected.keys() - prior_stages.keys()
    for k in added:
        assert retained_stages[k]['Progress'] == 3 and retained_stages[k]['Kind'] == 3
        # Pairs may retain route tokens; completed Results contain actual club UIDs.
        resolved = [uid for tie in sorted(expected[k]['Results'], key=lambda t: t['Tie'])
                    for uid in (tie['TeamA'], tie['TeamB'])]
        assert retained_stages[k]['EntrantUids'] == resolved
    assert awards['NativeWatermark'] >= old['NativeWatermark'] + 1
    frame = (decoded / 'section-6.bin').read_bytes()
    assert len(frame) == 8227540 and frame[64404:] == zlib.decompress((annual_dir / 'finance2.bin.zlib').read_bytes())
    source = wb.HERE / 'runtime/Reputation/ReadSavedRankInfoBook.cs'
    checker = ec.build_check(source, output / 'book-reader', package / 'FmLauncher.dll')
    image = output / 'book.bin'
    book_result = run([ec.DOTNET, checker, local, package / 'uefa-deployment.json', image], 'book-check')
    assert book_result['Status'] == 'PASS_ACTUAL_MATCHED_CONTROLLER_COMPLETE_RANKINFO_BOOK'
    assert (book_result['Bytes'], book_result['Years'], book_result['First'], book_result['Last']) == (103888, 4, 2007, 2010)
    book = image.read_bytes()
    assert book[32:32 + 3 * 25964] == (wb.HERE / 'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin').read_bytes()
    oracle = wb.HERE / 'runs/reputation-historical-counts-20261202-b/ReadHistoricalRankCounts.exe'
    assert wb.digest(oracle) == annual['InputPins'][str(oracle)]
    years = []
    for i, expected in enumerate(annual['Years']):
        path = output / ('qualifying-' + str(expected['Season']) + '.bin')
        path.write_bytes(book[32 + i * 25964:32 + (i + 1) * 25964])
        row = run([oracle, path], str(expected['Season']) + '-native')
        assert row == expected
        years.append(row)
    assert book[-25964:] == (annual_dir / 'current-qualifying.bin').read_bytes()
    assert wb.digest(save) == wb.digest(local) == save_sha and wb.digest(companion) == wb.digest(local_companion) == companion_sha
    pins = [Path(__file__), source, package / 'uefa-deployment.json', module, package / 'FmLauncher.dll',
        annual_dir / 'RESULT.json', annual_dir / 'finance2.bin.zlib', annual_dir / 'current-qualifying.bin',
        output / 'PRESERVED.json', decoded / 'AWARDS.json', decoded / 'section-6.bin', image, reader,
        reader_dir / 'build.json', checker, oracle, before / 'AWARDS.json']
    result = dict(Status='PASS_MATCHED_C_FOUR_YEARS132_COUNTS_ALL1506_CREDITS_EXACT',
        Save=str(save), SaveSha256=save_sha, CompanionSha256=companion_sha,
        PackedDate=annual['PackedDate'], Sequence=awards['Sequence'], NativeWatermark=awards['NativeWatermark'],
        PhaseSeason=awards['Season'], CountYears=4, LastCountYear=2010, Years=years,
        CountRows=132, OldCountRowsExact=99, NativeGraphsValidated=4, Credits=1506,
        AllPriorPaidEntriesExact=True, PriorStageRecordsExact=len(prior_stages),
        ClosedQualifyingArchiveRecordsAdded=len(added), FinanceRawExact=True, CurrentQualifyingRawExact=True,
        InputPins={str(p): wb.digest(p) for p in pins}, ProcessAccess=False, GameWrites=0, EngineCalls=0,
        Limits=['Saved and actual annual native evidence agree; new C load and current/archive UI remain separate tests',
                'No independent bank-ledger replay or native individual-player award-history inspection'])
    wb.dump_new(output / 'SUMMARY.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'Years', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--save', required=True)
    p.add_argument('--output', required=True)
    a = p.parse_args()
    check(a.package, a.save, a.output)
