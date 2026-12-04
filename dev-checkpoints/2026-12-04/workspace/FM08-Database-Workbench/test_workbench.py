"""Persistent isolated fixtures: intentionally no TemporaryDirectory cleanup."""
import json
from pathlib import Path
import uuid
import unittest
import workbench as wb


class WorkbenchTests(unittest.TestCase):
    def test_source_admission_and_changes(self):
        folder = wb.HERE/'runs'/('test-'+uuid.uuid4().hex)/'TEST_X54'
        folder.mkdir(parents=True)
        for name in wb.REQUIRED:
            (folder/name).write_bytes(b'fixture')
        evidence = dict(Findings=[dict(Database='TEST_X54', CurrentServerSHA256=wb.digest(folder/'server_db.dat'))])
        self.assertEqual(wb.source_record(folder,evidence)['source_status'], 'MATCHES_POST_SI_SERVER_EVIDENCE')
        (folder/'server_db.dat').write_bytes(b'changed')
        self.assertEqual(wb.source_record(folder,evidence)['source_status'], 'REFUSED_SOURCE_EVIDENCE_MISMATCH')
        self.assertEqual(wb.source_record(folder,dict(Findings=[]))['source_status'], 'REFUSED_SOURCE_EVIDENCE_MISMATCH')

    def test_missing_required(self):
        folder = wb.HERE/'runs'/('test-'+uuid.uuid4().hex)/'TEST_X54'
        folder.mkdir(parents=True)
        row = wb.source_record(folder,dict(Findings=[]))
        self.assertEqual(set(row['required_missing']),set(wb.REQUIRED))

    def test_report_never_overwrites(self):
        folder = wb.HERE/'runs'/('test-'+uuid.uuid4().hex)
        folder.mkdir(parents=True)
        path=folder/'report.json'
        wb.dump_new(path,dict(original=True))
        with self.assertRaises(FileExistsError):
            wb.dump_new(path,dict(original=False))
        self.assertTrue(json.loads(path.read_text(encoding='utf-8'))['original'])

    def test_deletion_scan(self):
        self.assertTrue(wb.DELETION.search('File.'+'Delete(path);'))
        self.assertTrue(wb.DELETION.search('shutil.'+'rmtree(path)'))
        self.assertFalse(wb.DELETION.search('remove_record_from_roster(person)'))
        self.assertFalse(wb.DELETION.search('roster.Remove(person);'))


if __name__=='__main__':
    unittest.main()
