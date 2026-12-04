import copy
import unittest
from unittest.mock import patch
import consumer_closure as closure


class ConsumerClosureTests(unittest.TestCase):
    def origin(self):return dict(status=closure.STATUS,source_pins={name:'a'*64 for name in closure.SOURCES})

    def test_only_backend_producer_changes_can_reuse_runtime(self):
        original=self.origin()
        def digest(path):return 'b'*64 if path.name in ('source_era_seed.py','test_source_era_seed.py')else'a'*64
        with patch.object(closure.wb,'digest',side_effect=digest):
            self.assertEqual(set(closure.unchanged_runtime(original)),closure.PRODUCERS)
        with patch.object(closure.wb,'digest',return_value='b'*64):
            with self.assertRaisesRegex(ValueError,'Runtime/checker source changed'):closure.unchanged_runtime(original)
        bad=copy.deepcopy(original);bad['source_pins'].pop('runtime/SourceEra/UefaPrivateProgram.cs')
        with self.assertRaises(ValueError):closure.unchanged_runtime(bad)

    def test_each_source_and_native_season_must_be_present_once(self):
        rows=[dict(variant=v,native_season=y)for v in ('CLASSIC','EXT')for y in (2006,2007)]
        closure.seed_matrix(rows)
        for bad in (rows[:-1],rows+rows[:1],rows[:3]+[rows[0]],[dict(r,variant='UNKNOWN')for r in rows]):
            with self.subTest(rows=bad),self.assertRaises(ValueError):closure.seed_matrix(bad)


if __name__=='__main__':unittest.main()
