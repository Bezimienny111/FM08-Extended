"""Passive complete 2010 qualifying/phase checkpoint with exact count and payment continuity."""
import argparse
from collections import Counter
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
    previous_path = wb.HERE / 'runs/reputation-rankinfo-reload-c-20261203-a/RESULT.json'
    before = load(previous_path)
    assert before['Pid'] == pid
    saved_root = wb.HERE / 'runs/reputation-rankinfo-save-c-20261203-c'
    saved = load(saved_root / 'SUMMARY.json')
    frame_path = saved_root / 'decoded/section-6.bin'
    old_finance = frame_path.read_bytes()[64404:]
    mapping = (build.parent / 'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    def rva(name):
        rows = re.findall(r'^\s*\S+\s+' + re.escape(name) + r'\s+([0-9A-Fa-f]+)\s+Fm08UefaRuntime.obj\s*$', mapping, re.M)
        assert len(rows) == 1, name
        return int(rows[0], 16) - 0x10000000
    runtime = {name: rva(name) for name in ('_status', '_qualifying', '_setup', '_phase_season', '_annual_phases_active')}
    layout_path = wb.HERE / 'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json'
    layout = load(layout_path)['OwnerLayout']
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE, native_class_bases
    reader = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
    proofs = []
    def held(at, count):
        raw = reader.read(at, count)
        proofs.append((at, raw))
        return raw
    try:
        assert reader.u32(DATE) == 131727606, 'Paused4September2010 required'
        ca = reader.exports['fm08_reputation_rankinfo_control']
        assert list(struct.unpack('<16I', held(ca, 64))) == before['CountHeader']
        owner = reader.u32(reader.base + symbols['owner'])
        oh = struct.unpack('<10IQ', reader.read(owner, 48))
        assert oh[1:4] == (1, before['LiveEpoch'], 152224) and oh[8] == 4
        book = held(owner + 48, 4 * 72)
        for i, row in enumerate(saved['Years']):
            assert struct.unpack_from('<i', book, i * 72)[0] == row['Season']
            assert list(struct.unpack_from('<33h', book, i * 72 + 4)) == sum(row['Counts'], [])
        status = struct.unpack('<19i', held(reader.base + runtime['_status'], 76))
        assert status[0] == 1 and status[2] == 1 and status[6] == 0 and status[11:14] == (0, 0, 0)
        assert status[17:] == (2, before['LiveEpoch']) and reader.u32(reader.base + runtime['_phase_season']) == 2010
        assert reader.u32(reader.base + runtime['_annual_phases_active']) == 1
        graph = held(reader.base + runtime['_qualifying'], 25964)
        q = struct.unpack_from('<27i', graph)
        assert q[:3] == (2, 25964, 2010) and q[24:26] == (0x7FFFF, 0x7FFFF)
        at = reader.exports['fm08_uefa_private_modern_capture']
        header_raw = held(at, 32)
        header = struct.unpack('<8I', header_raw)
        assert header[:3] == (5, 8235508, 0) and header[3] > 0 and header[4] == before['LiveEpoch'] and header[6:] == (1, 0)
        frame = reader.large(at + 32, 8227540)
        assert struct.unpack_from('<5I', frame) == (4, 8227540, header[4], header[5], 2010)
        assert frame[33380:33380 + 25964] == graph
        slots = list(struct.unpack_from('<108i', frame, 140))
        assert len(set(slots)) == 108 and all(uid > 0 for uid in slots)
        calendar = held(at + 32 + 8227540, 7936)
        assert struct.unpack_from('<4i', calendar) == (1, 7936, 2010, 396)
        fixtures = [struct.unpack_from('<5I', calendar, 16 + i * 20) for i in range(396)]
        assert len(set(fixtures)) == 396 and all(row[1] == 2010 for row in fixtures)
        cups = (1301394, 1301396, 99000001)
        for ci, uid in enumerate(cups):
            field = slots[ci * 36:(ci + 1) * 36]
            games = [row for row in fixtures if row[0] == uid]
            appearances, homes = Counter(), Counter()
            assert len(games) == (108 if ci == 2 else 144)
            assert len({tuple(sorted(row[2:4])) for row in games}) == len(games)
            for _, _, home, away, packed in games:
                assert home in field and away in field and home != away
                assert packed >> 16 in (2010, 2011) and packed & 0xFFFF < 366
                appearances.update((home, away));homes.update((home,))
            assert all(appearances[t] == (6 if ci == 2 else 8) and homes[t] == (3 if ci == 2 else 4) for t in field)
        setup = struct.unpack('<7I', held(reader.base + runtime['_setup'], 28))
        assert setup[0] == 1
        phase_rows = []
        for ci, cp in enumerate((setup[3], setup[4], setup[6])):
            comp = held(cp, 0xDC)
            assert struct.unpack_from('<I', comp)[0] == 0x015F6D4C and struct.unpack_from('<i', comp, 0x14)[0] == cups[ci]
            assert struct.unpack_from('<H', comp, 0xD8)[0] == 2010 and 0 < comp[0xD4] <= 13
            array = struct.unpack_from('<I', comp, 0xD0)[0]
            stage_pointer = struct.unpack('<I', held(array, 4))[0]
            stage = held(stage_pointer, 0x40)
            assert stage[0x18] == 0 and stage[0x38] == 36 and struct.unpack_from('<I', stage, 0x30)[0] == cp
            assert '.?AVLEAGUE_STAGE@@' in native_class_bases(reader, struct.unpack_from('<I', stage)[0])
            table = held(struct.unpack_from('<I', stage, 0x34)[0], 36 * 0x50)
            field = []
            for i in range(36):
                team = held(struct.unpack_from('<I', table, i * 0x50)[0], 0x74)
                assert struct.unpack_from('<i', team, 0x3C)[0] == 0
                field.append(struct.unpack_from('<i', team, 0x14)[0])
            assert len(set(field)) == 36 and set(field) == set(slots[ci * 36:(ci + 1) * 36])
            phase_rows.append(dict(Cup=cups[ci], Uids=field))
        financial = reader.u32(reader.base + symbols['finance_owner'])
        assert financial and reader.u32(reader.base + symbols['finance_active']) == financial
        fh = held(financial, layout['owner_pending'] + 4)
        assert struct.unpack_from('<I', fh, layout['owner_epoch'])[0] == before['LiveEpoch']
        assert struct.unpack_from('<i', fh, layout['owner_enabled'])[0] == 1 and not struct.unpack_from('<i', fh, layout['owner_pending'])[0]
        finance_pointer = struct.unpack_from('<I', fh, layout['owner_finance'])[0]
        finance = reader.large(finance_pointer, 8163136)
        assert struct.unpack_from('<3I', finance) == (2, 8163136, 4) and frame[64404:] == finance
        assert finance[16:16 + 3 * 27120] == old_finance[16:16 + 3 * 27120]
        years = []
        for i in range(4):
            start = 16 + i * 27120
            year, flags, events, initial = struct.unpack_from('<4I', finance, start)
            rows = [struct.unpack_from('<8i', finance, start + 368 + j * 32) for j in range(836)]
            paid = [row for row in rows if row[7]]
            assert year == 2007 + i and len(paid) == len({row[:4] for row in paid})
            if i == 3:
                assert flags == 127 and len(paid) == 286
                assert Counter(r[3] for r in paid) == {1: 108, 4: 178}
                assert all(row[7] == 0 for row in rows if row[3] == 2)
                assert [rows[512 + j][0] for j in range(108)] == slots
            years.append(dict(Season=year, FrozenGroups=flags, Events=events, Initial=initial, Credits=len(paid)))
        assert sum(y['Credits'] for y in years) == 1792
        for ptr, raw in proofs: assert reader.read(ptr, len(raw)) == raw
        assert reader.read(owner + 48, len(book)) == book and reader.large(finance_pointer, len(finance)) == finance
        assert reader.read(at, 32) == header_raw and reader.u32(DATE) == 131727606
    finally:
        reader.close()
    output.mkdir()
    (output / 'native-world4.bin.zlib').write_bytes(zlib.compress(frame))
    assert zlib.decompress((output / 'native-world4.bin.zlib').read_bytes()) == frame
    (output / 'qualifying.bin').write_bytes(graph)
    (output / 'calendar.bin').write_bytes(calendar)
    oracle = wb.HERE / 'runs/reputation-q2-outcomes-20261202-b/Readback.exe'
    oracle_receipt = wb.HERE / 'runs/reputation-diagnostic-second-qualifiers-20261202-a/native/RESULT.json'
    assert wb.digest(oracle) == load(oracle_receipt)['InputPins'][str(oracle)]
    result = subprocess.run([str(oracle), str(output / 'qualifying.bin')], capture_output=True)
    (output / 'outcomes.stdout').write_bytes(result.stdout)
    (output / 'outcomes.stderr').write_bytes(result.stderr)
    assert result.returncode == 0
    outcomes = json.loads(result.stdout)
    assert outcomes['season'] == 2010 and len(outcomes['nodes']) == 19
    ties = sum(len(node['winners']) for node in outcomes['nodes'])
    assert ties == sum(sum(row['Counts'][ci][7:]) for row in saved['Years'] if row['Season'] == 2010 for ci in range(3))
    pins = [Path(__file__), previous_path, saved_root / 'SUMMARY.json', frame_path, layout_path,
        module, build, build.parent / 'Fm08UefaDraw.map', package / 'uefa-deployment.json', oracle, oracle_receipt]
    report = dict(Status='PASS_COMPLETE2010_QUALIFIERS_108_PHASE_CLUBS396_FIXTURES132_COUNTS1792_CREDITS',
        Pid=pid, PackedDate=131727606, Season=2010, QualifyingTies=ties, CompletedRounds=19,
        PhaseClubs=phase_rows, CalendarFixtures=396, CountRowsUnchanged=132,
        Years=years, Credits=1792, OldCreditsRawExact=1506, NewCredits=286, CurrentEntryCredits=108,
        CurrentQualificationCredits=178, TvQuotesFrozen=True, CurrentTvCredits=0,
        RuntimeStatus=list(status), CaptureHeader=list(header), Reads=reader.reads, ReadBytes=reader.bytes_read,
        InputPins={str(p): wb.digest(p) for p in pins}, GameWrites=0, EngineCalls=0,
        Limits=['Actual native state and returned-credit continuity; matched saved-domain financial replay still pending',
                'Calendar captured from native transport; not every calendar year independently rematerialized by this reader'])
    wb.dump_new(output / 'RESULT.json', report)
    print(json.dumps({k: v for k, v in report.items() if k not in ('InputPins', 'PhaseClubs', 'RuntimeStatus', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--output', required=True)
    p.add_argument('--pid', required=True, type=int)
    a = p.parse_args()
    capture(a.package, a.output, a.pid)
