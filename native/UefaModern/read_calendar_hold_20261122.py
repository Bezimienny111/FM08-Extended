"""Bounded passive calendar diagnosis; no remote calls, writes or allocations."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import struct
from collections import Counter
import argparse
from private_readonly_process import PrivateReadOnly

ROOT = Path('J:/FM08dev')
F = ROOT / 'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
MODULE = ROOT / 'UEFA_Private_20261122_112914836360/Fm08UefaDraw.dll'
SHA = '1273f248aec29e50972dc1af74d995814f855d2cf19d82487a131e84a2890a2f'


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--pid',type=int,default=12356)
    parser.add_argument('--module',type=Path,default=MODULE)
    parser.add_argument('--season',type=int,default=2008)
    parser.add_argument('--loaded-restore',action='store_true',help='Use authenticated restored input only at the unchanged loaded date')
    args=parser.parse_args()
    digest=hashlib.sha256(args.module.read_bytes()).hexdigest()
    assert digest in (SHA,'adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864','07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59','4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f','3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7','bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028','5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91','9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7','77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34',
                      '2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761',
                      'd4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0',
                      '9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1','a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22')
    if digest=='adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864':
        assert hashlib.sha256(args.module.with_suffix('.map').read_bytes()).hexdigest()=='335e21c66bb8f46d2319ad3944dc9e870539de7a09c7bee62e78fb54bd311f89'
    if digest=='5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91':
        assert hashlib.sha256(args.module.with_suffix('.map').read_bytes()).hexdigest()=='1ce0163afee129aee562da0b4b6923d728d905de654649babb43ae09f5ac1d37'
    if digest=='bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028':
        assert hashlib.sha256(args.module.with_suffix('.map').read_bytes()).hexdigest()=='83495508c916305aecace574050ad41e1c9e30f850721a6905c058e50bb25cec'
    if digest=='07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59':
        assert hashlib.sha256(args.module.with_suffix('.map').read_bytes()).hexdigest()=='5729719009a2392c889c92bce18e6a86fd7c43347200a2bc9be0459d7ce59c28'
    if digest=='4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f':
        assert hashlib.sha256(args.module.with_suffix('.map').read_bytes()).hexdigest()=='08eb103b2456f13bfbbb1d3053ad1ee8749e7a1e70d6b0c4708a591c219f719b'
    if digest=='3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7':
        assert hashlib.sha256(args.module.with_suffix('.map').read_bytes()).hexdigest()=='f7a9c89282847aafaaf907da81f2fc7761454a9143385179925d17b344a2fed5'
    assert 1901 <= args.season <= 2200
    r = PrivateReadOnly(args.pid, args.module, digest)
    try:
        packed = r.u32(0x1B1EE14)
        at = r.exports['fm08_uefa_private_money'] + 176
        load_at = None
        load_header = None
        if args.loaded_restore:
            load_at=r.exports['fm08_uefa_private_modern_load_control']
            load_header=r.read(load_at,64)
            h=struct.unpack('<16I',load_header)
            assert h[0:3]==(5,8262444,7) and h[4]==0 and h[8]==packed
            assert h[9:12]==(1,1,2) and h[13]==h[15]==1
            at=load_at+2112+32
        full = r.read(at, 64372)
        assert struct.unpack_from('<5I', full)[:3] == (2, 64372, args.season)
        year = struct.unpack_from('<I', full, 8)[0]
        ids = struct.unpack_from('<108i', full, 108)
        expected = {}
        cups = (1301394, 1301396, 99000001)
        for c, uid in enumerate(cups):
            for d in range(6 if c == 2 else 8):
                for t in range(36):
                    other = struct.unpack_from('<b', full, 61060+c*1104+20+d*64+t)[0]
                    if other > 0:
                        key = (uid, ids[c*36+t], ids[c*36+other-1])
                        assert key not in expected
                        expected[key] = d+1
        assert len(expected) == 396
        comps, _ = r.container(0x14, 10000)
        pointers = {p: r.u32(p+0x14) for p in comps if r.u32(p+0x14) in cups}
        assert len(pointers) == 3
        phase_rows = {}
        for comp, uid in pointers.items():
            phase = r.u32(r.u32(comp+0xD0))
            raw = r.read(phase, 0x48)
            assert raw[0x38] == 36
            rows = r.read(struct.unpack_from('<I', raw, 0x34)[0], 36*0x50)
            phase_rows[uid] = [r.u32(struct.unpack_from('<I', rows, i*0x50)[0]+0x14) for i in range(36)]

        def array(p, vt, bound):
            raw = r.read(p, 16)
            v, data, count, capacity = struct.unpack('<IIh2xh2x', raw)
            assert v == vt and 0 <= count <= capacity <= bound, (hex(p), hex(v), count, capacity)
            return struct.unpack('<'+str(count)+'I', r.read(data, count*4)) if count else ()

        manager = r.u32(0x1B1FAB8)
        assert r.read(manager+0x5CC, 1) == b'\x01'
        history = array(r.u32(manager+0x5E0), 0x15FC470, 301)
        categories = struct.unpack('<b', r.read(0x1B1FB38, 1))[0]
        assert 0 < categories <= 127
        years, observed, issues = [], {}, []
        scanned = 0
        for cal in (manager, *history):
            cy = struct.unpack('<H', r.read(cal+0x5CA, 2))[0]
            years.append({'Year': cy, 'Address': cal, 'Current': cal == manager,
                          'Flag': r.read(cal+0x5CC, 1)[0]})
            if cy not in (year, year+1):
                continue
            for day, bucket in enumerate(struct.unpack('<366I', r.read(cal, 1464))):
                assert bucket
                for arr in struct.unpack('<'+str(categories)+'I', r.read(bucket, categories*4)):
                    for fixture in array(arr, 0x15FC378, 32767):
                        scanned += 1
                        assert scanned <= 1000000
                        raw = r.read(fixture, 0x6C)
                        comp = struct.unpack_from('<I', raw, 8)[0]
                        if comp not in pointers or raw[0x68] or struct.unpack_from('<H', raw, 0x4C)[0] != year:
                            continue
                        h, a = (r.u32(struct.unpack_from('<I', raw, off)[0]+0x14) for off in (0x1C, 0x28))
                        key = (pointers[comp], h, a)
                        fd, fy = struct.unpack_from('<hH', raw, 0x3C)
                        if key not in expected or key in observed or fd != day or fy != cy:
                            issues.append({'Fixture': fixture, 'Key': key, 'Day': day, 'Year': cy,
                                           'NativeDay': fd, 'NativeYear': fy, 'Duplicate': key in observed})
                        observed[key] = {'Cup': key[0], 'Home': h, 'Away': a, 'Date': (fy << 16)|fd,
                                         'Vtable': struct.unpack_from('<I', raw)[0],
                                         'DateVtable': struct.unpack_from('<I', raw, 0x38)[0]}
        assert r.read(at, 64372) == full and r.u32(0x1B1EE14) == packed
        assert load_at is None or r.read(load_at,64)==load_header
        out = F / ('annual-calendar-hold-' + datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
        out.mkdir()
        result = {'Scope': 'ACTUAL_FM_PASSIVE_READ_ONLY', 'Pid': args.pid, 'ModuleSha256': digest,
                  'NativeDate': packed, 'FullFlags': struct.unpack_from('<I', full, 16)[0],
                  'CalendarYears': years, 'Categories': categories, 'Scanned': scanned,
                  'Expected': len(expected), 'Observed': len(observed),
                  'PerCup': dict(Counter(x[0] for x in observed)), 'Issues': issues,
                  'PhaseRows': phase_rows, 'CapturedSlots': {uid: ids[i*36:i*36+36] for i, uid in enumerate(cups)},
                  'Missing': [x for x in expected if x not in observed],
                  'CompetitionHeaders': {str(uid): r.read(p, 0x140).hex() for p, uid in pointers.items()},
                  'ReadCalls': r.reads, 'ReadBytes': r.bytes_read, 'RemoteWrites': False, 'RemoteCalls': False}
        result['CompleteExactCalendar']=not result['Missing'] and not issues and len(observed)==396
        result['RequiredCalendarYears'] = [year, year+1]
        result['RequiredYearsNotResident'] = sorted({year, year+1} - {item['Year'] for item in years})
        result['ObservationStatus'] = ('PASS_EXACT_RESIDENT_FIXTURES' if result['CompleteExactCalendar']
            else 'INCONCLUSIVE_REQUIRED_YEAR_NOT_RESIDENT' if result['RequiredYearsNotResident']
            else 'RESIDENT_CALENDAR_MISMATCH')
        result['NoImplicitCalendarLoad'] = True
        (out/'full.bin').write_bytes(full)
        (out/'fixtures.json').write_text(json.dumps(list(observed.values()), indent=2))
        (out/'RESULT.json').write_text(json.dumps(result, indent=2))
        (F/'ACTIVE_ANNUAL_CALENDAR_HOLD.txt').write_text(str(out)+'\n')
        print(json.dumps({k:v for k,v in result.items() if k not in ('Missing','CompetitionHeaders','Issues','PhaseRows','CapturedSlots')}, indent=2))
        print('issue_count', len(issues), 'phase_rows_equal', {uid: phase_rows[uid] == list(ids[i*36:i*36+36]) for i, uid in enumerate(cups)})
        print('missing', len(result['Missing']), 'evidence', out)
    finally:
        r.close()


if __name__ == '__main__':
    main()
