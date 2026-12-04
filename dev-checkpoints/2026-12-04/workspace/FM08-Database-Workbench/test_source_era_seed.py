import copy
import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import source_era_seed as seed
import workbench as wb


class SourceEraSeedTests(unittest.TestCase):
    def test_candidate_schema_and_named_roles_refuse_before_native_context(self):
        folder=wb.HERE/'runs'/('seed-role-tests-'+uuid.uuid4().hex);folder.mkdir()
        roles=('overview','nations','registry','domestic','draw','bindings','teams')
        base=dict(schema=2,status='PASS_SOURCE_BOUND_INITIAL_SEASON_CANDIDATE_NOT_DEPLOYABLE',
            builder_sha256=wb.digest(Path(seed.si.__file__)),input_roles={k:str(folder/(k+'.json'))for k in roles},
            input_pins={str(folder/(k+'.json')):'a'*64 for k in roles})
        for case in ('legacy','missing_model','unknown_role','aliased_roles','wrong_pin_set'):
            r=copy.deepcopy(base)
            if case=='legacy':r['schema']=1
            elif case=='missing_model':r['input_roles'].pop('teams')
            elif case=='unknown_role':r['input_roles']['unused']='unexpected'
            elif case=='aliased_roles':r['input_roles']['teams']=r['input_roles']['overview']
            else:r['input_pins']['unexpected']='a'*64
            path=folder/(case+'.json');wb.dump_new(path,r)
            with self.subTest(case=case),patch.object(seed.si,'bind_context',side_effect=AssertionError('Must refuse before context')):
                with self.assertRaises(ValueError):seed.verify_candidate(path)

    @classmethod
    def setUpClass(cls):
        # Reuse the frozen reviewed pair graph; all replacement clubs/facts below are synthetic.
        profile=json.loads((wb.HERE/'runs/EXT_TARGET_TRANSFERGUARD_X54_V1_20261130-c.json').read_text(encoding='utf-8'))
        art=profile['active_artifacts']
        cls.template=json.loads(Path(art['SeedJson']['source_path']).read_text(encoding='utf-8-sig'))
        cls.native=Path(art['Seed']['source_path']).read_bytes()
        cls.xmls={u:Path(art['Cup:'+str(u)]['source_path']).read_bytes() for u in seed.CUPS}

    def fixture(self):
        era=dict(Schema=1,Policy='PRESERVE_SOURCE_ERA_V1',SourceDatabaseSha256='c'*64,NativeSeasonMappings={'2006':'2006/07','2007':'2007/08'})
        cups=[dict(CompetitionUid=u,TeamUids=list(range(80000000+i*36,80000000+(i+1)*36))) for i,u in enumerate(seed.CUPS)]
        rows=[dict(TeamUid=u,EffectiveTotalMilli=200000-(u-80000000)//2) for c in cups for u in c['TeamUids']]
        draw=dict(Schema=3,SourceEra=copy.deepcopy(era),Seasons=[dict(NativeSeason=y,Data=dict(SourceSeason=era['NativeSeasonMappings'][str(y)],Rows=copy.deepcopy(rows))) for y in (2006,2007)])
        domestic=dict(Schema=2,SourceEra=copy.deepcopy(era))
        slots=dict(Schema=1,Policy=seed.SLOT_POLICY,SourceEra=copy.deepcopy(era),NativeSeason=2006,Cups=cups)
        retained={r['TeamUid'] for r in rows}
        return copy.deepcopy(self.template),bytes(self.native),dict(self.xmls),draw,domestic,slots,retained

    def test_all_source_slots_exact_coefficients_graph_and_native_rows(self):
        args=self.fixture();before=copy.deepcopy(args);out,wire=seed.compile_seed(*args)
        self.assertEqual(args,before);self.assertEqual(len(wire),8256)
        self.assertEqual(set(out),{'Schema','Status','SourceEra','TechnicalBootstrap','Cups'})
        self.assertFalse(out['TechnicalBootstrap']['SportingSelection'])
        self.assertEqual(out['TechnicalBootstrap']['SourceSeason'],'2006/07')
        self.assertNotIn('PublishedTieSources',out);self.assertNotIn('UidCorrection',out)
        self.assertEqual(seed.graph(out,args[2]),dict(clubs=108,fixtures=396,base_year=2007))
        import struct
        for old,cup in zip(args[0]['Cups'],out['Cups']):
            self.assertEqual(old['PairTable'],cup['PairTable']);self.assertEqual(old['PairDecisions'],cup['PairDecisions'])
            for i,row in enumerate(cup['RankingRows']):
                self.assertEqual(row['TeamUid'],cup['SlotTeamUids'][i]);self.assertEqual(row['DisciplinePoints'],-1)
                self.assertEqual(row['CoefficientX1000'],200000-(row['TeamUid']-80000000)//2)
                self.assertEqual(row['CoefficientTieOrder'],i+1)
        self.assertEqual(struct.unpack_from('<3i',wire),(0x55534544,1,3))
        self.assertEqual(struct.unpack_from('<7i',wire,28),(0,)*7)

    def test_source_binding_unknown_policy_and_legacy_formats_refuse(self):
        for change in ('legacy_draw','legacy_domestic','wrong_source','wrong_map','policy','implicit','extra_field','bad_hash'):
            args=list(self.fixture())
            if change=='legacy_draw':args[3]['Schema']=2
            elif change=='legacy_domestic':args[4]['Schema']=1
            elif change=='wrong_source':args[5]['SourceEra']['SourceDatabaseSha256']='d'*64
            elif change=='wrong_map':args[5]['SourceEra']['NativeSeasonMappings']['2006']='2025/26'
            elif change=='policy':args[5]['Policy']='GUESS_CURRENT_CLUBS'
            elif change=='implicit':args[5].pop('SourceEra')
            elif change=='extra_field':args[5]['GuessMissing']=True
            else:
                for n in (3,4,5):args[n]['SourceEra']['SourceDatabaseSha256']='z'*64
            with self.subTest(change=change),self.assertRaises(ValueError):seed.compile_seed(*args)

    def test_missing_or_duplicate_slots_and_foreign_cohort_refuse(self):
        for change in ('missing','within_cup','across_cup','outside_retention','outside_draw','boolean_uid','boolean_year','future_year'):
            args=list(self.fixture());slots=args[5]['Cups']
            if change=='missing':slots.pop()
            elif change=='within_cup':slots[0]['TeamUids'][0]=slots[0]['TeamUids'][1]
            elif change=='across_cup':slots[1]['TeamUids'][0]=slots[0]['TeamUids'][0]
            elif change=='outside_retention':args[6].remove(slots[0]['TeamUids'][0])
            elif change=='outside_draw':args[3]['Seasons'][0]['Data']['Rows'].pop(0)
            elif change=='boolean_uid':slots[0]['TeamUids'][0]=True
            elif change=='boolean_year':args[5]['NativeSeason']=True
            else:args[5]['NativeSeason']=2008
            with self.subTest(change=change),self.assertRaises(ValueError):seed.compile_seed(*args)

    def test_native_json_and_coefficient_drift_refuse(self):
        for change in ('binary','truncated','old_coefficient','new_coefficient','new_duplicate','old_tie'):
            args=list(self.fixture())
            if change=='binary':args[1]=args[1][:-1]+b'\x01'
            elif change=='truncated':args[1]=args[1][:-4]
            elif change=='old_coefficient':args[0]['Cups'][0]['RankingRows'][0]['CoefficientX1000']+=1
            elif change=='old_tie':args[0]['Cups'][0]['RankingRows'][0]['CoefficientTieOrder']=1
            elif change=='new_duplicate':args[3]['Seasons'][0]['Data']['Rows'].append(args[3]['Seasons'][0]['Data']['Rows'][0])
            else:args[3]['Seasons'][0]['Data']['Rows'][0]['EffectiveTotalMilli']=2147483648
            with self.subTest(change=change),self.assertRaises(ValueError):seed.compile_seed(*args)

    def test_native_calendar_and_opponent_corruption_refuse(self):
        for change in ('xml','xml_count','epoch','opponent','matrix','self','played'):
            args=list(self.fixture());cup=args[0]['Cups'][0]
            if change=='xml':args[2][1301394]=args[2][1301394].replace(b'home_team="0"',b'home_team="1"',1)
            elif change=='xml_count':args[2][1301394]=args[2][1301394].replace(b'competition="1301394"',b'competition="1301396"',1)
            elif change=='epoch':args[2][1301394]=args[2][1301394].replace(b'year="2000"',b'year="1999"')
            elif change=='opponent':cup['RankingRows'][0]['OpponentUids'][0]=cup['SlotTeamUids'][0]
            elif change=='matrix':cup['PairTable'][0]*=-1
            elif change=='self':cup['PairTable'][0]=1
            else:cup['RankingRows'][0]['DisciplinePoints']=2
            with self.subTest(change=change),self.assertRaises(ValueError):seed.compile_seed(*args)


if __name__=='__main__':unittest.main()
