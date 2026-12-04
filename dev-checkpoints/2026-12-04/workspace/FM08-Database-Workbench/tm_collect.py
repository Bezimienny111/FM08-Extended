"""Manual observation-only SDK job collection from authenticated retained data."""
import argparse
import asyncio
from collections import Counter
from datetime import date,datetime
import json
from pathlib import Path
import re
import socket
import traceback
from unittest.mock import patch
from transfermarkt_api import Transfermarkt,TransfermarktError,NotFound,UpstreamBlocked
import tm_source
import tm_transport as tm
from tm_replay import CacheOnly

POLICY=tm.wb.HERE/'config/transfer_cycle_policy.json'
METHODS={'club_players':'players','player_transfers':'transfers','competition_clubs':'clubs'}
SLUG=re.compile(r'[A-Za-z0-9][A-Za-z0-9_.-]{0,79}')
RESERVED={'CON','PRN','AUX','NUL',*[f'COM{i}' for i in range(1,10)],*[f'LPT{i}' for i in range(1,10)]}


def safe_slug(value):
    return isinstance(value,str) and SLUG.fullmatch(value) and value.split('.')[0].upper() not in RESERVED


def checked_plan(path,fixture):
    raw=Path(path).read_bytes();plan=json.loads(raw)
    policy=json.loads(POLICY.read_text(encoding='utf-8-sig'))
    if not policy.get('offline_and_fictional_fixture_work_allowed'):
        raise ValueError('Offline fixture work is not enabled by collection policy')
    if not isinstance(plan,dict) or set(plan)!={'schema','mode','cycle','source_snapshot_date','jobs'}:
        raise ValueError('Explicit schema/mode/cycle/source_snapshot_date/jobs required')
    if type(plan['schema']) is not int or plan['schema']!=1 or plan['mode']!='RETAINED_OFFLINE':raise ValueError('Only retained offline collection is admitted')
    if not safe_slug(plan['cycle']):raise ValueError('Explicit safe cycle ID required')
    if not isinstance(plan['source_snapshot_date'],str):raise ValueError('Explicit ISO source snapshot date required')
    snapshot=date.fromisoformat(plan['source_snapshot_date'])
    observed={datetime.fromisoformat(r['source_recorded_at']).date() for r in fixture['responses']}
    if observed!={snapshot}:raise ValueError('Source snapshot date differs;old fixture cannot claim current freshness')
    jobs=plan['jobs']
    if not isinstance(jobs,list) or not 1<=len(jobs)<=500:raise ValueError('Between1 and500 explicit jobs required')
    ids=set();requests=set()
    for job in jobs:
        if not isinstance(job,dict) or set(job)-{'job_id','operation','id','season_id'} or not {'job_id','operation','id'}<=set(job):
            raise ValueError('Explicit job ID/operation/source ID required;unknown fields refused')
        name=job['job_id'];operation=job['operation'];identity=job['id']
        if not safe_slug(name) or name in ids:raise ValueError('Unique safe job ID required')
        if not isinstance(operation,str) or operation not in METHODS:raise ValueError('Unsupported SDK collection operation')
        if not isinstance(identity,str) or not re.fullmatch(r'[A-Z0-9]{2,8}' if operation=='competition_clubs' else r'[1-9][0-9]{0,11}',identity):
            raise ValueError('Explicit source ID required;FM UID/name guessing not admitted')
        season=job.get('season_id')
        if season is not None and (not isinstance(season,str) or not re.fullmatch(r'(19|20)[0-9]{2}',season)):
            raise ValueError('Season must be an explicit four-digit source year')
        if operation=='player_transfers' and season is not None:raise ValueError('Transfer history has no season filter')
        key=(operation,identity,season)
        if key in requests:raise ValueError('Duplicate SDK job;deduplicate before collecting')
        requests.add(key);ids.add(name)
    return plan,tm.sha(raw),tm.wb.digest(POLICY)


