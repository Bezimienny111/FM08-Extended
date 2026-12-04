import unittest
import superleague_tv as tv


class TvProposalTests(unittest.TestCase):
    def facts(self):
        return dict(schema=1,currency='GBP',clubs=20,season='2025/26',published_precision_gbp=100000,
                    uk_equal_pool_gbp=638000000,uk_facility_pool_gbp=360100000,uk_merit_pool_gbp=360100000,
                    international_equal_pool_gbp=1130000000,international_merit_pool_gbp=429500000,
                    commercial_pool_gbp=224000000,total_central_pool_gbp=3141700000)

    def test_pool_preserved_over_signed_int32_zero_match_bonus_and_commercial_excluded(self):
        r=tv.propose(self.facts())
        self.assertEqual(r['total_tv_pool_gbp'],2917700000)
        self.assertEqual(sum(x['annual_tv_gbp'] for x in r['rows']),2917700000)
        self.assertEqual(r['rows'][0]['annual_tv_gbp'],181605000)
        self.assertEqual(r['rows'][-1]['annual_tv_gbp'],110165000)
        self.assertTrue(all(x['win_draw_bonus_gbp']==0 for x in r['rows']))
        self.assertFalse(r['runtime_ready']);self.assertEqual(r['native_credits'],0)

    def test_residuals_are_deterministic_and_no_float_money(self):
        self.assertEqual(tv.allocate(11,[1,1,1]),[4,4,3])
        self.assertEqual(sum(tv.allocate(13,[3,2,1])),13)
        for value in [-1,1.2,True]:
            with self.assertRaises(ValueError):tv.allocate(value,[1])

    def test_mismatched_components_currency_and_club_count_refused(self):
        for extra in [dict(total_central_pool_gbp=1),dict(currency='EUR'),dict(clubs=80),dict(uk_equal_pool_gbp=638.0)]:
            with self.assertRaises(ValueError):tv.propose(dict(self.facts(),**extra))


if __name__=='__main__':unittest.main()
