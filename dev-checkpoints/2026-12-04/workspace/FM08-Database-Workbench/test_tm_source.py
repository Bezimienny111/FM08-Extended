import unittest
from pathlib import Path
from unittest.mock import patch
import tm_source as tm


class SdkBinding(unittest.TestCase):
    def test_exact_installed_sources_without_network(self):
        result=tm.checked_sdk()
        self.assertEqual((result['version'],result['python_files'],result['network_calls']),('5.0.0',66,0))
        self.assertFalse(result['live_pilot_approved'])

    def test_version_change_refused(self):
        version=tm.importlib.metadata.version
        with patch.object(tm.importlib.metadata,'version',side_effect=lambda name:'5.0.1' if name=='transfermarkt-api' else version(name)):
            with self.assertRaisesRegex(ValueError,'SDK version'):tm.checked_sdk()

    def test_current_source_and_retained_proof_tampering_refused(self):
        digest=tm.wb.digest
        for suffix in ('report.json','client.py'):
            with self.subTest(suffix=suffix),patch.object(tm.wb,'digest',side_effect=lambda p:'0'*64 if str(p).endswith(suffix) else digest(p)):
                with self.assertRaises(ValueError):tm.checked_sdk()

    def test_output_scope_before_sdk_access(self):
        with patch.object(tm,'checked_sdk',side_effect=AssertionError('Must not inspect SDK')):
            for output in (tm.wb.HERE/'runs',tm.wb.ROOT/'unadmitted-tm-report.json'):
                with self.subTest(output=output),self.assertRaisesRegex(ValueError,'New SDK preflight output'):
                    tm.prepare(output)

    def test_all_retained_raw_bodies_are_authenticated(self):
        fixture=tm.retained_http_fixture()
        self.assertEqual(fixture['total_responses'],60)
        self.assertEqual(fixture['network_calls'],0)
        self.assertTrue(any('/transfer/history/player/' in r['url'] for r in fixture['responses']))

    def test_retained_manifest_and_body_tampering_refused(self):
        digest=tm.wb.digest
        with patch.object(tm.wb,'digest',side_effect=lambda p:'0'*64 if str(p).endswith('http-requests.json') else digest(p)):
            with self.assertRaisesRegex(ValueError,'HTTP manifest'):tm.retained_http_fixture()
        read=Path.read_bytes
        with patch.object(Path,'read_bytes',autospec=True,side_effect=lambda p:b'' if str(p).endswith('.body') else read(p)):
            with self.assertRaisesRegex(ValueError,'response body'):tm.retained_http_fixture()


if __name__=='__main__':unittest.main()
