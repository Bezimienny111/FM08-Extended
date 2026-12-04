"""Authenticate protected J and rebuild its three year-specific rank books.

Reuses the retained actual-controller reader and native graph validator; never
reads the live game or changes the save, source database or launcher package.
"""
import argparse
import json
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb


def prepare(output):
    out = Path(output).resolve()
    if out.exists() or (wb.HERE / 'runs').resolve() not in out.parents:
        raise ValueError('New run directory required')
    load = lambda p: json.loads(p.read_text(encoding='utf-8-sig'))
    history = wb.HERE / 'runs/reputation-historical-counts-20261202-b'
    retained = load(history / 'RESULT.json')
    for path, digest in retained['InputPins'].items():
        if wb.digest(Path(path)) != digest:
            raise ValueError('Historical reader input changed: ' + path)
    reader = history / 'reader/FmLauncher.Tests.dll'
    receipt = load(history / 'reader/build.json')
    for name, digest in receipt['outputs'].items():
        if wb.digest(history / 'reader' / name) != digest:
            raise ValueError('Historical reader output changed: ' + name)
    checkpoint = wb.HERE / 'runs/reputation-diagnostic-save-j-20261202-readback-a'
    saved = load(checkpoint / 'PRESERVED.json')
    save, companion = Path(saved['PreservedSave']), Path(saved['PreservedCompanion'])
    if wb.digest(save) != saved['SaveSha256'] or wb.digest(companion) != saved['CompanionSha256']:
        raise ValueError('Protected J pair changed')
    package = wb.ROOT / 'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace'
    deployment = package / 'uefa-deployment.json'
    metadata = load(deployment)
    controller = package / metadata['Helper']['Path']
    if wb.digest(controller) != receipt['controller_sha256'] or wb.digest(controller) != metadata['Helper']['Sha256']:
        raise ValueError('J controller does not match retained reader')
    native = history / 'ReadHistoricalRankCounts.exe'
    paths = [Path(__file__), history / 'RESULT.json', history / 'reader/build.json', reader,
             native, checkpoint / 'PRESERVED.json', save, companion, deployment, controller]
    pins = {str(p): wb.digest(p) for p in paths}
    out.mkdir(exist_ok=False)
    build.run([Path('C:/Program Files/dotnet/dotnet.exe'), reader, save, deployment, out / 'j'], out / 'managed.log')
    result = load(out / 'j/RESULT.json')
    assert result['CareerId'] == '7a3c321b-6e62-40b7-8af2-b59fee327711'
    assert result['Season'] == 2009 and [r['Season'] for r in result['Rows']] == [2007, 2008, 2009]
    fixed = result['Rows'][0]['Counts']
    differences = []
    graphs = []
    for row in result['Rows']:
        graph = out / ('j/qualifying-' + str(row['Season']) + '.bin')
        assert wb.digest(graph) == row['Sha256']
        actual = json.loads(build.run([native, graph], out / (str(row['Season']) + '-native.log')))
        assert actual['Season'] == row['Season'] and actual['Counts'] == row['Counts']
        if row['Season'] < 2009:
            previous = next(r for r in retained['Rows'] if r['Checkpoint'] == 'f' and r['QualifyingSeason'] == row['Season'])
            assert row['Sha256'] == previous['GraphSha256']
        graphs.append(graph.read_bytes())
        for cup in range(3):
            for level in range(11):
                if row['Counts'][cup][level] != fixed[cup][level]:
                    differences.append(dict(Season=row['Season'], Cup=cup, Level=level,
                                            Xml=fixed[cup][level], Actual=row['Counts'][cup][level]))
    assert [r for r in differences if r['Season'] == 2009] == [
        dict(Season=2009, Cup=1, Level=10, Xml=6, Actual=5),
        dict(Season=2009, Cup=2, Level=10, Xml=24, Actual=23)]
    assert result['Rows'][1]['Counts'][1][10] == 8
    (out / 'qualifying-book.bin').write_bytes(b''.join(graphs))
    assert all(wb.digest(Path(p)) == digest for p, digest in pins.items())
    report = dict(Status='PASS_PROTECTED_J_THREE_AUTHENTICATED_ANNUAL_COUNT_BOOKS',
                  Years=3, CountRows=99, Rows=result['Rows'], Differences=differences,
                  Historical2008UelQ1=8, Current2009UelQ1=5, Current2009ConferenceQ1=23,
                  InputPins=pins, BookSha256=wb.digest(out / 'qualifying-book.bin'),
                  ProcessAccess=False, Installed=False, SaveWrites=0, PackageChanges=0,
                  Limits=['Authenticated offline reconstruction, not runtime publication or getter integration'])
    wb.dump_new(out / 'RESULT.json', report)
    print(json.dumps({k: v for k, v in report.items() if k not in ('InputPins', 'Rows', 'Limits')}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True)
    prepare(parser.parse_args().output)
