"""Reproduce the old index gap, then verify the fix with original x86 code."""
import argparse
import json
import os
import subprocess
from pathlib import Path
import capstone
import pefile
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    out = Path(output).resolve()
    if out.exists() or (wb.HERE / 'runs').resolve() not in out.parents:
        raise ValueError('New run required')
    src = wb.ROOT / 'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    before = wb.HERE / 'runs/reputation-rankinfo-byte-before-20261203-a'
    retained = wb.HERE / 'runs/reputation-rankinfo-query-candidate-20261202-b'
    cache = wb.HERE / 'runs/reputation-rankinfo-cache-20261202-b'
    load = lambda p: json.loads(p.read_text(encoding='utf-8-sig'))
    previous = load(retained / 'RESULT.json')
    for path, digest in previous['InputPins'].items():
        p = Path(path)
        candidate = before / p.name if p.name in ('ReputationRankInfoQuery.c', 'ReputationRankInfoQuery.h', 'RankInfoQueryChecks.c') else p
        if wb.digest(candidate) != digest:
            raise ValueError('Retained baseline differs: ' + path)
    original = wb.ROOT / 'fm.exe'
    assert wb.digest(original) == '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    raw = bytes.fromhex('8a44240484c07c113a41087d0c8b49040fbec08b0481c20400')
    pe = pefile.PE(str(original))
    matches = []
    for section in pe.sections:
        data = section.get_data()
        start = 0
        while (position := data.find(raw, start)) >= 0:
            matches.append(pe.OPTIONAL_HEADER.ImageBase + section.VirtualAddress + position)
            start = position + 1
    assert len(matches) == 1, matches
    instructions = list(capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(raw, matches[0]))
    assert sum(i.size for i in instructions) == len(raw)
    assert (instructions[-1].mnemonic, instructions[-1].op_str) == ('ret', '4')
    out.mkdir(exist_ok=False)
    (out / 'RankInfoByteFixture.h').write_text('static const unsigned char byte_array_raw[]={' + ','.join(map(str, raw)) + '};', encoding='ascii')
    paths = [Path(__file__), original, retained / 'RESULT.json', retained / 'HistoricalCountsFixture.h',
             cache / 'RankInfoCacheFixture.h', *[src / n for n in ('ReputationRankInfoQuery.c', 'ReputationRankInfoQuery.h', 'RankInfoByteChecks.c', 'RankInfoQueryChecks.c')],
             *[before / n for n in ('ReputationRankInfoQuery.c', 'ReputationRankInfoQuery.h', 'RankInfoQueryChecks.c')]]
    pins = {str(p): wb.digest(p) for p in paths}
    env = dict(os.environ, VSLANG='1033')
    env['INCLUDE'] = ';'.join(map(str, (build.MSVC/'include', build.SDK/'Include/10.0.22621.0/ucrt', build.SDK/'Include/10.0.22621.0/shared', build.SDK/'Include/10.0.22621.0/um')))
    env['LIB'] = ';'.join(map(str, (build.MSVC/'lib/x86', build.SDK/'Lib/10.0.22621.0/ucrt/x86', build.SDK/'Lib/10.0.22621.0/um/x86')))

    def compile_check(name, query, test):
        folder = out / name
        folder.mkdir()
        objects = []
        for p in (query, test):
            obj = folder / (p.stem + '.obj')
            objects.append(obj)
            build.run([build.MSVC/'bin/Hostx64/x86/cl.exe', '/nologo', '/c', '/TC', '/O2', '/MT', '/W4', '/WX',
                       '/D_CRT_SECURE_NO_WARNINGS', '/I'+str(query.parent), '/I'+str(src), '/I'+str(cache),
                       '/I'+str(retained), '/I'+str(out), '/Fo'+str(obj), p], folder/(p.stem+'.build.log'), env)
        exe = folder / 'Checks.exe'
        build.run([build.MSVC/'bin/Hostx64/x86/link.exe', '/NOLOGO', '/MACHINE:X86', '/OUT:'+str(exe), *objects, 'kernel32.lib'], folder/'link.log', env)
        return exe

    baseline_exe = compile_check('retained', before/'ReputationRankInfoQuery.c', before/'RankInfoQueryChecks.c')
    baseline = json.loads(build.run([baseline_exe], out/'retained/checks.log'))
    assert baseline['Checks'] == 966 and baseline['Failures'] == 0
    old_byte_exe = compile_check('before-byte', before/'ReputationRankInfoQuery.c', src/'RankInfoByteChecks.c')
    old_byte = subprocess.run([str(old_byte_exe)], capture_output=True, text=True)
    (out/'before-byte/checks.log').write_text(old_byte.stdout + old_byte.stderr, encoding='utf-8')
    reproduced = json.loads(old_byte.stdout)
    assert old_byte.returncode != 0 and reproduced['Failures'] > 0
    fixed_exe = compile_check('fixed', src/'ReputationRankInfoQuery.c', src/'RankInfoByteChecks.c')
    fixed = json.loads(build.run([fixed_exe], out/'fixed/checks.log'))
    assert fixed['Failures'] == 0 and fixed['ByteCases'] == 27648 and fixed['AliasRows'] == 660
    assert fixed['Grants'] == fixed['Releases']
    assert all(wb.digest(Path(p)) == digest for p, digest in pins.items())
    current_exe = compile_check('current-regression', src/'ReputationRankInfoQuery.c', src/'RankInfoQueryChecks.c')
    current = json.loads(build.run([current_exe], out/'current-regression/checks.log'))
    assert current['Checks'] == 966 and current['Failures'] == 0
    report = dict(Status=fixed['Status'], RetainedBaseline=baseline, ReproducedBefore=reproduced,
                  Fixed=fixed, CurrentRegression=current,
                  OriginalByteArrayAddress=matches[0], OriginalByteArrayHex=raw.hex(), InputPins=pins,
                  ProcessAccess=False, Installed=False, PackageChanges=0,
                  Limits=['Original cached D73AE0 path and BYTE array getter execute in owned memory; XML miss remains an AL0 stub',
                          'Production lifecycle, canonical archive admission and hold transport remain pending'])
    wb.dump_new(out/'RESULT.json', report)
    print(json.dumps({k:v for k,v in report.items() if k not in ('InputPins', 'Limits')}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True)
    prepare(parser.parse_args().output)
