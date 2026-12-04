"""Stage XML overrides in a NEW EFA; preserve old payloads and never rewrite the input."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import xml.etree.ElementTree as ET
import conversion_audit as audit
import competition_inventory
import workbench as wb


def digest_bytes(raw):
    return hashlib.sha256(raw).hexdigest()


def xml_check(raw):
    if not isinstance(raw, bytes) or not raw or len(raw) > 8*1024*1024:
        raise ValueError('Bounded XML byte payload required')
    normalized = raw.replace(b'\0', b'').upper()
    if b'<!DOCTYPE' in normalized or b'<!ENTITY' in normalized:
        raise ValueError('External XML declarations are not admitted')
    root = ET.fromstring(raw)
    if root.tag not in ('properties', 'record'):
        raise ValueError('Competition/country resource XML root required')


def override_bytes(raw, changes, expected_sha256, parser):
    if digest_bytes(raw) != expected_sha256 or not changes:
        raise ValueError('Exact source archive pin and nonempty overrides required')
    original = parser.parse(raw)
    result = copy.deepcopy(original)
    folded = set()
    for path, change in changes.items():
        if parser._path(path) != path or not path.endswith('.xml') or path.casefold() in folded:
            raise ValueError('Unique exact relative XML paths required')
        folded.add(path.casefold())
        if path not in result['members']:
            raise ValueError('Override must address an existing exact-case member')
        if digest_bytes(original['members'][path]) != change['expected_old_sha256']:
            raise ValueError('Expected old XML content differs')
        content = change['content']
        xml_check(content)
        if content == original['members'][path]:
            raise ValueError('No-op XML override is not a change')
        directory = result['tree']
        parts = path.split('/')
        for name in parts[:-1]:
            matches = [child for child in directory['directories'] if child['name'] == name]
            if len(matches) != 1:
                raise ValueError('Ambiguous exact directory in index')
            directory = matches[0]
        matches = [entry for entry in directory['files'] if entry['name']+entry['extension'] == parts[-1]]
        if len(matches) != 1:
            raise ValueError('Ambiguous exact file in index')
        matches[0].update(offset=len(result['data']), size=len(content), stored_size=len(content))
        result['data'] += content
        result['members'][path] = content
    output = parser.repack(result)
    actual = parser.parse(output)
    if set(actual['members']) != set(original['members']):
        raise ValueError('Override changed the member identity set')
    if actual['data'][4:len(original['data'])] != original['data'][4:]:
        raise ValueError('Original payload bytes were not preserved')
    for name, data in original['members'].items():
        expected = changes[name]['content'] if name in changes else data
        if actual['members'][name] != expected:
            raise ValueError('Repacked effective resource differs')
    return output, dict(original_members=len(original['members']), resulting_members=len(actual['members']),
                        original_payload_bytes_preserved=True,
                        preserved_payload_bytes=len(original['data'])-4,
                        changed_index_pointer_bytes=4,
                        effective_overrides=[dict(path=path, before_sha256=change['expected_old_sha256'],
                                                   after_sha256=digest_bytes(change['content']))
                                             for path, change in changes.items()])


def stage(source, expected_sha256, plan_path, output):
    source, plan_path, output = (Path(p).resolve() for p in (source, plan_path, output))
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists() or source in output.parents:
        raise ValueError('New EFA stage under Workbench/runs required')
    plan_raw = plan_path.read_bytes()
    plan = json.loads(plan_raw)
    if plan.get('schema') != 1 or not isinstance(plan.get('overrides'), list) or not plan['overrides']:
        raise ValueError('Schema1 explicit XML override plan required')
    changes = {}; pins = {}
    for row in plan['overrides']:
        name = row['member']
        path = Path(row['replacement_file']).resolve()
        if path.is_symlink() or name in changes:
            raise ValueError('Duplicate override or unsupported replacement link')
        content = path.read_bytes()
        if digest_bytes(content) != row['replacement_sha256']:
            raise ValueError('Replacement XML source changed')
        changes[name] = dict(content=content, expected_old_sha256=row['expected_old_sha256'])
        pins[str(path)] = row['replacement_sha256']
    parser = audit.load_pure(competition_inventory.EFA_READER, 'workbench_efa_override')
    raw = source.read_bytes()
    data, proof = override_bytes(raw, changes, expected_sha256, parser)
    if (wb.digest(source) != expected_sha256 or plan_path.read_bytes() != plan_raw or
            any(wb.digest(Path(path)) != pin for path, pin in pins.items())):
        raise ValueError('Stage source changed before output')
    output.mkdir(parents=True, exist_ok=False)
    target = output/'comps.efa'
    with target.open('xb') as stream:
        stream.write(data)
    if target.read_bytes() != data or wb.digest(source) != expected_sha256:
        raise ValueError('EFA output/source readback differs')
    report = dict(schema=1, status='PASS_EFA_OVERRIDE_COPY_READBACK_NOT_INSTALLED_OR_RUNTIME_TESTED',
                  source=str(source), source_sha256=expected_sha256,
                  output=str(target), output_sha256=wb.digest(target), plan_sha256=digest_bytes(plan_raw),
                  replacement_pins=pins, builder_sha256=wb.digest(Path(__file__)),
                  parser_sha256=wb.digest(competition_inventory.EFA_READER),
                  source_unchanged=True, installed=False, game_accessed=False, **proof)
    wb.dump_new(output/'RESULT.json', report)
    return report


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', required=True); p.add_argument('--source-sha256', required=True)
    p.add_argument('--plan', required=True); p.add_argument('--output', required=True)
    a = p.parse_args()
    r = stage(a.source, a.source_sha256, a.plan, a.output)
    print(json.dumps(dict(status=r['status'], effective_overrides=len(r['effective_overrides']), installed=False)))
