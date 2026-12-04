import unittest
from unittest.mock import patch
import superleague_activity_checks as activity


class ActivityBoundary(unittest.TestCase):
    def test_existing_output_refused_before_dependencies(self):
        with patch.object(activity,'checked_dependencies',side_effect=AssertionError('Must not read')):
            with self.assertRaisesRegex(ValueError,'New owned activity output'):
                activity.prepare(activity.wb.HERE/'runs')

    def test_unowned_output_refused_before_dependencies(self):
        with patch.object(activity,'checked_dependencies',side_effect=AssertionError('Must not read')):
            with self.assertRaisesRegex(ValueError,'New owned activity output'):
                activity.prepare(activity.wb.ROOT/'unadmitted-activity')

    def test_current_prior_abi_and_group_scope_pins(self):
        self.assertEqual(len(activity.checked_dependencies()),5)

    def test_current_owner_and_raw_abi_tampering_refused(self):
        digest=activity.wb.digest
        for suffix in ('SuperleagueRegistrationOwner.c','SuperleagueSeedingChecks.c'):
            with self.subTest(suffix=suffix),patch.object(activity.wb,'digest',side_effect=lambda p:'0'*64 if str(p).endswith(suffix) else digest(p)):
                with self.assertRaises(ValueError):activity.checked_dependencies()


if __name__=='__main__':unittest.main()