def namespace(plan,fixture,policy_hash):
    return dict(schema=1,cycle=plan['cycle'],mode=plan['mode'],source_snapshot_date=plan['source_snapshot_date'],
        plan_sha256=tm.sha(tm.encoded(plan)),sdk=fixture['sdk'],manifest_sha256=fixture['manifest_sha256'],
        policy_sha256=policy_hash,collector_sha256=tm.wb.digest(Path(__file__)))


def error_status(error):
    if isinstance(error,tm.FixtureMissing):return 'MISSING_FIXTURE'
    if isinstance(error,NotFound):return 'NOT_FOUND'
    if isinstance(error,(tm.ProviderStopped,UpstreamBlocked)):return 'PROVIDER_BLOCKED'
    if isinstance(error,tm.RequestBudget):return 'REQUEST_BUDGET'
    if isinstance(error,(TransfermarktError,tm.httpx.HTTPError,tm.BodyLimit,TimeoutError)):return 'REQUEST_OR_SDK_FAILED'
    return 'FATAL_ERROR'


async def collect(root,cache,plan,fixture,policy_hash,cache_only):
    backend=CacheOnly() if cache_only else tm.RetainedReplay()
    transport=tm.RawCacheTransport(cache,namespace(plan,fixture,policy_hash),backend)
    rows=[];fatal=False
    with patch.object(socket,'create_connection',side_effect=AssertionError('Network forbidden')),\
         patch.object(socket.socket,'connect',side_effect=AssertionError('Network forbidden')),\
         patch.object(socket.socket,'connect_ex',side_effect=AssertionError('Network forbidden')),\
         patch.object(tm.httpx,'AsyncHTTPTransport',side_effect=AssertionError('Network transport forbidden')):
        try:
            async with Transfermarkt(transport=transport,cache=None,timeout=20,max_concurrency=3) as sdk:
                for job in plan['jobs']:
                    before=dict(transport.stats);token=tm.OPERATION.set(job['job_id'])
                    before_receipts=set((cache/'receipts').glob('*.json'));before_uses=set((cache/'uses').glob('*.json'))
                    receipt=dict(job=job,status='NOT_RUN_AFTER_FATAL_ERROR',data_records=None,output=None,
                        observation_only=True,release_authorized=False,source_snapshot_date=plan['source_snapshot_date'])
                    if not fatal:
                        try:
                            args={} if job['operation']=='player_transfers' else {'season_id':job.get('season_id')}
                            value=await getattr(sdk,job['operation'])(job['id'],**args)
                            normalized=value.model_dump(mode='json');items=normalized.get(METHODS[job['operation']])
                            if normalized.get('id')!=job['id'] or not isinstance(items,list):raise ValueError('SDK result identity/list differs from requested job')
                            output=root/'observations'/(job['job_id']+'.json');tm.write_new(output,tm.encoded(normalized))
                            receipt.update(status='VALID_EMPTY' if not items else 'SDK_OBSERVATION_OK',data_records=len(items),
                                output=str(output),output_sha256=tm.wb.digest(output),updated_at=normalized.get('updated_at'),
                                source_completeness='SDK_MODEL_SUCCESS_NOT_INDEPENDENT_FULL_SQUAD_OR_CONTRACT_PROOF')
                        except Exception as error:
                            status=error_status(error);fatal=status=='FATAL_ERROR'
                            receipt.update(status=status,error_type=type(error).__name__,error=str(error)[:1500])
                            if fatal:tm.write_new(root/'jobs'/(job['job_id']+'.trace.txt'),traceback.format_exc().encode('utf-8'))
                    tm.OPERATION.reset(token)
                    receipt['request_cost']={k:transport.stats[k]-before[k] for k in before}
                    # The backend has settled all sibling SDK requests before this boundary.
                    associated={p.stem:json.loads(p.read_bytes()) for p in set((cache/'receipts').glob('*.json'))-before_receipts}
                    for p in set((cache/'uses').glob('*.json'))-before_uses:
                        use=json.loads(p.read_bytes());raw=(cache/'receipts'/(use['receipt']+'.json')).read_bytes()
                        if tm.sha(raw)!=use['receipt_sha256']:raise ValueError('Used response receipt changed before coverage report')
                        associated[use['receipt']]=json.loads(raw)
                    associated=[associated[k] for k in sorted(associated)]
                    receipt['cycle_http_records']=[dict(id=r['id'],status=r['status'],complete=r['complete'],
                        reusable=r['reusable'],body_bytes=r['body_bytes'],error=r['error']) for r in associated]
                    receipt['optional_http_not_found']=sum(r['status']==404 for r in associated)
                    if receipt['optional_http_not_found'] and receipt['status'] in ('VALID_EMPTY','SDK_OBSERVATION_OK'):
                        receipt['status']='SDK_OBSERVATION_WITH_SOURCE_GAPS'
                    tm.write_new(root/'jobs'/(job['job_id']+'.json'),tm.encoded(receipt));rows.append(receipt)
        finally:await transport.aclose()
    statuses=Counter(r['status'] for r in rows)
    failures=sum(v for k,v in statuses.items() if k not in ('SDK_OBSERVATION_OK','VALID_EMPTY'))
    result=dict(schema=1,status='COMPLETE_OFFLINE_OBSERVATION_BATCH' if not failures else 'PARTIAL_OFFLINE_OBSERVATION_BATCH',
        cycle=plan['cycle'],mode=plan['mode'],source_snapshot_date=plan['source_snapshot_date'],
        requested_jobs=len(plan['jobs']),job_statuses=dict(statuses),jobs=rows,request_cost=transport.stats,
        cache=str(cache),cache_only=cache_only,network_calls=0,database_writes=0,release_actions_generated=0,
        observation_only=True,import_authorized=False,source_current_freshness=False,
        sdk_version=fixture['sdk']['version'],sdk_python_files=fixture['sdk']['python_files'],
        source_manifest_sha256=fixture['manifest_sha256'],plan_sha256=tm.sha(tm.encoded(plan)),
        limits=['Job success means SDK model success,not independent full source/entity completeness',
                'Original response headers absent;source age is aggregate retained probe time',
                'Missing response,valid empty and HTTP404 remain distinct;none authorizes a release',
                'Actual live collection and automatic import/publication remain disabled'])
    tm.write_new(root/'RESULT.json',tm.encoded(result));return result


