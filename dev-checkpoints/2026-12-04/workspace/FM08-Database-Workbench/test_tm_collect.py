import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
from transfermarkt_api import UpstreamError,UpstreamBlocked
import tm_collect as c
from test_tm_transport import response,STAMP,Backend


class Model:
    def __init__(self,value):self.value=value
    def model_dump(self,mode):return self.value


class SDK:
    def __init__(self,transport,**kwargs):self.transport=transport
    async def __aenter__(self):return self
    async def __aexit__(self,*args):await self.transport.aclose()
    async def call(self,op,identity,season=None):
        r=await self.transport.handle_async_request(c.tm.httpx.Request('GET','https://'+c.tm.HOST+'/'+op+'/'+identity))
        if r.status_code==404:raise c.NotFound('not found')
        if r.status_code in (403,429):raise UpstreamBlocked('blocked')
        if r.status_code!=200:raise UpstreamError('bad status')
        data=r.json()['data']
        return Model(dict(id=identity,**{c.METHODS[op]:data},updated_at=STAMP.isoformat()))
    async def club_players(self,identity,season_id=None):return await self.call('club_players',identity,season_id)
    async def player_transfers(self,identity):return await self.call('player_transfers',identity)
    async def competition_clubs(self,identity,season_id=None):return await self.call('competition_clubs',identity,season_id)


