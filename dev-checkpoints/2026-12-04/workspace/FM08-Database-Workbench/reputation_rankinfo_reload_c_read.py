"""Passive same-process C reload: new generation/epoch, exact rebound image and four-year book."""
import argparse
import hashlib
import json
import struct
import sys
import zlib
from pathlib import Path
import workbench as wb
from reputation_rankinfo_live_read import binding, load


def capture(package, output, pid):
    package, output = Path(package).resolve(), Path(output).resolve()
    assert not output.exists() and (wb.HERE / 'runs').resolve() in output.parents
    d, native, module, build, symbols, branches = binding(package)
    saved_root = wb.HERE / 'runs/reputation-rankinfo-save-c-20261203-c'
    summary, saved = load(saved_root / 'SUMMARY.json'), load(saved_root / 'PRESERVED.json')
    assert summary['Status'] == 'PASS_MATCHED_C_FOUR_YEARS132_COUNTS_ALL1506_CREDITS_EXACT'
    assert all(wb.digest(Path(p)) == h for p, h in summary['InputPins'].items())
    previous_path = wb.HERE / 'runs/reputation-rankinfo-reload-a-fresh-20261203-a/native/RESULT.json'
    annual_path = wb.HERE / 'runs/reputation-rankinfo-annual2010-20261203-a/RESULT.json'
    previous, annual = load(previous_path), load(annual_path)
    assert pid == previous['Pid'] == annual['Pid']
    for key, hashkey in [('Save', 'SaveSha256'), ('Companion', 'CompanionSha256'),
                         ('PreservedSave', 'SaveSha256'), ('PreservedCompanion', 'CompanionSha256')]:
        assert wb.digest(Path(saved[key])) == saved[hashkey]
    controller_build = Path(d['AnnualRoundCounts']['ControllerBuild'])
    controller = load(controller_build)
    load_source = controller_build.parent / 'sources/UefaPrivateLoadMonitor.cs'
    assert wb.digest(controller_build.parent / 'FmLauncher.dll') == d['Helper']['Sha256'] == controller['CandidateSha256']
    assert wb.digest(load_source) == wb.digest(wb.ROOT / 'FmLauncher/src/FmLauncher/UefaPrivateLoadMonitor.cs')
    # Exact current production rebind, not a broad normalized snapshot comparison.
    text = load_source.read_text(encoding='utf-8-sig')
    assert 'BitConverter.GetBytes(U(24)).CopyTo(restore,8);' in text
    assert 'BitConverter.GetBytes(U(24)).CopyTo(restore,fullOffset+UefaNativeFullImage.PhaseOffset+80);' in text
    frame_path = saved_root / 'decoded/section-6.bin'
    book_path = saved_root / 'book.bin'
    frame, staged_book = frame_path.read_bytes(), book_path.read_bytes()
    assert len(frame) == 8227540 and len(staged_book) == 103888
    source_epoch = struct.unpack_from('<I', frame, 8)[0]
    layout_path = wb.HERE / 'runs/reputation-diagnostic-cold-d-20261202-a/RESULT.json'
    layout = load(layout_path)['OwnerLayout']
    sys.path.insert(0, str(wb.ROOT / 'FmLauncher/native/UefaModern'))
    from private_readonly_process import PrivateReadOnly
    from read_annual_inputs import DATE
    reader = PrivateReadOnly(pid, module, native['CandidateNativeSha256'])
    try:
        assert reader.u32(DATE) == summary['PackedDate']
        assert reader.u32(reader.exports['fm08_reputation_rankinfo_install_result']) == 1
        for at, offset in branches.items():
            code = reader.read(at, 5)
            assert code[0] == 0xE9 and at + 5 + struct.unpack_from('<i', code, 1)[0] == reader.base + offset
        la = reader.exports['fm08_uefa_private_modern_load_control']
        lh = reader.read(la, 64)
        l = struct.unpack('<16I', lh)
        assert l[:3] == (5, 8262444, 7) and l[3] == previous['LoadHeader'][3] + 1 and not l[4]
        assert l[6] == annual['CountHeader'][6] + 1 and l[7] == annual['CountHeader'][7] and l[8] == summary['PackedDate']
        assert l[13:] == (1, summary['NativeWatermark'], 1) and 0 < l[12] < 1024
        path_raw = reader.read(la + 64, (l[12] + 1) * 2)
        assert path_raw[-2:] == b'\0\0'
        loaded_path = path_raw[:-2].decode('utf-16-le')
        assert Path(loaded_path).resolve() == Path(saved['Save']).resolve()
        ca = reader.exports['fm08_reputation_rankinfo_control']
        ch = reader.read(ca, 64)
        h = struct.unpack('<16I', ch)
        assert h[:4] == (1, 7815260, 2, 1) and h[4] == annual['CountHeader'][4] + 1 and h[5] == 1
        assert h[6:9] == (l[6], l[7], l[3]) and h[9] == 1 and h[10] == len(staged_book) and h[11] == l[5]
        assert h[12:] == (4, 2007, 2010, 0)
        expected_frame, expected_book = bytearray(frame), bytearray(staged_book)
        for offset in (8, 32 + 24 + 80): struct.pack_into('<I', expected_frame, offset, l[6])
        struct.pack_into('<I', expected_book, 12, l[6])
        restored = reader.large(la + layout['load_restore'], len(frame))
        assert restored == expected_frame, 'Rebound native image differs outside exact two epoch words'
        assert reader.read(ca + 64, len(staged_book)) == expected_book
        owner = reader.u32(reader.base + symbols['owner'])
        owner_raw = reader.read(owner, 48)
        o = struct.unpack('<10IQ', owner_raw)
        assert o[1] == 1 and o[2:4] == (l[6], l[7]) and o[4:7] == (0, 0, 0) and o[8] == 4
        assert o[10] == annual['OwnerHeader'][10] + 1
        book = reader.read(owner + 48, 4 * 72)
        for i, row in enumerate(summary['Years']):
            assert struct.unpack_from('<i', book, i * 72)[0] == row['Season']
            assert list(struct.unpack_from('<33h', book, i * 72 + 4)) == sum(row['Counts'], [])
        financial = reader.u32(reader.base + symbols['finance_owner'])
        assert financial and reader.u32(reader.base + symbols['finance_active']) == financial
        fh = reader.read(financial, layout['owner_pending'] + 4)
        assert struct.unpack_from('<I', fh, layout['owner_epoch'])[0] == l[6]
        assert struct.unpack_from('<i', fh, layout['owner_enabled'])[0] == 1 and not struct.unpack_from('<i', fh, layout['owner_pending'])[0]
        fp = struct.unpack_from('<I', fh, layout['owner_finance'])[0]
        finance = reader.large(fp, layout['finance_bytes'])
        assert finance == frame[layout['world_finance']:], 'Saved1506 receipts/quotes changed or duplicated'
        assert reader.read(la, 64) == lh and reader.read(ca, 64) == ch
        assert reader.read(ca + 64, len(staged_book)) == expected_book
        assert reader.u32(reader.base + symbols['owner']) == owner and reader.read(owner + 48, len(book)) == book
        after = struct.unpack('<10IQ', reader.read(owner, 48))
        assert after[:9] == o[:9] and after[10] == o[10]
        assert reader.read(financial, len(fh)) == fh and reader.u32(DATE) == summary['PackedDate']
    finally:
        reader.close()
    output.mkdir()
    (output / 'restored-world4.bin.zlib').write_bytes(zlib.compress(restored))
    assert zlib.decompress((output / 'restored-world4.bin.zlib').read_bytes()) == restored
    (output / 'owner-book.bin').write_bytes(book)
    pins = [Path(__file__), Path(saved['Save']), Path(saved['Companion']), saved_root / 'PRESERVED.json',
        saved_root / 'SUMMARY.json', frame_path, book_path, previous_path, annual_path, controller_build,
        load_source, layout_path, module, build, package / 'uefa-deployment.json']
    result = dict(Status='PASS_C_SAME_PROCESS_RELOAD_NEW_EPOCH_FOUR_YEARS132_COUNTS_1506_CREDITS',
        Pid=pid, PackedDate=summary['PackedDate'], LoadedPath=loaded_path, SaveSha256=saved['SaveSha256'],
        CompanionSha256=saved['CompanionSha256'], LoadHeader=list(l), CountHeader=list(h), OwnerHeader=list(o),
        SourceEpoch=source_epoch, LiveEpoch=l[6], LoadGeneration=l[3], ReboundWords=[8, 136],
        RestoredImageExactAfterTwoWordRebind=True, RestoreSha256=hashlib.sha256(restored).hexdigest(),
        TransportBookExactAfterEpochRebind=True, CountRows=132, Credits=1506, FinanceRawExact=True,
        InputPins={str(p): wb.digest(p) for p in pins}, Reads=reader.reads, ReadBytes=reader.bytes_read,
        GameWrites=0, EngineCalls=0, Limits=['Paused same-process native restore; current/archive UI and later phase activation remain separate',
                'No independent bank-ledger replay, native individual-award history or fresh-career proof'])
    wb.dump_new(output / 'RESULT.json', result)
    print(json.dumps({k: v for k, v in result.items() if k not in ('InputPins', 'Limits')}))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', required=True)
    p.add_argument('--output', required=True)
    p.add_argument('--pid', required=True, type=int)
    a = p.parse_args()
    capture(a.package, a.output, a.pid)
