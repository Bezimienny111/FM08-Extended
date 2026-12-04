"""Stage a NEW private package, preserving every source and historical pin.

Copies the already prepared user-owned FM tree for PRIVATE testing, not public
redistribution. No launching, patching, settings migration or file deletion.
Only typed runtime Input paths are rebased; historical proof metadata is data.
"""
import argparse
from datetime import datetime
import hashlib
import json
from pathlib import Path
import shutil

ROOT = Path(r'J:\FM08dev')
GUI_SHA = '7226a7f7d99b8cc29ea7c0f818b67998e356f4946ad069386de4e306758a47a1'
NATIVE_SHA = 'adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864'
GAME_SHA = '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
MAP_SHA = '335e21c66bb8f46d2319ad3944dc9e870539de7a09c7bee62e78fb54bd311f89'


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def save(path, value):
    path.write_text(json.dumps(value, indent=2)+'\n', encoding='utf-8')


def tree(root):
    """No reparse traversal or escape from the explicit prepared game source."""
    root = root.resolve(strict=True)
    items = sorted(root.rglob('*'))
    for item in items:
        if item.is_symlink() or item.is_junction():
            raise ValueError('Reparse entry is not a private copy source: '+str(item))
        if not item.resolve(strict=True).is_relative_to(root):
            raise ValueError('Prepared game source escaped its root')
    return [p for p in items if p.is_file()]


def runtime_inputs(deployment):
    for key in ('Game', 'Module', 'Seed', 'SeedJson', 'Helper', 'Resources'):
        yield key, deployment[key]
    for key, value in deployment['Cups'].items():
        yield 'Cups.'+key, value
    for section in ('Annual', 'ModernMoney'):
        for key, value in deployment[section].items():
            if isinstance(value, dict) and set(value) == {'Path', 'Sha256'}:
                yield section+'.'+key, value


def resolve_pin(root, pin):
    path = (root/pin['Path']).resolve(strict=True)
    if sha(path) != pin['Sha256'].lower():
        raise ValueError('Pinned source changed: '+str(path))
    return path