def prepare(plan_path,output,cache=None,cache_only=False):
    root=Path(output).resolve()
    if root.exists() or (tm.wb.HERE/'runs').resolve() not in root.parents:raise ValueError('New owned collection report folder required')
    fixture=tm_source.retained_http_fixture();plan,raw_hash,policy_hash=checked_plan(plan_path,fixture)
    cache=Path(cache).resolve() if cache else root/'cache'
    if (tm.wb.HERE/'runs').resolve() not in cache.parents:raise ValueError('Owned collection cache folder required')
    root.mkdir(parents=True);(root/'jobs').mkdir();(root/'observations').mkdir()
    tm.write_new(root/'PLAN.json',tm.encoded(plan))
    tm.write_new(root/'INPUT.json',tm.encoded(dict(plan_path=str(Path(plan_path).resolve()),plan_file_sha256=raw_hash,
        producer_sha256=tm.wb.digest(Path(__file__)),transport_sha256=tm.wb.digest(Path(tm.__file__)),
        sdk_source_sha256=tm.wb.digest(Path(tm_source.__file__)),policy_sha256=policy_hash)))
    return asyncio.run(collect(root,cache,plan,fixture,policy_hash,cache_only))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--plan',required=True);p.add_argument('--output',required=True)
    p.add_argument('--cache');p.add_argument('--cache-only',action='store_true');a=p.parse_args()
    result=prepare(a.plan,a.output,a.cache,a.cache_only)
    print(json.dumps({k:v for k,v in result.items() if k!='jobs'},ensure_ascii=False))
    raise SystemExit(0 if result['status']=='COMPLETE_OFFLINE_OBSERVATION_BATCH' else 2)
