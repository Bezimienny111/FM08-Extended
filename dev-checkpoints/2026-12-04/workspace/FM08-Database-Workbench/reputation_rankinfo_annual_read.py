"""Passive real annual publication: four authentic books, native graph, old credit continuity."""
import argparse
import json
import re
import struct
import subprocess
import sys
import zlib
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import binding, load


def capture(package, output, pid):
    package, output = Path(package).resolve(), Path(output).resolve()
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    d, native, module, build, symbols, _ = binding(package)
    before_path = wb.HERE / 'runs/reputation-rankinfo-reload-a-fresh-20261203-a/native/RESULT.json'
    before = load(before_path)
    assert before['Pid'] == pid
    b = wb.HERE / 'runs/reputation-rankinfo-save-b-20261203-a'
    b_summary = load(b / 'SUMMARY.json')
    assert b_summary['TotalCredits'] == 1506
    b_frame = b / 'decoded/section-6.bin'
    old_graphs = wb.HERE / 'runs/reputation-rankinfo-j-history-20261203-a/qualifying-book.bin'
    old_native = wb.HERE / 'runs/reputation-historical-counts-20261202-b'
    oracle = old_native / 'ReadHistoricalRankCounts.exe'
    original_j = load(wb.HERE / 'runs/reputation-rankinfo-j-history-20261203-a/RESULT.json')
    assert wb.digest(oracle) == original_j['InputPins'][str(oracle)]
    receipt = load(old_native / 'RESULT.json')
    for path in [wb.ROOT / 'FmLauncher/native/ClubReputationObserver/AnnualRankInfo' / name for name in
                 ('ReputationRankInfoCounts.c', 'ReputationRankInfoCounts.h', 'ReadHistoricalRankCounts.c')]:
        assert wb.digest(path) == receipt['InputPins'][str(path)]
    for name in ('Fm08UefaQualifying.c', 'Fm08UefaQualifying.h'):
        path = wb.ROOT / 'FmLauncher/native/UefaModern' / name
        assert wb.digest(path) == receipt['InputPins'][str(path)]
    mapping = (build.parent / 'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    def rva(name):
        match = re.findall(r'^\s*\S+\s+' + re.escape(name) + r'\s+([0-9A-Fa-f]+)\s+Fm08UefaRuntime.obj\s*$', mapping, re.M)
        assert len(match) == 1, name
        return int(match[0], 16) - 0x10000000
    offsets = {name: rva(name) for name in ('_qualifying', '_status', '_phase_season')}
    layout_path = wb.HERE / 'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json'
    layout = load(layout_path)['OwnerLayout']
    old_finance = b_frame.read_bytes()[layout['world_finance']:]
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    reader = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
    try:
        assert reader.u32(DATE) == 131727544, 'Paused 4July2010 required'
        ca = reader.exports['fm08_reputation_rankinfo_control']
        ch = reader.read(ca, 64)
        h = struct.unpack('<16I', ch)
        assert h[:4] == (1, 7815260, 2, 1) and h[4] == before['CountHeader'][4] + 1 and h[5] == 1
        assert h[6:8] == tuple(before['CountHeader'][6:8]) and h[9] == 3 and h[10] == 32 + 4 * 25964
        assert h[12:] == (4, 2007, 2010, 0)
        aa = reader.exports['fm08_uefa_annual_boundary_control']
        ah = reader.read(aa, 64)
        annual = struct.unpack('<16I', ah)
        assert annual[:5] == (2, 140964, 1, 0, 2) and annual[13] == 3 and annual[14] in (1, 2) and not annual[15]
        assert annual[5] == h[8] and annual[6] == h[6] and annual[10] == h[7]
        assert annual[7] == b_summary['NativeWatermark'] and annual[8:10] == (2009, 2010)
        packet = reader.read(ca + 64, h[10])
        assert struct.unpack_from('<8I', packet) == (0x4B424B52, 1, len(packet), h[6], h[7], 4, 2007, 2010)
        assert packet[32:32 + 3 * 25964] == old_graphs.read_bytes()
        owner = reader.u32(reader.base + symbols['owner'])
        owner_raw = reader.read(owner, 48)
        o = struct.unpack('<10IQ', owner_raw)
        assert o[1] == 1 and o[2:4] == h[6:8] and o[4:7] == (0, 0, 0) and o[8] == 4
        assert o[10] == before['OwnerHeader'][10] + 1
        book = reader.read(owner + 48, 4 * 72)
        years = []
        for i in range(4):
            year = struct.unpack_from('<i', book, i * 72)[0]
            counts = list(struct.unpack_from('<33h', book, i * 72 + 4))
            assert year == 2007 + i
            matrix = [counts[k * 11:(k + 1) * 11] for k in range(3)]
            if i < 3: assert matrix == before['Years'][i]['Counts']
            years.append(dict(Season=year, Counts=matrix))
        qa = reader.base + offsets['_qualifying']
        graph = reader.read(qa, 25964)
        assert struct.unpack_from('<3I', graph) == (2, 25964, 2010)
        status_at = reader.base + offsets['_status']
        status_raw = reader.read(status_at, 76)
        status = struct.unpack('<19i', status_raw)
        assert status[0] == 1 and status[2] == 1 and status[6] == 0 and status[17] == 2 and status[18] == h[6]
        phase = reader.u32(reader.base + offsets['_phase_season'])
        assert phase == 2009, 'Next qualifying prepares before next league-phase activation'
        financial = reader.u32(reader.base + symbols['finance_owner'])
        assert financial and reader.u32(reader.base + symbols['finance_active']) == financial
        fh = reader.read(financial, layout['owner_pending'] + 4)
        assert struct.unpack_from('<I', fh, layout['owner_epoch'])[0] == h[6]
        assert struct.unpack_from('<i', fh, layout['owner_enabled'])[0] == 1 and not struct.unpack_from('<i', fh, layout['owner_pending'])[0]
        fp = struct.unpack_from('<I', fh, layout['owner_finance'])[0]
        finance = reader.large(fp, layout['finance_bytes'])
        assert finance == old_finance, 'Previous1506 credits or frozen financial archive changed'
        assert reader.read(ca, 64) == ch and reader.read(ca + 64, len(packet)) == packet and reader.read(aa, 64) == ah
        assert reader.u32(reader.base + symbols['owner']) == owner and reader.read(owner + 48, len(book)) == book
        after = struct.unpack('<10IQ', reader.read(owner, 48))
        assert after[:9] == o[:9] and after[10] == o[10]
        assert reader.read(qa, len(graph)) == graph and reader.read(status_at, 76) == status_raw
        assert reader.read(financial, len(fh)) == fh and reader.u32(DATE) == 131727544
    finally:
        reader.close()
    output.mkdir()
    (output / 'transport-book.bin').write_bytes(packet)
    (output / 'owner-book.bin').write_bytes(book)
    (output / 'current-qualifying.bin').write_bytes(graph)
    (output / 'finance2.bin.zlib').write_bytes(zlib.compress(finance))
    assert zlib.decompress((output / 'finance2.bin.zlib').read_bytes()) == finance
    checks = []
    for i, year in enumerate(years):
        path = output / ('staged-' + str(year['Season']) + '.bin')
        path.write_bytes(packet[32 + i * 25964:32 + (i + 1) * 25964])
        result = subprocess.run([str(oracle), str(path)], capture_output=True)
        (output / (str(year['Season']) + '-native.stdout')).write_bytes(result.stdout)
        (output / (str(year['Season']) + '-native.stderr')).write_bytes(result.stderr)
        assert result.returncode == 0
        parsed = json.loads(result.stdout)
        assert parsed == year
        checks.append(parsed)
    current = subprocess.run([str(oracle), str(output / 'current-qualifying.bin')], capture_output=True)
    (output / 'current-native.stdout').write_bytes(current.stdout)
    assert current.returncode == 0 and json.loads(current.stdout) == years[-1]
    pins = [Path(__file__), before_path, b / 'SUMMARY.json', b_frame, old_graphs, oracle,
        layout_path, module, build, build.parent / 'Fm08UefaDraw.map', package / 'uefa-deployment.json']
    result = dict(Status='PASS_ACTUAL_ANNUAL2010_FOUR_BOOKS132_ROWS_PRIOR99_EXACT_AND1506_CREDITS',
        Pid=pid, PackedDate=131727544, CountHeader=list(h), AnnualHeader=list(annual), OwnerHeader=list(o),
        Years=years, CountRows=132, OldCountRowsExact=99, NativeGraphsValidated=5,
        OldGraphsRawExact=3, CreditsUnchanged=1506, NewFinancialYearNotYetActivated=True,
        PriorPhaseSeason=phase, RuntimeStatus=list(status), Reads=reader.reads, ReadBytes=reader.bytes_read,
        InputPins={str(p): wb.digest(p) for p in pins}, GameWrites=0, EngineCalls=0,
        Limits=['Actual native/managed annual publication; complete matched saved-domain reconstruction next',
                'No UI current2010/archive2009 getter tracing, independent cash ledger or fresh-career proof'])
    wb.dump_new(output / 'RESULT.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'RuntimeStatus', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--output', required=True)
    p.add_argument('--pid', required=True, type=int)
    a = p.parse_args()
    capture(a.package, a.output, a.pid)
