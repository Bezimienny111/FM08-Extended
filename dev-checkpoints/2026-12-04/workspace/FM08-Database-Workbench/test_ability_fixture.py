import unittest
import ability_fixture as af
import batch_plan as bp


class AbilityTests(unittest.TestCase):
    def action(self):return dict(action_id='technical-ability',uid=123,expected_ca=120,expected_pa=150,ca=125,pa=160,effective_date_fm='2007-07-01')
    def preview(self):return dict(player=dict(UID='123',CA='120',PA='150'),retirement=['unchanged'],all_loans=['unchanged'])

    def test_exact_two_word_scope_and_no_employment_mutation(self):
        af.preflight(self.preview(),self.action())
        a=dict(self.action(),operation='ability',depends_on=[])
        bp.preflight(self.preview(),a)
        after=bp.projected_after(self.preview(),a)
        self.assertEqual((after['ca'],after['pa']),(125,160));self.assertEqual(after['wages'],'UNCHANGED')
        self.assertFalse(after['person_created'])

    def test_invalid_ranges_booleans_and_positive_inverse_refused(self):
        for change in [dict(ca=True),dict(ca=201),dict(pa=-11),dict(ca=161,pa=160),dict(expected_ca=201)]:
            with self.assertRaises(ValueError):af.validate(dict(self.action(),**change))
        for pa in [0,-1,-10]:af.validate(dict(self.action(),pa=pa))
        af.validate(dict(self.action(),expected_ca=151,expected_pa=150)) # Explicit repair may fix an inconsistent old pair.

    def test_stale_source_and_unrequested_fields_refused(self):
        with self.assertRaises(ValueError):af.preflight(self.preview(),dict(self.action(),expected_ca=119))
        with self.assertRaises(ValueError):af.preflight(self.preview(),dict(self.action(),uid=124))
        with self.assertRaises(ValueError):af.validate(dict(self.action(),weekly_wage=10))
        with self.assertRaises(ValueError):af.validate(dict(self.action(),effective_date_fm='2200-01-01'))

    def test_same_uid_two_actions_still_requires_chronological_planner(self):
        a=dict(self.action(),operation='ability',depends_on=[])
        self.assertEqual(bp.ordered_actions([a]),[a])
        with self.assertRaises(ValueError):bp.ordered_actions([a,dict(a,action_id='other')])


if __name__=='__main__':unittest.main()
