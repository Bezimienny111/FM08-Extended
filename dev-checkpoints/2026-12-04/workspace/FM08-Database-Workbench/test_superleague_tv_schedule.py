import copy
import unittest
import ext_profile
import superleague_tv_schedule as tv


class ScheduleTests(unittest.TestCase):
    def setUp(self):
        self.model=ext_profile.read_json(tv.MODEL);self.schedule=ext_profile.read_json(tv.SCHEDULE)
        self.teams=list(range(1,21))

    def plan(self,**kwargs):
        args=dict(world='fixture-world',season=2007,competition=1900000001,team_uids=self.teams,model=self.model,schedule=self.schedule)
        args.update(kwargs);return tv.plan(**args)

    def test_12monthly_exact_equal_pool_and_june_before_reset(self):
        r=self.plan();self.assertEqual(len(r['events']),240)
        self.assertEqual(r['total_obligations_gbp'],2128100000)
        club=[e for e in r['events'] if e['team_uid']==1]
        self.assertEqual(sum(e['amount_gbp'] for e in club),106405000)
        self.assertEqual([e['amount_gbp'] for e in club],[8867084]*4+[8867083]*8)
        self.assertEqual((club[0]['due'],club[-1]['due']),('2007-07-01','2008-06-01'))
        self.assertTrue(r['merit_pending']);self.assertEqual(r['native_credits'],0)

    def test_serialization_and_order_do_not_change_ids_but_world_or_season_do(self):
        import json
        a=self.plan();b=self.plan(team_uids=list(reversed(self.teams)))
        self.assertEqual(a,b);self.assertEqual(a,json.loads(json.dumps(a)))
        for change in [dict(world='other'),dict(season=2008),dict(competition=1900000002)]:
            self.assertNotEqual(a['season_key'],self.plan(**change)['season_key'])

    def test_final_merit_reconciles_pool_without_position_estimates(self):
        final=dict(completed=True,season=2007,competition_uid=1900000001,completed_on='2008-05-31',ordered_team_uids=self.teams)
        r=self.plan(final=final);self.assertEqual(len(r['events']),260)
        self.assertEqual(r['total_obligations_gbp'],2917700000)
        self.assertEqual(sum(e['amount_gbp'] for e in r['events'] if e['team_uid']==1),181605000)
        self.assertFalse(r['final_standings_runtime_verified'])

    def test_partial_unfinished_duplicate_or_wrong_season_table_refused(self):
        final=dict(completed=True,season=2007,competition_uid=1900000001,completed_on='2008-05-31',ordered_team_uids=self.teams)
        for change in [dict(completed=False),dict(season=2006),dict(ordered_team_uids=self.teams[:-1]),
                       dict(ordered_team_uids=[1]*20),dict(completed_on='2009-05-31')]:
            with self.assertRaises(ValueError):self.plan(final=dict(final,**change))

    def test_changed_money_or_schedule_and_bad_members_refused(self):
        model=copy.deepcopy(self.model);model['rows'][0]['annual_tv_gbp']+=1
        with self.assertRaises(ValueError):self.plan(model=model)
        with self.assertRaises(ValueError):self.plan(schedule=dict(self.schedule,equal_installments=10))
        for uids in [self.teams[:-1],[1]*20,[True]+self.teams[1:]]:
            with self.assertRaises(ValueError):self.plan(team_uids=uids)


if __name__=='__main__':unittest.main()
