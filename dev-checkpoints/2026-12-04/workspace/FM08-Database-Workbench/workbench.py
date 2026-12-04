"""Read-only source and tool inventory. Writes new reports only, never databases."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import time
import uuid

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
EVIDENCE = ('FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124/'
            'rc3-all-leagues-native-crash-20261129T1052672154Z/'
            'post-si-20261129T110916219325Z/RESULT.json')
REQUIRED = ('people_db.dat', 'server_db.dat', 'client_db.dat', 'lang_db.dat')
DELETION = re.compile(r'\b(?:File|Directory)\s*\.\s*Delete\s*\(|'
                      r'\b(?:os|shutil)\s*\.\s*(?:unlink|rmtree|remove|rmdir)\s*\(|'
                      r'\.\s*(?:unlink|rmdir)\s*\(|'
                      r'\bRemove-Item\b', re.I)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def dump_new(path, value):
    with path.open('x', encoding='utf-8') as stream:
        json.dump(value, stream, ensure_ascii=False, indent=2)
        stream.write('\n')


def inventory(folder):
    """Refuse unstable reads. A later writer must revalidate these pins again."""
    files = {}
    for path in sorted(folder.rglob('*')):
        if path.is_symlink():
            raise ValueError('Symlink is not an admitted source entry: ' + str(path))
        if not path.is_file():
            continue
        before = path.stat()
        value = digest(path)
        after = path.stat()
        if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
            raise ValueError('Source changed while hashing: ' + str(path))
        files[path.relative_to(folder).as_posix()] = {
            'sha256': value, 'bytes': after.st_size}
    return files


def source_record(folder, evidence):
    started = time.perf_counter()
    files = inventory(folder)
    missing = [name for name in REQUIRED if name not in files]
    matches = [row for row in evidence['Findings'] if row['Database'] == folder.name]
    expected = matches[0]['CurrentServerSHA256'] if len(matches) == 1 else None
    server = files.get('server_db.dat', {}).get('sha256')
    admitted = not missing and expected is not None and expected == server
    return dict(name=folder.name, variant='EXT' if folder.name.endswith('EXT') else 'CLASSIC',
                lineage='FM08dev_TEST_X', path=str(folder), files=files,
                required_missing=missing, source_status='MATCHES_POST_SI_SERVER_EVIDENCE'
                if admitted else 'REFUSED_SOURCE_EVIDENCE_MISMATCH',
                evidence=EVIDENCE, evidence_scope='SERVER typed TEAM rows after SI only',
                other_files='CURRENT_SNAPSHOT_NOT_INDEPENDENTLY_ACCEPTED_BY_THIS_COMMAND',
                new_career='SEE_SEPARATE_RUNTIME_EVIDENCE', season='SEE_SEPARATE_RUNTIME_EVIDENCE',
                seconds=round(time.perf_counter()-started, 4))


def tools_inventory():
    catalog = json.loads((HERE/'config/tool_catalog.json').read_text(encoding='utf-8'))
    result = []
    for row in catalog['tools']:
        entry = dict(row)
        entry['source_files'] = []
        for name in [row['path']] + row.get('dependencies', []):
            path = ROOT/name
            info = dict(path=name, exists=path.is_file())
            if path.is_file():
                info['sha256'] = digest(path)
                text = path.read_text(encoding='utf-8-sig')
                info['potential_deletion_lines'] = [i for i, line in enumerate(text.splitlines(), 1)
                                                     if DELETION.search(line)]
            entry['source_files'].append(info)
        entry['scan_scope'] = 'LISTED_TEXT_FILES_ONLY_NOT_TRANSITIVE_OR_BINARY_PROOF'
        result.append(entry)
    return result


def snapshot():
    started = time.perf_counter()
    output = HERE/'runs'/(datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ')+'-'+uuid.uuid4().hex[:8])
    output.mkdir(parents=True, exist_ok=False)
    evidence_path = ROOT/EVIDENCE
    evidence = json.loads(evidence_path.read_text(encoding='utf-8-sig'))
    if evidence['Status'] != 'PASS_SI_POST_SAVE_NATIVE_TEAM_READBACK':
        raise ValueError('Unsupported source acceptance evidence')
    rows = [source_record(ROOT/'Dane/db'/name, evidence) for name in ('TEST_X54','TEST_X54EXT')]
    tools = tools_inventory()
    dump_new(output/'sources.json', dict(schema=1, evidence_sha256=digest(evidence_path), sources=rows))
    dump_new(output/'tools.json', dict(schema=1, tools=tools))
    accepted = all(row['source_status']=='MATCHES_POST_SI_SERVER_EVIDENCE' for row in rows)
    dump_new(output/'RESULT.json', dict(status='PASS_READONLY_SNAPSHOT' if accepted else 'REFUSED',
                                      seconds=round(time.perf_counter()-started,4),
                                      tools=len(tools), source_count=len(rows), database_writes=0,
                                      deletion_operations=0, execution_allowed=False))
    print(str(output))
    return 0 if accepted else 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=['snapshot'])
    parser.parse_args()
    return snapshot()


if __name__ == '__main__':
    raise SystemExit(main())
