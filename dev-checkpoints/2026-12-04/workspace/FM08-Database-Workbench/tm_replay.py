"""Exercise the pinned SDK against old retained responses, then an offline disk-only restart."""
import argparse
import asyncio
from datetime import datetime
import json
from pathlib import Path
import socket
import subprocess
import sys
from unittest.mock import patch
import tm_source
import tm_transport as tm


class CacheOnly(tm.httpx.AsyncBaseTransport):
    offline_only=True
    def __init__(self):self.calls=0
    async def handle_async_request(self,request):
        self.calls+=1
        raise tm.FixtureMissing('Restart required an uncached response: '+str(request.url))


async def phase(root,cache_only):
    from transfermarkt_api import Transfermarkt
    replay=tm.RetainedReplay();namespace=replay.namespace('RETAINED_20261109_CLUB9510_SEASON2026')
    backend=CacheOnly() if cache_only else replay
    transport=tm.RawCacheTransport(root/'cache',namespace,backend)
    token=tm.OPERATION.set('club_players:9510:2026')
    # Fail before any socket/ordinary HTTP transport can be used, even by SDK internals.
    with patch.object(socket,'create_connection',side_effect=AssertionError('Network forbidden')),\
         patch.object(socket.socket,'connect',side_effect=AssertionError('Network forbidden')),\
         patch.object(socket.socket,'connect_ex',side_effect=AssertionError('Network forbidden')),\
         patch.object(tm.httpx,'AsyncHTTPTransport',side_effect=AssertionError('Network transport forbidden')):
        try:
            async with Transfermarkt(transport=transport,timeout=20,max_concurrency=3,cache=None) as sdk:
                result=await sdk.club_players('9510',season_id='2026')
                normalized=result.model_dump(mode='json')
        finally:
            tm.OPERATION.reset(token)
            await transport.aclose()
    name='restart' if cache_only else 'first'
    tm.write_new(root/(name+'-normalized.json'),tm.encoded(normalized))
    rows=[json.loads(p.read_bytes()) for p in (root/'cache/receipts').glob('*.json')]
    requests=[r['request']['url'] for r in rows]
    stats=dict(transport.stats,phase=name,process_id=tm.os.getpid(),
        backend_calls=backend.calls if cache_only else len(replay.requests),
        committed_responses=len(rows),history_requests=sum('/transfer/history/player/' in u for u in requests),
        statuses={str(s):sum(r['status']==s for r in rows) for s in sorted({r['status'] for r in rows})},
        source_times=sorted({r['fetched_at'] for r in rows}),
        normalized_sha256=tm.sha(tm.encoded(normalized)),network_calls=0,
        timestamp_scope=replay.fixture['source_recorded_at_scope'],
        headers='Synthetic application/json for retained replay;original headers absent',
        database_writes=0,live_pilot_approved=False)
    tm.write_new(root/(name+'-report.json'),tm.encoded(stats))
    return stats


def prepare(output):
    root=Path(output).resolve()
    if root.exists() or (tm.wb.HERE/'runs').resolve() not in root.parents:
        raise ValueError('New owned replay output required')
    fixture=tm_source.retained_http_fixture()
    root.mkdir(parents=True)
    for mode in ('first','restart'):
        result=subprocess.run([sys.executable,'-X','utf8','-B',str(Path(__file__).resolve()),
            '--phase',mode,'--output',str(root)],cwd=tm.wb.HERE,capture_output=True,text=True,timeout=90)
        tm.write_new(root/(mode+'-process.log'),(result.stdout+result.stderr).encode('utf-8'))
        if result.returncode:raise ValueError('Offline SDK replay failed;inspect '+str(root/(mode+'-process.log')))
    first=json.loads((root/'first-report.json').read_bytes());restart=json.loads((root/'restart-report.json').read_bytes())
    assert first['process_id']!=restart['process_id']
    assert first['normalized_sha256']==restart['normalized_sha256']
    assert first['upstream_attempts']==first['backend_calls']>0
    assert restart['upstream_attempts']==restart['backend_calls']==0
    assert restart['cache_hits']==first['upstream_attempts']
    assert first['history_requests']>0
    expected=datetime.fromisoformat(fixture['responses'][0]['source_recorded_at'])
    assert all(datetime.fromisoformat(t)==expected for t in first['source_times'])
    summary=dict(status='PASS_ACTUAL_PINNED_SDK_RETAINED_RAW_AND_FRESH_PROCESS_CACHE_ONLY_REPLAY',
        first=first,restart=restart,source_fixture_manifest_sha256=fixture['manifest_sha256'],
        producer_sha256=tm.wb.digest(Path(__file__)),transport_sha256=tm.wb.digest(Path(tm.__file__)),
        cycle='RETAINED_20261109_CLUB9510_SEASON2026',network_calls=0,database_writes=0,
        limits=['One old club/squad fixture,not live/monthly coverage or transfer import acceptance',
                'Runtime socket calls are blocked;native/transitive dependencies not fully audited',
                'Real collection remains deferred until the post-winter scope decision'])
    tm.write_new(root/'RESULT.json',tm.encoded(summary));return summary


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True)
    p.add_argument('--phase',choices=('first','restart'));a=p.parse_args()
    result=asyncio.run(phase(Path(a.output).resolve(),a.phase=='restart')) if a.phase else prepare(a.output)
    print(json.dumps(result,ensure_ascii=False))
