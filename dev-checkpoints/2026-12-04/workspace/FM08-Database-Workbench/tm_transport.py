"""Durable cycle-scoped raw HTTP capture below the pinned SDK; no default live backend."""
import asyncio
import contextvars
from datetime import datetime,timezone
import hashlib
import json
import math
import os
from pathlib import Path
import re
import time
import uuid
import httpx
import workbench as wb

OPERATION=contextvars.ContextVar('tm_source_operation',default='unscoped')
HOST='tmapi.transfermarkt.technology'


def sha(data):return hashlib.sha256(data).hexdigest()
def now():return datetime.now(timezone.utc).isoformat()
def encoded(value):return (json.dumps(value,sort_keys=True,ensure_ascii=False,separators=(',',':'))+'\n').encode('utf-8')


def write_new(path,data):
    with path.open('xb') as stream:
        stream.write(data);stream.flush();os.fsync(stream.fileno())


def request_identity(request):
    url=request.url
    if request.method!='GET' or url.scheme!='https' or url.host!=HOST or url.username or url.password or url.port not in (None,443) or url.fragment or request.headers.get('authorization') or request.headers.get('cookie'):
        raise ValueError('Public Transfermarkt GET scope required')
    return dict(method=request.method,url=str(url),accept_language=request.headers.get('accept-language',''))


class CycleLease:
    """The OS releases this lock after process death; the file is never deleted."""
    def __init__(self,path):
        import msvcrt
        self.file=path.open('a+b');self.file.seek(0,2)
        if not self.file.tell():self.file.write(b'0');self.file.flush()
        self.file.seek(0)
        try:msvcrt.locking(self.file.fileno(),msvcrt.LK_NBLCK,1)
        except OSError:
            self.file.close();raise ValueError('Collection cycle already has a writer') from None

    def close(self):
        import msvcrt
        if not self.file.closed:
            self.file.seek(0);msvcrt.locking(self.file.fileno(),msvcrt.LK_UNLCK,1);self.file.close()


