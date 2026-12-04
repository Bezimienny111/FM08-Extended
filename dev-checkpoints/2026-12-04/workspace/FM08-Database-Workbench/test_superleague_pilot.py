import copy
import unittest
import xml.etree.ElementTree as ET
import superleague_pilot as pilot


class PilotDraftTests(unittest.TestCase):
    def policy(self):
        p = dict(schema=1, divisions=1, teams=20, round_robin_legs=2, matchdays=38,
                 promotion=False, relegation=False, official_competitions_other_than_superleague=False,
                 uefa_competitions=False, national_team_competitions=False,
                 club_selection=dict(team_uids=list(range(1,21))))
        p['leagues'] = [dict(parallel_level=0, team_uids=list(range(1,21)),
                            **{k:p[k] for k in ['teams','round_robin_legs','matchdays','promotion','relegation']})]
        return p

    def test_complete_double_round_model_and_every_matchday(self):
        uids = list(range(1, 21)); games = pilot.fixture_model(uids)
        pilot.validate_model(games, uids)
        self.assertEqual(len(games), 380)
        for uid in uids:
            self.assertEqual(sum(g['home_uid']==uid for g in games), 19)
            self.assertEqual(sum(g['away_uid']==uid for g in games), 19)

    def test_model_rejects_duplicates_missing_round_and_repeated_team(self):
        with self.assertRaises(ValueError): pilot.fixture_model([1]*20)
        with self.assertRaises(ValueError): pilot.fixture_model(list(range(20)))
        games = pilot.fixture_model(list(range(1,21)))
        with self.assertRaises(ValueError): pilot.validate_model(games[:-1], list(range(1,21)))
        games[0]['model_round'] = 2
        with self.assertRaises(ValueError): pilot.validate_model(games, list(range(1,21)))

    def test_fragment_has_no_inherited_movements_playoffs_money_or_calendar(self):
        root = ET.fromstring(pilot.stage_fragment(1900000001))
        self.assertEqual(root.attrib, dict(id='leag', index='0', type='league'))
        self.assertEqual(root.find("integer[@id='number_teams']").get('value'), '20')
        self.assertEqual(root.find("integer[@id='number_rounds']").get('value'), '2')
        self.assertEqual(root.find("list[@id='teams']/record/integer[@id='competition']").get('value'), '1900000001')
        self.assertEqual({n.get('id') for n in root}, {'teams','number_teams','number_rounds','sort_rules','top_team_are_champions'})
        for uid in [-1, 0, 2147483648, True]:
            with self.assertRaises(ValueError): pilot.stage_fragment(uid)

    def test_policy_refuses_tiers_movements_and_mismatched_membership(self):
        p = self.policy(); pilot.policy_check(p)
        for key in ['promotion', 'relegation', 'uefa_competitions', 'national_team_competitions']:
            changed = copy.deepcopy(p); changed[key] = True
            with self.assertRaises(ValueError): pilot.policy_check(changed)
        changed = copy.deepcopy(p); changed['leagues'][0]['parallel_level'] = 1
        with self.assertRaises(ValueError): pilot.policy_check(changed)
        changed = copy.deepcopy(p); changed['leagues'][0]['team_uids'] = list(range(2,22))
        with self.assertRaises(ValueError): pilot.policy_check(changed)


if __name__ == '__main__': unittest.main()