def stage(source, output):
    source = source.resolve(strict=True)
    output = output.resolve()
    if (output == ROOT or not output.is_relative_to(ROOT) or output.exists()
            or output.is_relative_to(source) or source.is_relative_to(output)):
        raise ValueError('A new separate output below the workspace is required')
    # Restrict this first relocation to the actual accepted compiled pair.
    top = read(source/'UefaLauncherPackage.json')
    deployment_path = resolve_pin(source, top['ModernDeployment'])
    catalog_path = resolve_pin(source, top['Catalog'])
    deployment = read(deployment_path)
    inputs = list(runtime_inputs(deployment))
    paths = {role: resolve_pin(deployment_path.parent, pin) for role, pin in inputs}
    if (sha(paths['Helper']) != GUI_SHA or sha(paths['Module']) != NATIVE_SHA
            or sha(paths['Game']) != GAME_SHA or sha(paths['Module'].with_suffix('.map')) != MAP_SHA
            or sha(source/'FmLauncher.dll') != GUI_SHA):
        raise ValueError('Relocation requires the reviewed actual GUI/native/game pair')
    if deployment['Schema'] != 3 or top['Schema'] != 1:
        raise ValueError('Unsupported private package schema')
    game_root = paths['Game'].parent
    game_files = tree(game_root)
    gui_names = ('FmLauncher.exe', 'FmLauncher.dll', 'FmLauncher.deps.json',
                 'FmLauncher.runtimeconfig.json', 'FmLauncher.languages.json',
                 'FmLauncher.ini', 'FmLauncher.config.json')
    for name in gui_names:
        if not (source/name).is_file():
            raise ValueError('Missing GUI/settings input: '+name)
    size = sum(p.stat().st_size for p in game_files)
    size += sum((source/name).stat().st_size for name in gui_names)
    size += sum(p.stat().st_size for p in paths.values() if not p.is_relative_to(game_root))
    # Keep a working reserve; do not copy part of a package on a nearly full disk.
    if shutil.disk_usage(ROOT).free < size+512*1024*1024:
        raise ValueError('Insufficient space for complete private copy plus512MiB reserve')

    output.mkdir()
    ledger = {}

    def copy(src, relative):
        dst = output/relative
        if not dst.resolve().is_relative_to(output):
            raise ValueError('Copy destination escaped package')
        if relative in ledger:
            if sha(src) != ledger[relative]['Sha256']:
                raise ValueError('Conflicting runtime copy at '+relative)
            return
        dst.parent.mkdir(parents=True, exist_ok=True)
        if dst.exists():
            raise ValueError('Refusing an existing destination: '+str(dst))
        digest = sha(src)
        shutil.copyfile(src, dst)
        if sha(dst) != digest or sha(src) != digest:
            raise ValueError('Source/copy changed while staging: '+str(src))
        ledger[relative] = {'Bytes': dst.stat().st_size, 'Sha256': digest}

    for file in game_files:
        copy(file, 'runtime/game/'+file.relative_to(game_root).as_posix())
    for name in gui_names:
        copy(source/name, name)
    copy(catalog_path, 'database-catalog.json')
    copy(paths['Module'].with_suffix('.map'), 'runtime/native/Fm08UefaDraw.map')
    for role, pin in inputs:
        src = paths[role]
        if src.is_relative_to(game_root):
            relative = 'runtime/game/'+src.relative_to(game_root).as_posix()
        elif role == 'Helper':
            relative = 'FmLauncher.dll'
        elif role == 'Module':
            relative = 'runtime/native/Fm08UefaDraw.dll'
        else:
            relative = 'runtime/inputs/'+role.replace('.', '/')+'/'+src.name
        copy(src, relative)
        pin['Path'] = relative
    deployment['Journals'] = 'journals'
    # Protected-save and old trial notes are not runtime inputs; preserve their
    # original manifest in provenance, never ship it as an active dependency.
    original_manifest = deployment_path.read_bytes()
    for key in ('ProtectedOldCheckpoint', 'TrialScope'):
        deployment.pop(key, None)
    deployment['TrialScope'] = 'PRIVATE_RELOCATABLE_RUNTIME_INPUTS_FRESH_FM_TEST_PENDING'
    save(output/'uefa-deployment.json', deployment)
    top['ModernDeployment'] = {'Path': 'uefa-deployment.json', 'Sha256': sha(output/'uefa-deployment.json')}
    top['Catalog'] = {'Path': 'database-catalog.json', 'Sha256': sha(output/'database-catalog.json')}
    save(output/'UefaLauncherPackage.json', top)
    provenance = output/'provenance'
    provenance.mkdir()
    (provenance/'source-deployment.json').write_bytes(original_manifest)
    save(provenance/'SOURCE.json', {
        'SourcePackage': str(source), 'SourceDeployment': str(deployment_path),
        'SourceDeploymentSha256': hashlib.sha256(original_manifest).hexdigest(),
        'UserSettingsCopiedByteForByte': True,
        'ProtectedOriginalGameAndDatabasesUnchanged': True,
        'NoPublicationOrRelease': True,
    })
    # Validate the exact typed dependency graph at TWO hypothetical locations;
    # no files need to move or duplicate to prove relative resolution geometry.
    verified = []
    for role, pin in runtime_inputs(deployment):
        relative = Path(pin['Path'])
        if relative.is_absolute() or '..' in relative.parts:
            raise ValueError('A runtime dependency is not contained relative data')
        file = resolve_pin(output, pin)
        if not file.is_relative_to(output):
            raise ValueError('Runtime dependency escaped output')
        for mock in (Path(r'E:\FM08PrivateTrial'), Path(r'J:\FM08dev\Alternate UEFA Location')):
            if not (mock/relative).is_relative_to(mock):
                raise ValueError('Relative dependency failed relocation geometry')
        verified.append({'Role': role, **pin})
    save(output/'PRIVATE_PACKAGE_CONTENTS.json', {'Files': ledger, 'RuntimeInputs': verified})
    (output/'README_PRIVATE.txt').write_text(
        'PRIVATE TEST PACKAGE - NOT A PUBLIC RELEASE\n\n'
        'Runtime inputs are hash-pinned and relative to this folder.\n'
        'The copied prepared FM assets are user-owned and are not cleared for redistribution.\n'
        'The original game, database pair and existing saves are unchanged.\n'
        'Settings are copied unchanged: after moving to another computer, select its\n'
        'original supported FM executable and user-data folder in Settings.\n'
        'Install the explicitly cataloged TEST_X49 and TEST_X49EXT separately;\n'
        'other databases are not admitted merely by name/suffix.\n'
        'Keep every .fm together with its hash-addressed .fm08-uefa companion.\n'
        'Modern UEFA is ONE whole-module switch.\n'
        'This package has not yet passed a fresh launch from its new location.\n'
        'No release was published, no branch merged, and no files deleted.\n', encoding='utf-8')
    result = {
        'Status': 'PRIVATE_CONTAINED_RUNTIME_STAGED_NOT_YET_FRESH_PROCESS_TESTED',
        'Package': str(output), 'SourcePackage': str(source),
        'GameFiles': len(game_files), 'CopiedFiles': len(ledger),
        'CopiedBytes': sum(x['Bytes'] for x in ledger.values()),
        'RuntimeInputsContainedAndHashVerified': len(verified),
        'SameGuiSha256': GUI_SHA, 'SameNativeSha256': NATIVE_SHA,
        'SettingsByteIdentical': all(sha(source/n)==sha(output/n) for n in ('FmLauncher.ini','FmLauncher.config.json')),
        'Launches': 0, 'LiveGameWrites': 0, 'Published': False,
        'Limitations': ['Needs user-selected local original-game/user-data paths after relocation',
                        'Prepared user-owned game assets PRIVATE only',
                        'Databases/saves not duplicated; catalog still only X49/X49EXT',
                        'Fresh-process load from the new runtime path remains pending'],
    }
    save(output/'READY_PRIVATE.json', result)
    evidence = ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
    (evidence/'CURRENT_RELOCATABLE_PRIVATE_PACKAGE.txt').write_text(str(output)+'\n', encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    stage(args.source, args.output or ROOT/('Launcher_UEFA_PORTABLE_DEV_'+datetime.now().strftime('%Y%m%d_%H%M%S_%f')))
