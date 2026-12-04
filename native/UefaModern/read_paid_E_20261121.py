"""One bounded passive comparison of paid E against the loaded native owner."""
from pathlib import Path
from datetime import datetime
import base64
import hashlib
import json
import struct
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE, read_seeding, read_club_coefficient

root = Path(r'J:\FM08dev')
base = root / 'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
saved = base / 'modern-save-E-readback-20261121-154221-493495/result'
module = root / 'UEFA_Private_20261121_151945484291/Fm08UefaDraw.dll'
digest = 'f2ee2f7b554dadb34814d01650fba1c2d7221d6262bdf98a81b7a0ce37c6bef2'
r = PrivateReadOnly(17524, module, digest)
try:
    load_address = r.exports['fm08_uefa_private_modern_load_control']
    load = r.read(load_address, 64)
    header = struct.unpack('<16i', load)
    assert header[0:2] == (5, 8262444)
    assert header[2] == 7 and header[4] == 0 and header[11] == 2 and header[13:16] == (1, 335, 1)
    assert r.u32(DATE) == 131530995
    owner = r.u32(r.base + 0x156E430)
    finance_address = r.u32(owner + 132)
    finance = r.large(finance_address, 8163136)
    assert finance == (saved / 'finance.bin').read_bytes(), 'Loaded native Finance2 differs from authenticated E'
    q = r.read(r.base + 0x15446A0, 25964)
    assert q == (saved / 'qualifying.bin').read_bytes(), 'Loaded qualifiers differ from E'
    facts = json.loads((saved / 'modern-facts.json').read_text(encoding='utf-8-sig'))
    expected = {}
    for capture in facts['Captures']:
        if capture['Kind'] == 2:
            inputs = json.loads(base64.b64decode(capture['Facts']))['Inputs']
            assert len(inputs['Observed']) == 36
            for row in inputs['Observed']:
                assert row['TeamUid'] not in expected
                expected[row['TeamUid']] = row
    assert len(expected) == 108
    ranking = {x['NationUid']:x['Rank'] for x in read_seeding(r)['Ranking']}
    teams, _ = r.container(0x68, 100000)
    observed = {}
    differences = []
    for team in teams:
        uid = r.u32(team + 0x14)
        if uid not in expected:
            continue
        assert uid not in observed and r.read(team + 0x40, 1) == b'\0' and r.u32(team + 0x3C) == 0
        club = r.u32(team + 0x38)
        getter = r.u32(r.u32(club) + 0x6C)
        assert r.read(getter, 7) == bytes.fromhex('8b81dc000000c3')
        nation = r.u32(club + 0xDC)
        nation_uid = 778 if r.u32(club + 0x14) == 0x5747C2 else r.u32(nation + 0x14)
        coef = read_club_coefficient(r, club)
        assert coef['Status'] == 'EXISTING_NATIVE_SOURCE_READ'
        row = {'TeamUid':uid, 'NationUid':nation_uid, 'AssociationRank':ranking[nation_uid],
               'NativeCoefficientBits':struct.unpack_from('<I', bytes.fromhex(coef['Raw']))[0],
               'NativeMilli':coef['NativeCoefficientMilli']}
        if row != expected[uid]:
            differences.append({'ExpectedFrozen':expected[uid], 'ObservedAfterLoad':row})
        observed[uid] = row
    assert set(observed) == set(expected)
    assert load == r.read(load_address, 64) and finance == r.large(finance_address, 8163136)
    assert q == r.read(r.base + 0x15446A0, 25964) and r.u32(DATE) == 131530995
    out = base / ('modern-paid-E-load-' + datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
    out.mkdir()
    (out / 'finance.bin').write_bytes(finance)
    (out / 'load-header.bin').write_bytes(load)
    (out / 'native-tv-inputs.json').write_text(json.dumps(list(observed.values()), indent=2), encoding='utf-8')
    result = {'Status':('PAID_E_NATIVE_FINAL_ACK_AND_FULL_FINANCE_QUALIFIERS_TV_SOURCE_PASS' if not differences else 'PAID_E_ARCHIVE_PASS_TV_OBSERVATION_DIFFERENCES_REQUIRE_REVIEW'),
              'Pid':17524, 'Date':'2007-09-01', 'ModuleSha256':digest, 'NativeLoadHeader':header,
              'PaidReceiptsRetained':286, 'FinanceEventsRetained':294, 'WholeFinanceExact':True,
              'QualifierBytesExact':True, 'ActualNativeTvObservationsExact':108-len(differences),
              'TvSourceDifferences':differences,
              'FinanceSha256':hashlib.sha256(finance).hexdigest(),
              'ReadCalls':r.reads, 'ReadBytes':r.bytes_read, 'RemoteWrites':0, 'RemoteCalls':0,
              'Limit':'No independent per-club bank before/after measurement; archive and payment-return receipts verified.'}
    (out / 'RESULT.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    (base / 'ACTIVE_PAID_E_LOAD_READBACK.txt').write_text(str(out / 'RESULT.json'), encoding='utf-8')
    print(json.dumps(result))
finally:
    r.close()