class ResponseStore:
    def __init__(self,root,namespace):
        self.root=Path(root).resolve();self.namespace=namespace;self.tag=sha(encoded(namespace));self.cache={}
        if (wb.HERE/'runs').resolve() not in self.root.parents:
            raise ValueError('Raw HTTP cache must be an owned Workbench/runs child')
        meta=self.root/'namespace.json'
        if self.root.exists() and not meta.is_file() and set(p.name for p in self.root.iterdir())- {'.writer.lock'}:
            raise ValueError('Existing folder is not an owned raw HTTP cache')
        self.root.mkdir(parents=True,exist_ok=True);self.lease=CycleLease(self.root/'.writer.lock')
        try:
            if meta.exists():
                if meta.read_bytes()!=encoded(namespace):raise ValueError('Cache cycle/source/SDK/limits differ;use a separate cycle')
            else:write_new(meta,encoded(namespace))
            for name in ('starts','bodies','receipts','commits','uses'):(self.root/name).mkdir(exist_ok=True)
            self.started=len(list((self.root/'starts').glob('*.json')));self.uncommitted=0
            committed=set()
            for marker in sorted((self.root/'commits').iterdir()):
                match=re.fullmatch(r'([0-9a-f]{32})-([0-9a-f]{64})\.ok',marker.name)
                if not match or marker.stat().st_size:raise ValueError('Invalid raw response commit marker')
                if match[1] in committed:raise ValueError('Duplicate raw response commit')
                receipt=self._read(match[1],match[2]);committed.add(match[1])
                if receipt['reusable']:
                    key=receipt['key'];prior=self.cache.get(key)
                    if prior and (prior['body_sha256'],prior['status'])!=(receipt['body_sha256'],receipt['status']):
                        raise ValueError('Conflicting reusable responses in one frozen cycle')
                    if not prior or receipt['fetched_at']<prior['fetched_at']:self.cache[key]=receipt
            self.uncommitted=sum(p.stem not in committed for p in (self.root/'starts').glob('*.json'))
            blocked=self.root/'BLOCKED.json';self.blocked=blocked.is_file()
            if blocked.is_file():
                value=json.loads(blocked.read_text(encoding='utf-8'))
                if value.get('namespace')!=self.tag:raise ValueError('Provider-block record differs from cycle')
            # A crash after the receipt but before BLOCKED.json must not resume collection.
            for identity in committed:
                row=json.loads((self.root/'receipts'/(identity+'.json')).read_bytes())
                if row.get('provider_blocked'):self.blocked=True
        except BaseException:
            self.lease.close();raise

    def _read(self,identity,expected):
        path=self.root/'receipts'/(identity+'.json');raw=path.read_bytes()
        if sha(raw)!=expected:raise ValueError('Committed raw response receipt changed')
        try:
            row=json.loads(raw);key=sha(encoded(row['request']))
            if row['id']!=identity or row['namespace']!=self.tag or row['key']!=key:raise ValueError('Raw response identity differs')
            start=json.loads((self.root/'starts'/(identity+'.json')).read_bytes())
            if any(row.get(k)!=v for k,v in start.items()):raise ValueError('Raw response differs from attempt start')
            if row['reusable'] and (not row['complete'] or row['status'] not in (200,404) or row.get('provider_blocked')):
                raise ValueError('Incomplete/error response cannot be reused')
            if row['body_sha256'] is not None:
                body=(self.root/'bodies'/(identity+'.bin')).read_bytes()
                if len(body)!=row['body_bytes'] or sha(body)!=row['body_sha256']:raise ValueError('Raw response body changed')
            row['receipt_sha256']=expected;return row
        except (KeyError,TypeError,json.JSONDecodeError) as error:
            raise ValueError('Invalid committed raw response metadata') from error

    def begin(self,request,retry):
        identity=uuid.uuid4().hex;key=sha(encoded(request))
        row=dict(id=identity,key=key,namespace=self.tag,request=request,operation=OPERATION.get(),retry=retry,started_at=now())
        write_new(self.root/'starts'/(identity+'.json'),encoded(row));self.started+=1;return row

    def finish(self,start,payload,error,reusable,retrying,blocked=False):
        body=bytes(payload.get('body',b'')) if 'status' in payload else None
        if body is not None:write_new(self.root/'bodies'/(start['id']+'.bin'),body)
        row=dict(start,ended_at=now(),status=payload.get('status'),headers=payload.get('headers',{}),
                 fetched_at=payload.get('fetched_at',start['started_at']),header_provenance=payload.get('header_provenance'),
                 complete=not error,error=error,reusable=reusable,retrying=retrying,provider_blocked=blocked,
                 body_bytes=len(body) if body is not None else 0,body_sha256=sha(body) if body is not None else None)
        raw=encoded(row);receipt_sha=sha(raw)
        write_new(self.root/'receipts'/(start['id']+'.json'),raw)
        write_new(self.root/'commits'/(start['id']+'-'+receipt_sha+'.ok'),b'')
        row['receipt_sha256']=receipt_sha
        if reusable:self.cache[start['key']]=row
        return row

    def block(self,row):
        path=self.root/'BLOCKED.json'
        if not path.exists():write_new(path,encoded(dict(namespace=self.tag,receipt=row['id'],status=row['status'],at=now())))
        self.blocked=True

    def lookup(self,request):
        row=self.cache.get(sha(encoded(request)))
        if row is None:return None
        row=self._read(row['id'],row['receipt_sha256'])
        write_new(self.root/'uses'/(uuid.uuid4().hex+'.json'),encoded(dict(operation=OPERATION.get(),receipt=row['id'],receipt_sha256=row['receipt_sha256'],at=now())))
        return row

    def body(self,row):
        body=(self.root/'bodies'/(row['id']+'.bin')).read_bytes()
        if sha(body)!=row['body_sha256']:raise ValueError('Raw response body changed before replay')
        return body

    def close(self):self.lease.close()


