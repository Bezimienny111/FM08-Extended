"""Output ownership guards run before compiler/source access."""
import unittest
import superleague_owner_checks as checks


class OwnerOutput(unittest.TestCase):
    def test_existing_output_refused(self):
        with self.assertRaisesRegex(ValueError,'New owned registration-owner output'):
            checks.prepare(checks.wb.HERE/'runs')

    def test_external_output_refused(self):
        with self.assertRaisesRegex(ValueError,'New owned registration-owner output'):
            checks.prepare(checks.wb.ROOT/'unadmitted-owner-output')


if __name__=='__main__':unittest.main()
