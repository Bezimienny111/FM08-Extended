"""Verify the retained Transfermarkt SDK source binding without fetching any data."""
import argparse
import importlib.metadata
import importlib.util
import hashlib
import json
from pathlib import Path
import workbench as wb

BINDING=wb.HERE/'config/transfermarkt_sdk.json'


def checked_sdk():
    binding=json.loads(BINDING.read_text(encoding='utf-8-sig'))
    if binding.get('schema')!=1 or binding.get('status')!='PINNED_RETAINED_SDK_SAMPLE_NOT_LIVE_COLLECTION_APPROVAL':
        raise ValueError('Reviewed retained SDK binding required')
    proof=(wb.ROOT/binding['source_proof']).resolve()
    if wb.ROOT.resolve() not in proof.parents or wb.digest(proof)!=binding['source_proof_sha256']:
        raise ValueError('Retained SDK sample proof differs')
    old=json.loads(proof.read_text(encoding='utf-8-sig'))
    if binding['version']!=old['sdk_version'] or binding['python_sources']!=old['source_code_hashes']:
        raise ValueError('SDK version/source binding differs from retained evidence')
    if importlib.metadata.version(binding['distribution'])!=binding['version']:
        raise ValueError('Installed Transfermarkt SDK version differs')
    if importlib.metadata.version('httpx')!=binding['httpx_version']:
        raise ValueError('Installed HTTP transport version differs')
    spec=importlib.util.find_spec(binding['module'])
    if not spec or not spec.origin:raise ValueError('Transfermarkt SDK is not installed')
    package=Path(spec.origin).resolve().parent
    files={p.relative_to(package).as_posix():p for p in package.rglob('*.py')}
    expected={Path(name).as_posix():sha for name,sha in binding['python_sources'].items()}
    if files.keys()!=expected.keys():raise ValueError('SDK Python source set differs')
    for name,p in files.items():
        if wb.digest(p)!=expected[name]:raise ValueError('SDK Python source differs: '+name)
    return dict(schema=1,status='PASS_EXACT_RETAINED_SDK_SOURCE_BINDING_NOT_LIVE_PILOT',
                version=binding['version'],package=str(package),python_files=len(files),
                binding_sha256=wb.digest(BINDING),source_proof_sha256=wb.digest(proof),
                producer_sha256=wb.digest(Path(__file__)),workbench_sha256=wb.digest(Path(wb.__file__)),
                httpx_version=binding['httpx_version'],httpx_scope='Version pinned,not a full transitive source audit',
                network_calls=0,database_writes=0,live_pilot_approved=False)


def retained_http_fixture():
    """Authenticate the old public response bodies; never refresh them from the web."""
    sdk=checked_sdk();binding=json.loads(BINDING.read_text(encoding='utf-8-sig'))
    proof=(wb.ROOT/binding['source_proof']).resolve();manifest=proof.parent/'http-requests.json'
    if wb.digest(manifest)!=binding['retained_http_manifest_sha256']:
        raise ValueError('Retained HTTP manifest differs')
    old=json.loads(proof.read_text(encoding='utf-8-sig'))
    rows=json.loads(manifest.read_text(encoding='utf-8-sig'));indices=set();by_request={}
    for row in rows:
        index=row.get('index')
        if type(index) is not int or not 1<=index<=old['upstream_requests'] or index in indices:
            raise ValueError('Retained HTTP response index differs')
        indices.add(index)
        if row.get('method')!='GET' or not row.get('url','').startswith(binding['base_url']+'/') or 'status' not in row:
            raise ValueError('Retained public response scope differs')
        path=proof.parent/'raw'/(f'{index:03d}.body');body=path.read_bytes()
        if len(body)!=row['bytes'] or hashlib.sha256(body).hexdigest()!=row['sha256']:
            raise ValueError('Retained HTTP response body differs: '+str(index))
        key=(row['method'],row['url']);value=dict(row,body_path=str(path),source_recorded_at=old['recorded_at'])
        prior=by_request.get(key)
        if prior and (prior['sha256'],prior['status'])!=(value['sha256'],value['status']):
            raise ValueError('Ambiguous retained responses for one request;do not choose silently')
        by_request[key]=value
    if len(indices)!=old['upstream_requests']:raise ValueError('Retained response coverage differs')
    return dict(status='PASS_RETAINED_RAW_RESPONSE_FIXTURE_NOT_LIVE_COVERAGE',sdk=sdk,
                manifest=str(manifest),manifest_sha256=wb.digest(manifest),responses=list(by_request.values()),
                total_responses=len(rows),unique_requests=len(by_request),
                source_recorded_at_scope='Aggregate original probe report time,not exact per-response receipt time',
                network_calls=0)


def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:
        raise ValueError('New SDK preflight output under Workbench/runs required')
    result=checked_sdk();output.parent.mkdir(parents=True,exist_ok=True);wb.dump_new(output,result)
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.output)))
