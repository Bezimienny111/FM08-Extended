from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import verify_conversion_stage as verify
import workbench as wb


class ReadbackGuardTests(unittest.TestCase):
    def fixture(self):
        run=wb.HERE/'runs'/('readback-guard-'+uuid.uuid4().hex);run.mkdir();source=run/'source';source.mkdir();candidate=run/'CandidateEXT';candidate.mkdir()
        (source/'people_db.dat').write_bytes(b'source');(candidate/'people_db.dat').write_bytes(b'candidate')
        wb.dump_new(run/'COPY_PROOF.json',dict(source=str(source),destination=str(candidate),status='TECHNICAL_EXT_COPY_WRITTEN_NATIVE_READBACK_PENDING',source_files=wb.inventory(source),output_files=wb.inventory(candidate)))
        return run,source,candidate

    def test_changed_candidate_is_refused_before_native_parser(self):
        run,source,candidate=self.fixture();(candidate/'people_db.dat').write_bytes(b'altered')
        with patch.object(verify.native_export,'export') as reader:
            with self.assertRaisesRegex(ValueError,'copy changed'):verify.verify(run,run/'unused-baseline')
            reader.assert_not_called()
        self.assertFalse((run/'RESULT.json').exists());self.assertEqual((source/'people_db.dat').read_bytes(),b'source')

    def test_changed_source_is_refused_before_native_parser(self):
        run,source,candidate=self.fixture();(source/'people_db.dat').write_bytes(b'altered')
        with patch.object(verify.native_export,'export') as reader:
            with self.assertRaisesRegex(ValueError,'Source or'):verify.verify(run,run/'unused-baseline')
            reader.assert_not_called()
        self.assertFalse((run/'RESULT.json').exists());self.assertEqual((candidate/'people_db.dat').read_bytes(),b'candidate')


if __name__=='__main__':unittest.main()
