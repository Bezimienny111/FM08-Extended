import asyncio
from datetime import datetime,timezone
import gzip
import json
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch
import uuid
import httpx
import tm_transport as tm

GOOD=b'{"success":true,"data":[]}'
STAMP=datetime(2026,11,9,12,30,tzinfo=timezone.utc)
URL='https://'+tm.HOST+'/fixture'


class Backend(httpx.AsyncBaseTransport):
    offline_only=True
    def __init__(self,*responses):self.responses=list(responses);self.calls=0
    async def handle_async_request(self,request):
        self.calls+=1
        await asyncio.sleep(0)
        item=self.responses.pop(0)
        if isinstance(item,BaseException):raise item
        return item


class Chunks(httpx.AsyncByteStream):
    def __init__(self,*chunks):self.chunks=chunks
    async def __aiter__(self):
        for chunk in self.chunks:yield chunk


def response(status=200,body=GOOD,headers=None):
    return httpx.Response(status,content=body,headers=headers,
        extensions={'transfermarkt_fetched_at':STAMP})


class RawTransport(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        self.root=tm.wb.HERE/'runs'/('tm-transport-test-'+uuid.uuid4().hex)
        self.namespace={'cycle':'SYNTHETIC_20261201','sdk':'TEST_ONLY'}
        self.open=[]

    def transport(self,backend,**limits):
        t=tm.RawCacheTransport(self.root,self.namespace,backend,min_interval=0,retry_delay=0,**limits)
        self.open.append(t);return t

    async def asyncTearDown(self):
        for t in self.open:await t.aclose()

    async def get(self,t,url=URL):return await t.handle_async_request(httpx.Request('GET',url))

    def receipts(self):return [json.loads(p.read_bytes()) for p in (self.root/'receipts').glob('*.json')]

    async def test_parallel_duplicate_and_restart_reuse_preserve_age(self):
        backend=Backend(response());t=self.transport(backend)
        results=await asyncio.gather(*(self.get(t) for _ in range(12)))
        self.assertEqual(backend.calls,1);self.assertEqual(t.stats['cache_hits'],11)
        self.assertTrue(all(r.json()=={'success':True,'data':[]} for r in results))
        await t.aclose()
        backend=Backend();fresh=self.transport(backend);r=await self.get(fresh)
        self.assertEqual(backend.calls,0);self.assertEqual(fresh.stats['cache_hits'],1)
        self.assertEqual(r.extensions['transfermarkt_fetched_at'],STAMP)
        self.assertEqual(len(self.receipts()),1)

    async def test_namespace_and_limits_refuse_before_fetch(self):
        t=self.transport(Backend(response()));await self.get(t);await t.aclose()
        backend=Backend();self.namespace['cycle']='OTHER'
        with self.assertRaisesRegex(ValueError,'cycle/source/SDK/limits'):self.transport(backend)
        self.namespace['cycle']='SYNTHETIC_20261201'
        with self.assertRaisesRegex(ValueError,'cycle/source/SDK/limits'):self.transport(backend,max_requests=101)
        self.assertEqual(backend.calls,0)

    async def test_corrupt_body_and_receipt_refuse_before_fetch(self):
        t=self.transport(Backend(response()));await self.get(t);await t.aclose()
        p=next((self.root/'bodies').glob('*.bin'));original=p.read_bytes();p.write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError,'body changed'):self.transport(Backend())
        p.write_bytes(original)
        p=next((self.root/'receipts').glob('*.json'));p.write_bytes(p.read_bytes()+b' ')
        with self.assertRaisesRegex(ValueError,'receipt changed'):self.transport(Backend())

    async def test_retry_500_and_network_bodies_retained(self):
        backend=Backend(response(500,b'upstream failure'),httpx.ConnectError('offline failure'),response())
        t=self.transport(backend);r=await self.get(t)
        self.assertEqual(r.status_code,200);self.assertEqual(backend.calls,3)
        rows=self.receipts();self.assertEqual(len(rows),3)
        self.assertEqual(sorted(x['status'] for x in rows if x['status'] is not None),[200,500])
        self.assertEqual(sum(x['retrying'] for x in rows),2)
        self.assertEqual(sum(x['reusable'] for x in rows),1)
        for row in rows:
            if row['status']==500:self.assertEqual(t.store.body(row),b'upstream failure')

    async def test_403_and_429_stop_persistently_but_allow_cached_reads(self):
        for status in (403,429):
            with self.subTest(status=status):
                self.root=tm.wb.HERE/'runs'/('tm-transport-test-'+uuid.uuid4().hex)
                t=self.transport(Backend(response(),response(status,b'blocked')))
                await self.get(t);r=await self.get(t,URL+'/blocked');self.assertEqual(r.status_code,status)
                with self.assertRaises(tm.ProviderStopped):await self.get(t,URL+'/next')
                self.assertEqual((await self.get(t)).status_code,200)
                await t.aclose();t=self.transport(Backend())
                with self.assertRaises(tm.ProviderStopped):await self.get(t,URL+'/next')
                self.assertEqual((await self.get(t)).status_code,200)

    async def test_block_receipt_survives_interrupted_block_file_write(self):
        t=self.transport(Backend(response(429)))
        with patch.object(t.store,'block',side_effect=OSError('injected disk error')):
            with self.assertRaises(OSError):await self.get(t)
        await t.aclose();fresh=self.transport(Backend())
        with self.assertRaises(tm.ProviderStopped):await self.get(fresh,URL+'/next')

    async def test_404_is_distinct_from_valid_empty(self):
        t=self.transport(Backend(response(404,b'not found'),response()))
        self.assertEqual((await self.get(t)).status_code,404)
        self.assertEqual((await self.get(t,URL+'/empty')).json()['data'],[])
        await t.aclose();fresh=self.transport(Backend())
        self.assertEqual((await self.get(fresh)).status_code,404)

    async def test_missing_fixture_is_not_empty_and_retained_as_failure(self):
        t=self.transport(Backend(tm.FixtureMissing('no retained request')))
        with self.assertRaises(tm.FixtureMissing):await self.get(t)
        row=self.receipts()[0]
        self.assertFalse(row['complete']);self.assertFalse(row['reusable']);self.assertIsNone(row['status'])

    async def test_budget_is_persistent_including_uncommitted_attempts(self):
        t=self.transport(Backend(response()),max_requests=2);await self.get(t)
        t.store.begin(tm.request_identity(httpx.Request('GET',URL+'/interrupted')),0)
        await t.aclose();fresh=self.transport(Backend(),max_requests=2)
        self.assertEqual(fresh.store.uncommitted,1)
        with self.assertRaises(tm.RequestBudget):await self.get(fresh,URL+'/third')
        self.assertEqual((await self.get(fresh)).status_code,200)

    async def test_partial_body_limit_retained_and_not_reused(self):
        r=httpx.Response(200,stream=Chunks(b'12345',b'67890'),extensions={'transfermarkt_fetched_at':STAMP})
        t=self.transport(Backend(r),max_body=7)
        with self.assertRaises(tm.BodyLimit):await self.get(t)
        row=self.receipts()[0];self.assertEqual(t.store.body(row),b'1234567')
        self.assertFalse(row['reusable']);self.assertFalse(row['complete'])

    async def test_malformed_json_retained_not_successfully_cached(self):
        t=self.transport(Backend(response(body=b'<html>error</html>'),response()))
        self.assertEqual((await self.get(t)).content,b'<html>error</html>')
        self.assertEqual((await self.get(t)).json()['data'],[])
        self.assertEqual(len(self.receipts()),2)

    async def test_malformed_compression_retained_before_error(self):
        r=httpx.Response(200,stream=Chunks(b'not gzip'),headers={'content-encoding':'gzip'})
        t=self.transport(Backend(r))
        with self.assertRaises(httpx.DecodingError):await self.get(t)
        row=self.receipts()[0];self.assertEqual(t.store.body(row),b'not gzip')
        self.assertFalse(row['reusable'])

    async def test_raw_compression_roundtrip(self):
        wire=gzip.compress(GOOD)
        r=httpx.Response(200,stream=Chunks(wire),headers={'content-encoding':'gzip'},extensions={'transfermarkt_fetched_at':STAMP})
        t=self.transport(Backend(r));self.assertEqual((await self.get(t)).content,GOOD)
        self.assertEqual(t.store.body(self.receipts()[0]),wire)
        await t.aclose();fresh=self.transport(Backend());self.assertEqual((await self.get(fresh)).content,GOOD)

    async def test_timeout_has_bounded_attempts(self):
        class Slow(Backend):
            async def handle_async_request(self,request):
                self.calls+=1;await asyncio.sleep(1)
        backend=Slow();t=self.transport(backend,timeout=.005,max_attempts=2)
        with self.assertRaises(TimeoutError):await self.get(t)
        self.assertEqual(backend.calls,2);self.assertEqual(len(self.receipts()),2)

    async def test_cancellation_commits_incomplete_receipt(self):
        started=asyncio.Event()
        class Slow(Backend):
            async def handle_async_request(self,request):
                started.set();await asyncio.Event().wait()
        t=self.transport(Slow());task=asyncio.create_task(self.get(t));await started.wait();task.cancel()
        with self.assertRaises(asyncio.CancelledError):await task
        row=self.receipts()[0];self.assertFalse(row['complete']);self.assertFalse(row['reusable'])

    async def test_rate_spacing_and_backoff(self):
        clock=[0.0];delays=[]
        async def sleep(value):delays.append(value);clock[0]+=value
        t=tm.RawCacheTransport(self.root,self.namespace,Backend(response(500),response(),response()),
             min_interval=2,retry_delay=1,clock=lambda:clock[0],sleep=sleep)
        self.open.append(t);await self.get(t);await self.get(t,URL+'/other')
        self.assertEqual(delays,[1,1,2]);self.assertEqual(t.stats['upstream_attempts'],3)

    async def test_one_cycle_writer_and_release(self):
        t=self.transport(Backend())
        with self.assertRaisesRegex(ValueError,'already has a writer'):self.transport(Backend())
        await t.aclose();self.transport(Backend())

    async def test_close_cancels_and_records_inflight_before_releasing_lease(self):
        started=asyncio.Event()
        class Slow(Backend):
            async def handle_async_request(self,request):
                started.set();await asyncio.Event().wait()
        t=self.transport(Slow());task=asyncio.create_task(self.get(t));await started.wait()
        await t.aclose()
        with self.assertRaises(asyncio.CancelledError):await task
        self.assertFalse(self.receipts()[0]['complete'])
        self.transport(Backend())

    async def test_foreign_folder_and_scope_refused(self):
        self.root.mkdir();(self.root/'foreign.txt').write_text('retain',encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'not an owned'):self.transport(Backend())
        self.assertEqual((self.root/'foreign.txt').read_text(encoding='utf-8'),'retain')
        for request in (httpx.Request('POST',URL),httpx.Request('GET','http://'+tm.HOST),
                        httpx.Request('GET','https://example.com'),httpx.Request('GET',URL+'#fragment'),
                        httpx.Request('GET',URL,headers={'authorization':'x'})):
            with self.subTest(url=str(request.url)),self.assertRaises(ValueError):tm.request_identity(request)

    async def test_no_live_backend_and_invalid_limits(self):
        with self.assertRaisesRegex(ValueError,'offline backend'):self.transport(httpx.MockTransport(lambda r:response()))
        for limits in ({'timeout':'20'},{'timeout':True},{'max_requests':0},{'max_attempts':11}):
            with self.subTest(limits=limits),self.assertRaises(ValueError):self.transport(Backend(),**limits)

    async def test_child_process_crash_releases_persistent_lease(self):
        self.root.mkdir()
        script="import os,sys;from pathlib import Path;from tm_transport import CycleLease;c=CycleLease(Path(sys.argv[1]));print('locked',flush=True);os._exit(17)"
        result=await asyncio.to_thread(subprocess.run,[sys.executable,'-X','utf8','-B','-c',script,str(self.root/'.writer.lock')],
            cwd=tm.wb.HERE,capture_output=True,text=True,timeout=10)
        self.assertEqual(result.returncode,17);self.assertEqual(result.stdout.strip(),'locked')
        self.transport(Backend())


if __name__=='__main__':unittest.main()
