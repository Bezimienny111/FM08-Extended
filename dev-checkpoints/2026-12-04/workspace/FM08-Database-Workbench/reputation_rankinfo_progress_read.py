"""Passive finals checkpoint: immutable yearly counts, completed cups, credit continuity."""
import argparse
from datetime import date
import json
import re
import struct
import sys
import zlib
from pathlib import Path
import pefile
import workbench as wb
from reputation_rankinfo_live_read import binding, load


def capture(package, output, pid, expected_date):
    package, output = Path(package).resolve(), Path(output).resolve()
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    d, native, module, build, symbols, _ = binding(package)
    previous_path = wb.HERE / 'runs/reputation-rankinfo-reload-a-fresh-20261203-a/native/RESULT.json'
    previous = load(previous_path)
    assert previous['Pid'] == pid
    mapping = (build.parent / 'Fm08UefaDraw.map').read_text(encoding='utf-8-sig')
    base = pefile.PE(str(module)).OPTIONAL_HEADER.ImageBase
    def rva(name):
        rows = re.findall(r'^\s*\S+\s+' + re.escape(name) + r'\s+([0-9a-fA-F]+)\s+Fm08UefaRuntime.obj\s*$', mapping, re.M)
        assert len(rows) == 1, name
        return int(rows[0], 16) - base
    runtime = {name: rva(name) for name in ('_status', '_knockout', '_phase_season')}
    when = date.fromisoformat(expected_date)
    packed = (when.year << 16) | (when - date(when.year, 1, 1)).days
    layout_path = wb.HERE / 'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json'
    layout = load(layout_path)['OwnerLayout']
    baseline_path = wb.HERE / 'runs/reputation-rankinfo-save-a-20261203-c/decoded/section-6.bin'
    old_finance = baseline_path.read_bytes()[layout['world_finance']:]
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    reader = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
    try:
        observed_date = reader.u32(DATE)
        assert observed_date == packed, ('Paused date differs', observed_date, packed)
        ca = reader.exports['fm08_reputation_rankinfo_control']
        ch = reader.read(ca, 64)
        assert list(struct.unpack('<16I', ch)) == previous['CountHeader']
        owner = reader.u32(reader.base + symbols['owner'])
        oh = reader.read(owner, 48)
        o = struct.unpack('<10IQ', oh)
        assert o[1] == 1 and o[2:4] == tuple(previous['CountHeader'][6:8]) and o[8] == 3
        book = reader.read(owner + 48, 3 * 72)
        for i, year in enumerate(previous['Years']):
            assert struct.unpack_from('<i', book, i * 72)[0] == year['Season']
            assert list(struct.unpack_from('<33h', book, i * 72 + 4)) == sum(year['Counts'], [])
        status_at = reader.base + runtime['_status']
        status_raw = reader.read(status_at, 76)
        status = struct.unpack('<19i', status_raw)
        assert status[0] == 1 and status[2] == 1 and status[6] == 0
        assert status[11:14] == (63, 63, 63) and status[17] == 2 and status[18] == o[2]
        season = reader.u32(reader.base + runtime['_phase_season'])
        assert season == 2009
        knockout_at = reader.base + runtime['_knockout']
        knockout = reader.read(knockout_at, 988 * 3)
        winners = []
        for cup, uid in enumerate((1301394, 1301396, 99000001)):
            completed = struct.unpack_from('<i', knockout, cup * 988 + 984)[0]
            winner = struct.unpack_from('<i', knockout, cup * 988 + 980)[0]
            assert completed == 23 and winner > 0
            winners.append(dict(Cup=uid, WinnerUid=winner, CompletedTies=completed))
        financial = reader.u32(reader.base + symbols['finance_owner'])
        assert financial and reader.u32(reader.base + symbols['finance_active']) == financial
        fh = reader.read(financial, layout['owner_pending'] + 4)
        assert struct.unpack_from('<I', fh, layout['owner_epoch'])[0] == o[2]
        assert struct.unpack_from('<i', fh, layout['owner_enabled'])[0] == 1 and not struct.unpack_from('<i', fh, layout['owner_pending'])[0]
        fp = struct.unpack_from('<I', fh, layout['owner_finance'])[0]
        finance = reader.large(fp, layout['finance_bytes'])
        assert struct.unpack_from('<3I', finance) == (2, 8163136, 3)
        assert finance[16:16 + 2 * 27120] == old_finance[16:16 + 2 * 27120]
        credits = []
        for i in range(3):
            at = 16 + i * 27120
            season, flags = struct.unpack_from('<2I', finance, at)
            assert season == 2007 + i and flags == 1023
            rows = [struct.unpack_from('<8i', finance, at + 368 + j * 32) for j in range(836)]
            paid = [row for row in rows if row[7]]
            assert len(paid) == len({row[:4] for row in paid})
            for j in range(836):
                old = struct.unpack_from('<8i', old_finance, at + 368 + j * 32)
                if old[7]: assert rows[j] == old, ('Earlier credit changed', season, j)
            assert all(row[7] == 1 for row in rows if row[4] == 1)
            credits.append(dict(Season=season, Credits=len(paid)))
        assert reader.read(ca, 64) == ch and reader.read(owner, 48) == oh
        assert reader.read(owner + 48, len(book)) == book and reader.read(status_at, 76) == status_raw
        assert reader.read(knockout_at, len(knockout)) == knockout
        assert reader.large(fp, len(finance)) == finance and reader.read(financial, len(fh)) == fh
        assert reader.u32(reader.base + symbols['finance_owner']) == financial and reader.u32(DATE) == packed
    finally:
        reader.close()
    output.mkdir()
    (output / 'finance2.bin.zlib').write_bytes(zlib.compress(finance))
    assert zlib.decompress((output / 'finance2.bin.zlib').read_bytes()) == finance
    (output / 'knockout.bin').write_bytes(knockout)
    (output / 'count-book.bin').write_bytes(book)
    result = dict(Status='PASS_ACTUAL_THREE_CUPS_COMPLETED_ALL99_COUNTS_UNCHANGED_PRIOR1290_CREDITS_EXACT',
        Pid=pid, PackedDate=packed, Season=2009, RuntimeStatus=list(status), Winners=winners,
        Credits=credits, TotalCredits=sum(x['Credits'] for x in credits), PriorCreditsExact=1290,
        NewCredits=sum(x['Credits'] for x in credits)-1290, CountRows=99,
        InputPins={str(p): wb.digest(p) for p in (Path(__file__), previous_path, layout_path, baseline_path,
            package / 'uefa-deployment.json', module, build, build.parent / 'Fm08UefaDraw.map')},
        Reads=reader.reads, ReadBytes=reader.bytes_read, GameWrites=0, EngineCalls=0,
        Limits=['Final runtime completion, immutable counts and credit archive continuity; not independent bank ledger or individual-award history',
                'Matched save, complete managed-domain/financial replay and rollover remain separate checks'])
    wb.dump_new(output / 'RESULT.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'RuntimeStatus', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--output', required=True)
    p.add_argument('--pid', required=True, type=int)
    p.add_argument('--expected-date', required=True)
    a = p.parse_args()
    capture(a.package, a.output, a.pid, a.expected_date)
