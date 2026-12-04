"""One passive snapshot of the pinned annual-progress retry; new evidence only."""
import argparse
from datetime import datetime, date, timedelta
import hashlib
import json
from pathlib import Path
import re
import struct

from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE
import pefile

ROOT = Path(r'J:\FM08dev')
EVIDENCE = ROOT / 'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
BUILDS = {
    'adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864':'native-draw-20261125-083728513',
    '07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59':'native-draw-20261124-175833204',
    '4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f':'native-draw-20261124-171229889',
    '3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7':'native-draw-20261124-164815089',
    'bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028':'native-draw-20261124-153926890',
    '5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91': 'native-draw-20261124-143648819',
    'c3e6a759af62ebe2d23c3a2b5c1a15dea9644cef04b9b53bf1f7576c0c0fedb4': 'native-draw-20261124-130317567',
    '379539c5d71914a615516e9a3ca5cb1ac10bdead04604295fe02a43506c5d78e': 'native-draw-20261124-121515463',
    '5ca2fabde5eb8323a03a7dc3fff4df35cbd031000d19722821b01840bcb5fdd4': 'native-draw-20261124-110001345',
    '415dd8f49a51206c202d23854bc6cc1f4a449e1ac979f9bd589f9f59408f755e': 'native-draw-20261124-101016407',
    '35d47913dc76224854daff25c5f6d2cd0901592516a84d4dfbb7e622dfec9a14': 'native-draw-20261124-093311596',
    '6f496da8e45c033be8896d4bed8ea8594b323fb6dac8d78297ee6be2618f05de': 'native-draw-20261124-084004916',
    'd1874e924a15de0bc323e20414a45e4feb3cb029d71dc499f4b961360dfab577': 'native-draw-20261124-082628532',
    'b5d3abdc795a0f297964717dcc37f5eafdd0351cb4ad44e95aa829c5273bb423': 'native-draw-20261123-221746777',
    '9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7': 'native-draw-20261123-143818645',
    '6810ea67ac1a45f656d3a9f5265b054f354f0c4f2f962dd49dd6f88d59051a04': 'native-draw-20261123-141043005',
    'd62c15c05d1d4386c36a2aecd8ae1847015e10a12b527371b2203df27f3b5912': 'native-draw-20261123-112854563',
    'f1a56c1d15763ccb717ff066db8601943612dd826802365bbc1b4adff74c87ef': 'native-draw-20261123-111137120',
    'a083207c7c6c29fb675afa20a87019c94f70bf59440c3bfd9259fafa9fbd05df': 'native-draw-20261123-104512538',
    'a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22': 'native-draw-20261123-092615910',
    '802c461436cccdf06f4a19b4b84273b211dac60f68b53cc836a5a45d776fea42': 'native-draw-20261121-175149398',
    '1273f248aec29e50972dc1af74d995814f855d2cf19d82487a131e84a2890a2f': 'native-draw-20261122-112428121',
    '77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34': 'native-draw-20261122-114837105',
    '2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761': 'native-draw-20261122-143144385',
    'd4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0': 'native-draw-20261122-175124628',
    'd5b5f99c8e80ec317e7675761991c02c7aa1b6cb9ce984fea29423af774c430a': 'native-draw-20261122-192110841',
    '5d6ffcf9948e618ede4a8e41de1fee8f83bbb2808fab411ca6f24364ff5749f4': 'native-draw-20261122-194718762',
    '9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1': 'native-draw-20261122-201955722',
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def capture(pid, module, expect_i, expect_j=False):
    module_digest = digest(module)
    assert module_digest in BUILDS
    build = ROOT / 'FmLauncher/data/research/UEFA_MODERN_PORT_20261117' / BUILDS[module_digest]
    assert module_digest == digest(build / 'Fm08UefaDraw.dll')
    image = pefile.PE(str(module))
    map_path = build / 'Fm08UefaDraw.map'
    if module_digest == 'adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864':
        assert digest(map_path) == '335e21c66bb8f46d2319ad3944dc9e870539de7a09c7bee62e78fb54bd311f89'
    if module_digest == '07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59':
        assert digest(map_path) == '5729719009a2392c889c92bce18e6a86fd7c43347200a2bc9be0459d7ce59c28'
    if module_digest == '4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f':
        assert digest(map_path) == '08eb103b2456f13bfbbb1d3053ad1ee8749e7a1e70d6b0c4708a591c219f719b'
    if module_digest == '3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7':
        assert digest(map_path) == 'f7a9c89282847aafaaf907da81f2fc7761454a9143385179925d17b344a2fed5'
    if module_digest == 'bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028':
        assert digest(map_path) == '83495508c916305aecace574050ad41e1c9e30f850721a6905c058e50bb25cec'
    if module_digest == '5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91':
        assert digest(map_path) == '1ce0163afee129aee562da0b4b6923d728d905de654649babb43ae09f5ac1d37'
    if module_digest == 'c3e6a759af62ebe2d23c3a2b5c1a15dea9644cef04b9b53bf1f7576c0c0fedb4':
        assert digest(map_path) == '9bb536c5a33d30484d9bcb43122f3439a4d29c35b023bc3850a0c11e6a1e3bd5'
    if module_digest == '379539c5d71914a615516e9a3ca5cb1ac10bdead04604295fe02a43506c5d78e':
        assert digest(map_path) == 'a74d8b3b67cee1574e6fda820df89b664bb7a7c40b294ce8d4b15e93e51e3dba'
    if module_digest == '5ca2fabde5eb8323a03a7dc3fff4df35cbd031000d19722821b01840bcb5fdd4':
        assert digest(map_path) == '601567369de79dcfd3280c8b9b56c4a3679da83fb1886e5717f166e9f5311b88'
    if module_digest == 'a083207c7c6c29fb675afa20a87019c94f70bf59440c3bfd9259fafa9fbd05df':
        assert digest(map_path) == '0cec9d9c650785b16c7cb969afa9e95d56611d8905c9feedb92c153d283016c6'
    if module_digest == 'f1a56c1d15763ccb717ff066db8601943612dd826802365bbc1b4adff74c87ef':
        assert digest(map_path) == '8f7db6fec5a5133b36288f0eb821077c9fb44d77ff936e7d1a01759afb79ed40'
    if module_digest == 'd62c15c05d1d4386c36a2aecd8ae1847015e10a12b527371b2203df27f3b5912':
        assert digest(map_path) == 'a459899d666da6c84ba5ad0e77e5e52da9ca45133dccfe3d26547f576426f976'
    if module_digest == '6810ea67ac1a45f656d3a9f5265b054f354f0c4f2f962dd49dd6f88d59051a04':
        assert digest(map_path) == '452c0e7a005210130d9ee1338129172aae9114489fc01199664a92d2189105f4'
    if module_digest == '9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7':
        assert digest(map_path) == '886e7f69b276a50134c0c441dd0fb7c2e2b51dfdcd56577a94b0e68dc3322953'
    if module_digest == 'b5d3abdc795a0f297964717dcc37f5eafdd0351cb4ad44e95aa829c5273bb423':
        assert digest(map_path) == '29a2e27ddc72bd3bc053ad0b996eb55fef5982dfac75ac9f378023fdb18a1ba4'
    if module_digest == 'd1874e924a15de0bc323e20414a45e4feb3cb029d71dc499f4b961360dfab577':
        assert digest(map_path) == '6fd954814f4cb53f927c6fb6e750f31327f5732ba271e76fcf27a9990b7feeb3'
    if module_digest == '6f496da8e45c033be8896d4bed8ea8594b323fb6dac8d78297ee6be2618f05de':
        assert digest(map_path) == '3d17c5f4bf09b4f1d58509326239370f7da3af0220830a2c0f4017902c4c0efb'
    mapping = map_path.read_text(encoding='utf-8-sig')
    if module_digest == '415dd8f49a51206c202d23854bc6cc1f4a449e1ac979f9bd589f9f59408f755e':
        assert digest(map_path) == 'a73c8edc79c51a0ed06d1b5342143e1a7d11adf3a191e55827400ddbdfb99fc9'
    if module_digest == '35d47913dc76224854daff25c5f6d2cd0901592516a84d4dfbb7e622dfec9a14':
        assert digest(map_path) == '1ab3c8fb2ed50e2fa2dd8cffca33730fef0927155789c5a5cadac67c26fd78db'

    def symbol(name, obj):
        matches = re.findall(r'^\s*\S+\s+' + re.escape(name)
                             + r'\s+([0-9a-fA-F]+)\s+.*' + re.escape(obj) + r'\s*$',
                             mapping, re.MULTILINE)
        assert len(matches) == 1, (name, matches)
        return int(matches[0], 16) - image.OPTIONAL_HEADER.ImageBase

    rvas = {name: symbol(name, obj) for name, obj in (
        ('_status', 'Fm08UefaRuntime.obj'), ('_cards', 'Fm08UefaRuntime.obj'),
        ('_qualifying', 'Fm08UefaRuntime.obj'), ('_owner', 'Fm08UefaPrivateModernOwner.obj'))}
    reader = PrivateReadOnly(pid, module, module_digest)
    try:
        load_addr = reader.exports['fm08_uefa_private_modern_load_control']
        load = reader.read(load_addr, 64)
        header = struct.unpack('<16i', load)
        packed = reader.u32(DATE)
        observed_date = date(packed >> 16, 1, 1) + timedelta(days=packed & 65535)
        owner = reader.u32(reader.base + rvas['_owner'])
        assert owner > 0x10000
        finance_addr = reader.u32(owner + 132)
        finance = reader.large(finance_addr, 8163136)
        qualifying = reader.read(reader.base + rvas['_qualifying'], 25964)
        cards = reader.read(reader.base + rvas['_cards'], 21624)
        status = reader.read(reader.base + rvas['_status'], 76)
        annual_addr = reader.exports['fm08_uefa_annual_boundary_control']
        annual = reader.large(annual_addr, 140964)
        money_addr = reader.exports['fm08_uefa_private_money']
        money_header = reader.read(money_addr, 176)
        money_full = reader.read(money_addr + 176, 64372)
        comps, _ = reader.container(0x14, 10000)
        comp_rows = {}
        for comp in comps:
            uid = reader.u32(comp + 0x14)
            if uid in (1301394, 1301396, 99000001):
                assert uid not in comp_rows
                raw = reader.read(comp, 0x140)
                comp_rows[uid] = {'Address': comp, 'Year': struct.unpack_from('<H', raw, 0xD8)[0],
                                  'StageCount': raw[0xD4], 'Raw': raw.hex()}
        assert len(comp_rows) == 3
        saved = EVIDENCE / 'modern-save-I-readback-20261121-164539-027380/result'
        prior = EVIDENCE / 'annual-closure-source-fix-I-load-20261121-174206-123328'
        finance_exact = finance == (saved / 'finance.bin').read_bytes()
        qualifying_exact = qualifying == (saved / 'qualifying.bin').read_bytes()
        cards_exact = cards == (prior / 'cards.bin').read_bytes()
        if expect_i:
            assert observed_date.isoformat() == '2008-05-23'
            assert header[:3] == (5, 8262444, 7)
            assert header[4] == 0 and header[11] == 2 and header[13:16] == (1, 968, 1)
            assert finance_exact and qualifying_exact and cards_exact
            assert all(row['Year'] == 2007 for row in comp_rows.values())
        qualifying_exact_j = False
        if expect_j:
            authenticated_j = EVIDENCE / 'matched-annual-cache-checks-20261122-103955026/result'
            qualifying_exact_j = qualifying == (authenticated_j / 'qualifying.bin').read_bytes()
            assert observed_date.isoformat() == '2008-07-04'
            assert header[:3] == (5, 8262444, 7)
            assert header[4] == 0 and header[11] == 2 and header[13:16] == (1, 973, 1)
            assert finance_exact and qualifying_exact_j and cards_exact
            assert all(row['Year'] == 2008 for row in comp_rows.values())
        assert packed == reader.u32(DATE) and load == reader.read(load_addr, 64)
        assert finance == reader.large(finance_addr, 8163136)
        assert qualifying == reader.read(reader.base + rvas['_qualifying'], 25964)
        assert cards == reader.read(reader.base + rvas['_cards'], 21624)
        assert money_header == reader.read(money_addr, 176)
        assert money_full == reader.read(money_addr + 176, 64372)
        finance_header = struct.unpack_from('<4i', finance)
        assert finance_header[:2] == (2, 8163136) and 0 <= finance_header[2] <= 301
        years = []
        for year_index in range(finance_header[2]):
            at = 16 + year_index * 27120
            season, frozen, events, initial = struct.unpack_from('<4i', finance, at)
            awards = [struct.unpack_from('<8i', finance, at + 368 + row * 32) for row in range(836)]
            credits = sum(row[7] for row in awards)
            assert all(row[7] in (0, 1) for row in awards)
            assert events == 1 + frozen.bit_count() + credits
            years.append({'Season': season, 'FrozenGroups': frozen, 'Events': events,
                          'InitialClubs': initial, 'ReturnedCredits': credits,
                          'TvPaid': [sum(awards[620+c*36+i][7] for i in range(36)) for c in range(3)],
                          'TvEuro': [sum(awards[620+c*36+i][5] for i in range(36)) for c in range(3)]})
        assert sum(y['Events'] for y in years) == finance_header[3]
        out = EVIDENCE / ('annual-progress-retry-' + datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
        out.mkdir()
        for name, raw in [('finance', finance), ('qualifying', qualifying), ('cards', cards),
                          ('status', status), ('annual', annual), ('load-header', load)]:
            (out / (name + '.bin')).write_bytes(raw)
        (out / 'money-header.bin').write_bytes(money_header)
        (out / 'money-source-full.bin').write_bytes(money_full)
        result = {'Status': ('ANNUAL_PROGRESS_FIX_I_LOAD_502_RECEIPTS_396_CARDS_EXACT_PASS' if expect_i
                  else 'MATCHED_ANNUAL_CACHE_FIX_J_LOAD_FINAL_ACK_NEW_QUALIFIERS_OLD_RECEIPTS_EXACT_PASS' if expect_j
                  else 'PASSIVE_ANNUAL_PROGRESS_SNAPSHOT_REQUIRES_REVIEW'),
                  'Pid': pid, 'Module': str(module), 'ModuleSha256': module_digest,
                  'Date': observed_date.isoformat(), 'PackedDate': packed, 'LoadHeader': header,
                  'StatusHeader': struct.unpack('<19i', status),
                  'AnnualHeader': struct.unpack_from('<16i', annual),
                  'QualifyingHeader': struct.unpack_from('<27i', qualifying),
                  'EntireFinanceExactI': finance_exact, 'QualifiersExactI': qualifying_exact,
                  'QualifiersExactAuthenticatedJ': qualifying_exact_j,
                  'Cards396ExactI': cards_exact, 'Competitions': comp_rows,
                  'FinancialYears': years,
                  'OldFinancialYearExactI': finance[16:27136] == (saved / 'finance.bin').read_bytes()[16:27136],
                  'MoneyHeader': struct.unpack_from('<20i', money_header),
                  'StaticMap': str(map_path), 'StaticMapSha256': digest(map_path), 'DerivedRvas': rvas,
                  'ReadCalls': reader.reads, 'ReadBytes': reader.bytes_read,
                  'RemoteWrites': 0, 'RemoteCalls': 0, 'Evidence': str(out)}
        (out / 'RESULT.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
        (EVIDENCE / 'ACTIVE_ANNUAL_PROGRESS_RETRY_READBACK.txt').write_text(str(out / 'RESULT.json'), encoding='utf-8')
        print(json.dumps({k: v for k, v in result.items() if k not in ('Competitions',)}))
    finally:
        reader.close()


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--pid', type=int, required=True)
    parser.add_argument('--module', type=Path, required=True)
    expected = parser.add_mutually_exclusive_group()
    expected.add_argument('--expect-i', action='store_true')
    expected.add_argument('--expect-j', action='store_true')
    args = parser.parse_args()
    capture(args.pid, args.module, args.expect_i, args.expect_j)
