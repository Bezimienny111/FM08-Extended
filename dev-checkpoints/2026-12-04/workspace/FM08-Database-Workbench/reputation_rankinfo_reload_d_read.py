"""Derive a pinned, fresh-process D readback without changing the historical C reader."""
import argparse
import json
import subprocess
import sys
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import load


def capture(package, output, pid):
    output = Path(output).resolve()
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    original = wb.HERE / 'reputation_rankinfo_reload_c_read.py'
    old_receipt = wb.HERE / 'runs/reputation-rankinfo-reload-c-20261203-a/RESULT.json'
    assert wb.digest(original) == load(old_receipt)['InputPins'][str(original)]
    code = original.read_text(encoding='utf-8-sig')
    def replace(before, after):
        nonlocal code
        assert code.count(before) == 1, before
        code = code.replace(before, after)
    replace('from pathlib import Path\nimport workbench as wb',
        'from pathlib import Path\nsys.path.insert(0,str(Path(__file__).resolve().parents[2]))\nimport workbench as wb')
    replace("'runs/reputation-rankinfo-save-c-20261203-c'", "'runs/reputation-rankinfo-save-d-20261203-a'")
    replace("'PASS_MATCHED_C_FOUR_YEARS132_COUNTS_ALL1506_CREDITS_EXACT'",
        "'PASS_MATCHED_D_208_TIES108_PHASE_CLUBS396_FIXTURES132_COUNTS1792_CREDITS'")
    replace("    assert pid == previous['Pid'] == annual['Pid']", "    assert pid != previous['Pid'] and previous['Pid'] == annual['Pid']")
    replace("l[3] == previous['LoadHeader'][3] + 1", 'l[3] == 1')
    replace("l[6] == annual['CountHeader'][6] + 1", 'l[6] == 2')
    replace("h[4] == annual['CountHeader'][4] + 1", 'h[4] == 1')
    replace("o[10] == annual['OwnerHeader'][10] + 1", 'o[10] == 1')
    replace("        for i, row in enumerate(summary['Years']):",
        "        count_rows = load(wb.HERE / 'runs/reputation-rankinfo-save-c-20261203-c/SUMMARY.json')['Years']\n        assert summary['Season'] == 2010 and summary['Credits'] == 1792\n        for i, row in enumerate(count_rows):")
    replace("'PASS_C_SAME_PROCESS_RELOAD_NEW_EPOCH_FOUR_YEARS132_COUNTS_1506_CREDITS'",
        "'PASS_D_FRESH_PROCESS_RELOAD_ACTIVE2010_FOUR_YEARS132_COUNTS_1792_CREDITS'")
    replace('CountRows=132, Credits=1506', 'CountRows=132, Credits=1792')
    replace("'Saved1506 receipts/quotes changed or duplicated'", "'Saved1792 receipts/quotes changed or duplicated'")
    replace("'Paused same-process native restore; current/archive UI and later phase activation remain separate'",
        "'Fresh-process active2010 restore; current/archive UI remains a separate user check'")
    replace('"""Passive same-process C reload: new generation/epoch, exact rebound image and four-year book."""',
        '"""Owned derived D fresh reload; exact preserved source and all original object/byte guards retained."""')
    output.mkdir()
    generated = output / 'read_reload_d.py'
    generated.write_text(code, encoding='utf-8')
    pins = {str(p): wb.digest(p) for p in (Path(__file__), original, old_receipt, generated,
        wb.HERE / 'runs/reputation-rankinfo-save-c-20261203-c/SUMMARY.json',
        wb.HERE / 'runs/reputation-rankinfo-save-d-20261203-a/SUMMARY.json')}
    wb.dump_new(output / 'PREFLIGHT.json', dict(Status='EXACT_HISTORICAL_C_READER_DERIVED_FOR_D_FRESH_FIRST_LOAD',
        ExpectedFreshLoadGeneration=1, ExpectedFreshEpoch=2, PreviousProcess=load(old_receipt)['Pid'],
        CurrentPid=pid, InputPins=pins, OriginalSourceChanged=False))
    p = subprocess.run([sys.executable, str(generated), '--package', str(Path(package).resolve()),
        '--output', str(output / 'native'), '--pid', str(pid)], capture_output=True)
    (output / 'stdout.log').write_bytes(p.stdout)
    (output / 'stderr.log').write_bytes(p.stderr)
    assert p.returncode == 0, 'Derived passive reader refused; retained exact stderr'
    r = load(output / 'native/RESULT.json')
    assert r['Status'] == 'PASS_D_FRESH_PROCESS_RELOAD_ACTIVE2010_FOUR_YEARS132_COUNTS_1792_CREDITS'
    assert r['Credits'] == 1792 and r['CountRows'] == 132 and r['LoadGeneration'] == 1 and r['LiveEpoch'] == 2
    assert all(wb.digest(Path(p)) == h for p, h in pins.items())
    result = dict(Status='PASS_EXACT_D_FRESH_ACTIVE_PHASE_RELOAD_132_COUNTS1792_CREDITS',
        Pid=pid, PackedDate=r['PackedDate'], LoadedPath=r['LoadedPath'],
        SourceEpoch=r['SourceEpoch'], LiveEpoch=r['LiveEpoch'], CountRows=132, Credits=1792,
        ReboundWords=r['ReboundWords'], RestoredImageExact=True, FinanceRawExact=True,
        OriginalCReaderUnchanged=True, InputPins=pins,
        NativeEvidenceSha256=wb.digest(output / 'native/RESULT.json'), GameWrites=0, EngineCalls=0,
        Limits=['Fresh-process reload, not same-process gen3/epoch4',
                'Current/archive UI, independent native calendar-year materialization and new-career initial admission remain separate'])
    wb.dump_new(output / 'RESULT.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--output', required=True)
    p.add_argument('--pid', required=True, type=int)
    a = p.parse_args()
    capture(a.package, a.output, a.pid)
