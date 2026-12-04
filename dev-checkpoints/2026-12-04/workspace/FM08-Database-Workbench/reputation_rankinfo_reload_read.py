"""Bind a fresh-process A reload to its preserved save and unchanged first-load reader."""
import argparse
import json
import struct
import sys
from pathlib import Path
import workbench as wb
import reputation_rankinfo_live_read as first


def capture(package, output, pid):
    package, output = Path(package).resolve(), Path(output).resolve()
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    saved_root = wb.HERE / 'runs/reputation-rankinfo-save-a-20261203-c'
    preserved, summary = first.load(saved_root / 'PRESERVED.json'), first.load(saved_root / 'SUMMARY.json')
    prior_path = wb.HERE / 'runs/reputation-rankinfo-live-j-20261203-a/RESULT.json'
    prior = first.load(prior_path)
    assert summary['Status'] == 'PASS_NEW_COUNT_SAVE_MATCHED_DOMAIN_THREE_BOOKS_1290_CREDITS_AND_LIVE_CAPTURE'
    assert prior['InputPins'][str(Path(first.__file__).resolve())] == wb.digest(Path(first.__file__))
    assert pid != prior['Pid'], 'This derived reader requires an agreed fresh process, not a second load in the old process'
    for key, hashkey in [('Save', 'SaveSha256'), ('Companion', 'CompanionSha256'),
                         ('PreservedSave', 'SaveSha256'), ('PreservedCompanion', 'CompanionSha256')]:
        assert wb.digest(Path(preserved[key])) == preserved[hashkey]
    for i in range(1, 7):
        name = f'section-{i}' + ('.bin' if i == 6 else '.json')
        assert (saved_root / 'decoded' / name).read_bytes() == (wb.HERE / 'runs/reputation-diagnostic-save-j-20261202-readback-a/decoded' / name).read_bytes()
    d, native, module, _, _, _ = first.binding(package)
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    pins = {str(p): wb.digest(p) for p in (Path(__file__), Path(first.__file__), prior_path,
        saved_root / 'PRESERVED.json', saved_root / 'SUMMARY.json', Path(preserved['Save']), Path(preserved['Companion']))}

    def receipt():
        r = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
        try:
            at = r.exports['fm08_uefa_private_modern_load_control']
            raw = r.read(at, 64)
            h = struct.unpack('<16I', raw)
            assert h[:5] == (5, 8262444, 7, 1, 0) and h[13:] == (1, 2271, 1)
            assert 0 < h[12] < 1024
            path = r.read(at + 64, (h[12] + 1) * 2)
            assert path[-2:] == b'\0\0' and Path(path[:-2].decode('utf-16-le')).resolve() == Path(preserved['Save']).resolve()
            assert r.read(at, 64) == raw
            return dict(Header=list(h), Path=path[:-2].decode('utf-16-le'))
        finally:
            r.close()

    before = receipt()
    output.mkdir()
    first.capture(package, output / 'native', pid)
    after = receipt()
    assert before == after, 'Load identity changed during passive comparison'
    assert all(wb.digest(Path(p)) == digest for p, digest in pins.items())
    observed = first.load(output / 'native/RESULT.json')
    assert observed['CountRows'] == 99 and sum(x['Credits'] for x in observed['Credits']) == 1290
    result = dict(Status='PASS_EXACT_SAVE_A_FRESH_PROCESS_RELOAD_THREE_SEASONS_1290_CREDITS',
        Pid=pid, PreviousPid=prior['Pid'], Load=after, SaveSha256=preserved['SaveSha256'],
        CompanionSha256=preserved['CompanionSha256'], CountRows=99, Credits=1290,
        ExactOldReaderReused=True, FreshProcessGeneration=1, InputPins=pins,
        NativeEvidenceSha256=wb.digest(output / 'native/RESULT.json'), GameWrites=0, EngineCalls=0,
        Limits=['Fresh-process reload; same-process second-generation reload not claimed',
                'Annual progression, new-career admission and independent cash ledger remain separate'])
    wb.dump_new(output / 'RESULT.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'Limits')}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package', required=True)
    parser.add_argument('--output', required=True)
    parser.add_argument('--pid', required=True, type=int)
    a = parser.parse_args()
    capture(a.package, a.output, a.pid)
