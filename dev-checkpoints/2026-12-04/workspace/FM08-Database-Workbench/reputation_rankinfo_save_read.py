"""Preserve a new count-candidate save; authenticate its graphs and live capture."""
import argparse
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path
import era_consumer as ec
import workbench as wb
from reputation_rankinfo_live_read import binding, load


def check(package, save, output, pid):
    package, save, output = map(lambda p: Path(p).resolve(), (package, save, output))
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    d, native, module, _, _, _ = binding(package)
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
    source = wb.HERE / 'runs/ucl-awards-audit-20261201-a/ReadSavedAwards.cs'
    reader = ec.build_check(source, output / 'reader', package / 'FmLauncher.dll')

    def run(args, name):
        p = subprocess.run(list(map(str, args)), capture_output=True)
        (output / (name + '.stdout')).write_bytes(p.stdout)
        (output / (name + '.stderr')).write_bytes(p.stderr)
        assert p.returncode == 0, 'Retained failed check: ' + name
        return json.loads(p.stdout)

    run([ec.DOTNET, reader, local, package / 'uefa-deployment.json', output / 'decoded'], 'readback')
    baseline = wb.HERE / 'runs/reputation-diagnostic-save-j-20261202-readback-a/decoded'
    current = output / 'decoded'
    awards, original = load(current / 'AWARDS.json'), load(baseline / 'AWARDS.json')
    assert awards['CareerId'] == original['CareerId'] and awards['World'] == original['World']
    # No time/events advanced: PublishNativeCheckpoint retains the identical revision.
    assert awards['Season'] == original['Season'] == 2009
    assert awards['Sequence'] == original['Sequence'] and awards['RevisionId'] == original['RevisionId']
    for i in range(1, 7):
        name = f'section-{i}' + ('.bin' if i == 6 else '.json')
        assert (current / name).read_bytes() == (baseline / name).read_bytes(), ('Unchanged checkpoint differs', i)
    assert awards['Years'] == original['Years'] and sum(y['Credits'] for y in awards['Years']) == 1290
    for i in range(2, 6):
        assert load(current / f'section-{i}.json') == load(baseline / f'section-{i}.json'), ('Domain changed', i)
    runs, old_runs = load(current / 'section-1.json')['Value'], load(baseline / 'section-1.json')['Value']
    assert runs['Stages'] == old_runs['Stages'] and runs['World'] == old_runs['World']
    assert runs['NativeCheckpoint']['NativeSaveDate'] == 131662070
    frame = (current / 'section-6.bin').read_bytes()
    old_frame = (baseline / 'section-6.bin').read_bytes()
    assert len(frame) == len(old_frame) == 8227540 and frame[64404:] == old_frame[64404:]
    managed = wb.HERE / 'runs/reputation-rankinfo-managed-plan-20261203-b/managed-reader'
    receipt = load(managed / 'build.json')
    assert receipt['controller_sha256'] == d['Helper']['Sha256']
    assert all(wb.digest(managed / name) == digest for name, digest in receipt['outputs'].items())
    book = output / 'book.bin'
    owned = run([ec.DOTNET, managed / 'FmLauncher.Tests.dll', local, package / 'uefa-deployment.json', book], 'book-check')
    assert owned['Checks'] == 21 and book.read_bytes()[32:] == (wb.HERE / 'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin').read_bytes()
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    r = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
    try:
        assert r.u32(DATE) == 131662070
        at = r.exports['fm08_uefa_private_modern_capture']
        raw = r.read(at, 32)
        h = struct.unpack('<8I', raw)
        assert h[:3] == (5, 8235508, 0) and h[3] > 0 and h[5] == awards['NativeWatermark'] and h[6:] == (1, 0)
        live_frame = r.large(at + 32, len(frame))
        assert r.read(at, 32) == raw and r.u32(DATE) == 131662070
    finally:
        r.close()
    live_path = output / 'live-world4.bin'
    with live_path.open('xb') as stream:
        stream.write(live_frame)
    compare_source = wb.HERE / 'runtime/Reputation/RankInfoSavedCaptureChecks.cs'
    compare = ec.build_check(compare_source, output / 'capture-reader', package / 'FmLauncher.dll')
    capture_check = run([ec.DOTNET, compare, local, package / 'uefa-deployment.json', live_path], 'capture-check')
    assert capture_check['Status'] == 'PASS_SAVED_LIVE_WORLD4_EXACT_EXCEPT_NARROW_DIAGNOSTICS'
    assert capture_check['Checks'] == 10 and capture_check['NegativeMutations'] == 7
    assert wb.digest(save) == wb.digest(local) == save_sha and wb.digest(companion) == wb.digest(local_companion) == companion_sha
    pins = [Path(__file__), source, package / 'uefa-deployment.json', package / 'FmLauncher.dll', module,
        reader, managed / 'build.json', baseline / 'AWARDS.json', baseline / 'section-6.bin',
        current / 'AWARDS.json', current / 'section-6.bin', book, compare_source, compare, live_path]
    result = dict(Status='PASS_NEW_COUNT_SAVE_MATCHED_DOMAIN_THREE_BOOKS_1290_CREDITS_AND_LIVE_CAPTURE',
        Save=str(save), SaveSha256=save_sha, CompanionSha256=companion_sha,
        Sequence=awards['Sequence'], NativeWatermark=awards['NativeWatermark'],
        CountRows=99, Years=3, Credits=1290, AllPaidEntriesExact=True,
        DomainSections2To5Exact=True, SportingStagesExact=True, LiveCaptureRawExact=capture_check['RawCaptureExact'],
        LiveSportingFinancialExactExceptNarrowDiagnostics=True, CaptureComparison=capture_check,
        CaptureHeader=list(h), Pid=pid, RemoteReads=r.reads, RemoteBytes=r.bytes_read,
        InputPins={str(p): wb.digest(p) for p in pins}, GameWrites=0, EngineCalls=0,
        Limits=['Does not prove native individual-award history or whole-club cash ledger',
            'New save reload and future annual publication remain separate actual FM tests'])
    wb.dump_new(output / 'SUMMARY.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'Limits')}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package', required=True)
    parser.add_argument('--save', required=True)
    parser.add_argument('--output', required=True)
    parser.add_argument('--pid', required=True, type=int)
    args = parser.parse_args()
    check(args.package, args.save, args.output, args.pid)
