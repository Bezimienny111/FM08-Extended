"""Preserve B and authenticate completed sporting/financial state with the exact controller."""
import argparse
import json
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path
import era_consumer as ec
import workbench as wb
from reputation_rankinfo_live_read import binding, load


def check(package, save, output, pid):
    package, save, output = (Path(p).resolve() for p in (package, save, output))
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    d, native, module, _, _, _ = binding(package)
    finals = wb.HERE / 'runs/reputation-rankinfo-finals-2010-20261203-a'
    observed = load(finals / 'RESULT.json')
    assert observed['Pid'] == pid and observed['TotalCredits'] == 1506
    assert all(wb.digest(Path(p)) == h for p, h in observed['InputPins'].items())
    tools = {}
    for key, relative in [('reader', 'reputation-rankinfo-save-a-20261203-c/reader'),
                          ('book', 'reputation-rankinfo-managed-plan-20261203-b/managed-reader'),
                          ('capture', 'reputation-rankinfo-save-a-20261203-c/capture-reader')]:
        folder = wb.HERE / 'runs' / relative
        receipt = load(folder / 'build.json')
        assert receipt['controller_sha256'] == d['Helper']['Sha256']
        assert all(wb.digest(folder / name) == digest for name, digest in receipt['outputs'].items())
        tools[key] = folder / 'FmLauncher.Tests.dll'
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
    run([ec.DOTNET, tools['reader'], local, package / 'uefa-deployment.json', output / 'decoded'], 'readback')
    decoded = output / 'decoded'
    old_dir = wb.HERE / 'runs/reputation-rankinfo-save-a-20261203-c/decoded'
    awards, old = load(decoded / 'AWARDS.json'), load(old_dir / 'AWARDS.json')
    assert awards['CareerId'] == old['CareerId'] and awards['World'] == old['World']
    assert awards['Season'] == 2009 and awards['Sequence'] > old['Sequence']
    assert [y['Credits'] for y in awards['Years']] == [501, 503, 502]
    assert awards['Years'][:2] == old['Years'][:2]
    for before, after in zip(old['Years'], awards['Years']):
        key = lambda a: tuple(a[k] for k in ('TeamUid', 'CompetitionUid', 'Stage', 'Kind'))
        paid = {key(a): a for a in after['Awards'] if a['Paid']}
        assert len(paid) == after['Credits']
        assert all(paid[key(a)] == a for a in before['Awards'] if a['Paid'])
    runs, old_runs = load(decoded / 'section-1.json')['Value'], load(old_dir / 'section-1.json')['Value']
    assert runs['NativeCheckpoint']['NativeSaveDate'] == observed['PackedDate']
    assert [s for s in runs['Stages'] if s['Key']['Season'] < 2009] == [s for s in old_runs['Stages'] if s['Key']['Season'] < 2009]
    stages = [s for s in runs['Stages'] if s['Key']['Season'] == 2009 and s['Key']['Stage'] <= 5]
    assert len(stages) == 18 and all(s['Progress'] == 3 for s in stages)
    frame = (decoded / 'section-6.bin').read_bytes()
    assert len(frame) == 8227540 and frame[64404:] == zlib.decompress((finals / 'finance2.bin.zlib').read_bytes())
    graph_book = output / 'book.bin'
    owned = run([ec.DOTNET, tools['book'], local, package / 'uefa-deployment.json', graph_book], 'book-check')
    assert owned['Checks'] == 21
    assert graph_book.read_bytes()[32:] == (wb.HERE / 'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin').read_bytes()
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    reader = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
    try:
        assert reader.u32(DATE) == observed['PackedDate']
        at = reader.exports['fm08_uefa_private_modern_capture']
        raw = reader.read(at, 32)
        header = struct.unpack('<8I', raw)
        assert header[:3] == (5, 8235508, 0) and header[3] > 0
        assert header[5] == awards['NativeWatermark'] and header[6:] == (1, 0)
        live = reader.large(at + 32, len(frame))
        assert reader.read(at, 32) == raw and reader.u32(DATE) == observed['PackedDate']
    finally:
        reader.close()
    with (output / 'live-world4.bin').open('xb') as stream: stream.write(live)
    compared = run([ec.DOTNET, tools['capture'], local, package / 'uefa-deployment.json', output / 'live-world4.bin'], 'capture-check')
    assert compared['Checks'] == 10 and compared['NegativeMutations'] == 7
    assert wb.digest(save) == wb.digest(local) == save_sha and wb.digest(companion) == wb.digest(local_companion) == companion_sha
    pins = [Path(__file__), package / 'uefa-deployment.json', module, package / 'FmLauncher.dll',
        finals / 'RESULT.json', finals / 'finance2.bin.zlib', output / 'PRESERVED.json',
        decoded / 'AWARDS.json', decoded / 'section-6.bin', graph_book, output / 'live-world4.bin', *tools.values()]
    result = dict(Status='PASS_MATCHED_B_COMPLETED18_STAGES_THREE_BOOKS_1506_CREDITS_PRIOR1290_EXACT',
        Save=str(save), SaveSha256=save_sha, CompanionSha256=companion_sha, Pid=pid,
        PackedDate=observed['PackedDate'], Sequence=awards['Sequence'], NativeWatermark=awards['NativeWatermark'],
        CompletedStages=18, CountRows=99, TotalCredits=1506, PriorCreditsExact=1290,
        LiveCaptureRawExact=compared['RawCaptureExact'], CaptureComparison=compared,
        InputPins={str(p): wb.digest(p) for p in pins}, GameWrites=0, EngineCalls=0,
        Limits=['Does not replay independent whole-club bank ledger or individual-player native award history',
                'Annual count append and fresh-career initial admission remain actual FM tests'])
    wb.dump_new(output / 'SUMMARY.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--save', required=True)
    p.add_argument('--output', required=True)
    p.add_argument('--pid', required=True, type=int)
    a = p.parse_args()
    check(a.package, a.save, a.output, a.pid)