class BodyLimit(ValueError):pass
class ProviderStopped(RuntimeError):pass
class RequestBudget(RuntimeError):pass


class RawCacheTransport(httpx.AsyncBaseTransport):
    def __init__(self,root,namespace,inner,*,max_requests=100,max_attempts=3,min_interval=0.5,timeout=20,
                 retry_delay=1,max_body=8*1024*1024,max_concurrency=3,clock=time.monotonic,sleep=asyncio.sleep):
        if not getattr(inner,'offline_only',False):
            raise ValueError('Live source collection is not enabled;explicit offline backend required')
        if any(type(x) is not int or x<1 for x in (max_requests,max_attempts,max_body,max_concurrency)) or max_attempts>10 or max_body>32*1024*1024:
            raise ValueError('Bounded positive HTTP request/attempt/body/concurrency limits required')
        if any(type(x) not in (int,float) or not math.isfinite(x) or x<0 for x in (min_interval,retry_delay,timeout)) or timeout<=0:
            raise ValueError('Finite HTTP timing limits required')
        limits=dict(max_requests=max_requests,max_attempts=max_attempts,min_interval=min_interval,timeout=timeout,
                    retry_delay=retry_delay,max_body=max_body,max_concurrency=max_concurrency)
        self.store=ResponseStore(root,dict(namespace,transport_sha256=wb.digest(Path(__file__)),limits=limits,mode='OFFLINE_ONLY'))
        self.inner=inner;self.limits=limits;self.clock=clock;self.sleep=sleep;self.last_start=None
        self.rate=asyncio.Lock();self.pending={};self.semaphore=asyncio.Semaphore(max_concurrency);self.closed=False
        self.active=set();self.close_task=None
        self.stats=dict(cache_hits=0,upstream_attempts=0,retries=0)

    def response(self,request,row):
        fetched=datetime.fromisoformat(row['fetched_at'])
        return httpx.Response(row['status'],headers=row['headers'],content=self.store.body(row),request=request,
                              extensions={'transfermarkt_fetched_at':fetched})

    async def read_response(self,request,payload):
        response=await self.inner.handle_async_request(request)
        try:
            keep=('content-type','content-encoding','content-length','date','retry-after','etag','x-amzn-waf-action')
            stamp=response.extensions.get('transfermarkt_fetched_at',datetime.now(timezone.utc))
            if not isinstance(stamp,datetime):raise ValueError('Source fetch timestamp must be a datetime')
            payload.update(status=response.status_code,headers={k:response.headers[k] for k in keep if k in response.headers},
                           fetched_at=stamp.isoformat(),header_provenance=response.extensions.get('header_provenance','offline-backend'))
            if response.is_stream_consumed:
                if response.headers.get('content-encoding'):raise ValueError('Predecoded compressed response cannot claim raw wire bytes')
                chunks=(response.content,)
                for chunk in chunks:self.add_body(payload,chunk)
            else:
                async for chunk in response.aiter_raw():self.add_body(payload,chunk)
        finally:await response.aclose()

    def add_body(self,payload,chunk):
        body=payload['body'];remaining=self.limits['max_body']-len(body)
        body.extend(chunk[:remaining])
        if len(chunk)>remaining:raise BodyLimit('Raw HTTP body limit exceeded;partial response retained')

    async def handle_async_request(self,request):
        if self.closed:raise RuntimeError('Raw HTTP transport is closed')
        task=asyncio.current_task();self.active.add(task)
        try:return await self._handle(request)
        finally:self.active.discard(task)

    async def _handle(self,request):
        identity=request_identity(request);key=sha(encoded(identity))
        lock=self.pending.setdefault(key,asyncio.Lock())
        async with lock:
            cached=self.store.lookup(identity)
            if cached is not None:
                self.stats['cache_hits']+=1;return self.response(request,cached)
            for retry in range(self.limits['max_attempts']):
                payload={'body':bytearray()};error=None;caught=None
                async with self.semaphore:
                    async with self.rate:
                        if self.last_start is not None:
                            await self.sleep(max(0,self.limits['min_interval']-(self.clock()-self.last_start)))
                        if self.store.blocked:raise ProviderStopped('Provider block persists for this collection cycle')
                        if self.store.started>=self.limits['max_requests']:raise RequestBudget('Collection cycle HTTP budget exhausted')
                        start=self.store.begin(identity,retry);self.last_start=self.clock();self.stats['upstream_attempts']+=1
                    try:await asyncio.wait_for(self.read_response(request,payload),self.limits['timeout'])
                    except (Exception,asyncio.CancelledError) as exception:
                        caught=exception;error=type(exception).__name__+': '+str(exception)[:300]
                status=payload.get('status');headers=payload.get('headers',{})
                blocked=status in (403,429) or bool(headers.get('x-amzn-waf-action')) or (status==202 and not payload['body'])
                response=None;reusable=False
                if not error:
                    try:
                        response=httpx.Response(status,headers=headers,content=bytes(payload['body']),request=request)
                        if status==200:
                            data=response.json();reusable=isinstance(data,dict) and bool(data.get('success')) and 'data' in data
                    except (ValueError,httpx.DecodingError) as exception:
                        if isinstance(exception,httpx.DecodingError):
                            caught=exception;error=type(exception).__name__+': '+str(exception)[:300]
                    reusable=(reusable or status==404) and not blocked
                transient=isinstance(caught,(httpx.TimeoutException,httpx.NetworkError,TimeoutError)) or status in (408,500,502,503,504)
                again=transient and not blocked and retry+1<self.limits['max_attempts']
                row=self.store.finish(start,payload,error,reusable,again,blocked)
                if blocked:self.store.block(row)
                if caught and isinstance(caught,asyncio.CancelledError):raise caught
                if again:
                    self.stats['retries']+=1;await self.sleep(self.limits['retry_delay']*(2**retry));continue
                if caught:raise caught
                return self.response(request,row)
            raise AssertionError('Bounded HTTP attempt loop did not finish')

    async def aclose(self):
        if self.close_task is None:
            self.closed=True;self.close_task=asyncio.create_task(self._close())
        await asyncio.shield(self.close_task)

    async def _close(self):
        pending=list(self.active)
        for task in pending:task.cancel()
        try:
            # Keep the cycle lease until all cancelled attempts have recorded their failure.
            if pending:await asyncio.gather(*pending,return_exceptions=True)
            await self.inner.aclose()
        finally:self.store.close()