class Collector(unittest.TestCase):
    def setUp(self):
        self.root=c.tm.wb.HERE/'runs'/('tm-collector-test-'+uuid.uuid4().hex);self.root.mkdir()
        self.plan=dict(schema=1,mode='RETAINED_OFFLINE',cycle='synthetic-collector-check',source_snapshot_date='2026-11-09',
            jobs=[dict(job_id='squad-one',operation='club_players',id='9510',season_id='2026')])
        self.plan_path=self.root/'plan.json';self.write_plan()

    def write_plan(self):self.plan_path.write_text(json.dumps(self.plan),encoding='utf-8')

    def run_batch(self,backend,output='result',cache=None,cache_only=False):
        with patch.object(c,'Transfermarkt',SDK),patch.object(c.tm,'RetainedReplay',return_value=backend):
            return c.prepare(self.plan_path,self.root/output,cache,cache_only)

    def test_valid_empty_and_missing_remain_distinct_no_release(self):
        self.plan['jobs'].append(dict(job_id='squad-two',operation='club_players',id='985'));self.write_plan()
        r=self.run_batch(Backend(response(),c.tm.FixtureMissing('missing')))
        self.assertEqual([x['status'] for x in r['jobs']],['VALID_EMPTY','MISSING_FIXTURE'])
        self.assertEqual(r['status'],'PARTIAL_OFFLINE_OBSERVATION_BATCH')
        self.assertEqual(r['release_actions_generated'],0);self.assertFalse(r['import_authorized'])
        self.assertIsNone(r['jobs'][1]['data_records']);self.assertIsNone(r['jobs'][1]['output'])

    def test_404_is_not_empty_and_independent_job_continues(self):
        self.plan['jobs'].append(dict(job_id='squad-two',operation='club_players',id='985'));self.write_plan()
        r=self.run_batch(Backend(response(404),response()))
        self.assertEqual([x['status'] for x in r['jobs']],['NOT_FOUND','VALID_EMPTY'])

    def test_cache_restart_attribution_and_source_age(self):
        first=self.run_batch(Backend(response(body=b'{"success":true,"data":[{"id":"7"}]}')))
        restarted=self.run_batch(Backend(),output='restart',cache=Path(first['cache']),cache_only=True)
        self.assertEqual(restarted['request_cost']['upstream_attempts'],0)
        self.assertEqual(restarted['request_cost']['cache_hits'],1)
        row=restarted['jobs'][0];self.assertEqual(row['updated_at'],STAMP.isoformat())
        self.assertEqual(len(row['cycle_http_records']),1);self.assertEqual(row['data_records'],1)
        self.assertFalse(row['release_authorized'])

    def test_provider_block_stops_remaining_jobs(self):
        self.plan['jobs'].append(dict(job_id='squad-two',operation='club_players',id='985'));self.write_plan()
        b=Backend(response(403));r=self.run_batch(b)
        self.assertEqual([x['status'] for x in r['jobs']],['PROVIDER_BLOCKED','PROVIDER_BLOCKED'])
        self.assertEqual(b.calls,1)

    def test_unsupported_mode_bad_date_duplicates_refuse_before_output(self):
        original=json.loads(json.dumps(self.plan))
        for mutate in (lambda p:p.update(mode='LIVE'),lambda p:p.update(source_snapshot_date='2026-12-01'),
                       lambda p:p['jobs'].append(dict(p['jobs'][0],job_id='duplicate-request')),
                       lambda p:p['jobs'][0].update(operation=['club_players']),
                       lambda p:p['jobs'][0].update(job_id='NUL.log'),lambda p:p.update(cycle='CON')):
            self.plan=json.loads(json.dumps(original));mutate(self.plan);self.write_plan()
            with self.assertRaises(ValueError):c.prepare(self.plan_path,self.root/'refused')
            self.assertFalse((self.root/'refused').exists())

    def test_identity_mismatch_is_fatal_and_never_generates_release(self):
        class Bad(SDK):
            async def club_players(self,*args,**kwargs):return Model(dict(id='OTHER',players=[]))
        self.plan['jobs'].append(dict(job_id='squad-two',operation='club_players',id='985'));self.write_plan()
        with patch.object(c,'Transfermarkt',Bad),patch.object(c.tm,'RetainedReplay',return_value=Backend()):
            r=c.prepare(self.plan_path,self.root/'result')
        self.assertEqual([x['status'] for x in r['jobs']],['FATAL_ERROR','NOT_RUN_AFTER_FATAL_ERROR'])
        self.assertFalse(r['import_authorized']);self.assertEqual(r['release_actions_generated'],0)

    def test_cached_optional_404_gap_from_other_job_is_reported(self):
        class Optional(SDK):
            async def call(self,op,identity,season=None):
                await self.transport.handle_async_request(c.tm.httpx.Request('GET','https://'+c.tm.HOST+'/optional-shared'))
                return Model(dict(id=identity,**{c.METHODS[op]:[]},updated_at=STAMP.isoformat()))
        self.plan['jobs'].append(dict(job_id='squad-two',operation='club_players',id='985'));self.write_plan()
        with patch.object(c,'Transfermarkt',Optional),patch.object(c.tm,'RetainedReplay',return_value=Backend(response(404))):
            r=c.prepare(self.plan_path,self.root/'result')
        self.assertEqual([x['status'] for x in r['jobs']],['SDK_OBSERVATION_WITH_SOURCE_GAPS']*2)
        self.assertEqual([x['optional_http_not_found'] for x in r['jobs']],[1,1])
        self.assertEqual(r['jobs'][1]['request_cost']['cache_hits'],1)

    def test_existing_folder_and_foreign_cache_refused(self):
        with self.assertRaisesRegex(ValueError,'New owned'):c.prepare(self.plan_path,self.root)
        with self.assertRaisesRegex(ValueError,'Owned collection cache'):c.prepare(self.plan_path,self.root/'result',c.tm.wb.ROOT/'wrong-cache')
        self.assertFalse((self.root/'result').exists())

    def test_three_supported_operations_reach_explicit_list_models(self):
        self.plan['jobs']=[dict(job_id='clubs',operation='competition_clubs',id='GB1',season_id='2026'),
            dict(job_id='squad',operation='club_players',id='9510'),dict(job_id='history',operation='player_transfers',id='1061627')]
        self.write_plan();r=self.run_batch(Backend(response(),response(),response()))
        self.assertEqual(r['status'],'COMPLETE_OFFLINE_OBSERVATION_BATCH');self.assertEqual(r['requested_jobs'],3)
        for x in r['jobs']:self.assertEqual(x['status'],'VALID_EMPTY')

    def test_two_rosters_keep_distinct_source_identity_and_outputs(self):
        self.plan['jobs'].append(dict(job_id='squad-two',operation='club_players',id='985'));self.write_plan()
        r=self.run_batch(Backend(response(body=b'{"success":true,"data":[{"id":"7"}]}'),
            response(body=b'{"success":true,"data":[{"id":"8"}]}')))
        self.assertEqual(r['status'],'COMPLETE_OFFLINE_OBSERVATION_BATCH')
        first,second=[json.loads(Path(x['output']).read_bytes()) for x in r['jobs']]
        self.assertEqual((first['id'],second['id']),('9510','985'))
        self.assertEqual((first['players'][0]['id'],second['players'][0]['id']),('7','8'))
        self.assertEqual(r['request_cost']['upstream_attempts'],2)


if __name__=='__main__':unittest.main()