class FixtureMissing(RuntimeError):pass


class RetainedReplay(httpx.AsyncBaseTransport):
    """Authenticated old bodies only; missing coverage never becomes an empty squad."""
    offline_only=True

    def __init__(self):
        import tm_source
        self.fixture=tm_source.retained_http_fixture()
        self.rows={(row['method'],row['url']):row for row in self.fixture['responses']}
        self.requests=[]

    async def handle_async_request(self,request):
        identity=request_identity(request);self.requests.append(identity)
        row=self.rows.get((identity['method'],identity['url']))
        if row is None:raise FixtureMissing('No retained response for '+identity['url'])
        body=Path(row['body_path']).read_bytes()
        if len(body)!=row['bytes'] or sha(body)!=row['sha256']:raise ValueError('Retained response changed before replay')
        return httpx.Response(row['status'],content=body,headers={'content-type':'application/json'},request=request,
            extensions={'transfermarkt_fetched_at':datetime.fromisoformat(row['source_recorded_at']),
                        'header_provenance':'SYNTHETIC_JSON_HEADER_ORIGINAL_HEADERS_NOT_RETAINED'})

    def namespace(self,cycle):
        if not isinstance(cycle,str) or not cycle.strip():raise ValueError('Explicit collection cycle required')
        return dict(schema=1,cycle=cycle,kind='RETAINED_OFFLINE_SDK_REPLAY',sdk=self.fixture['sdk'],
                    manifest_sha256=self.fixture['manifest_sha256'],source_recorded_at_scope=self.fixture['source_recorded_at_scope'])
