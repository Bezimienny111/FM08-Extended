from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import conversion_assets as assets
import workbench as wb


class AssetTests(unittest.TestCase):
    def fixture(self):
        root=wb.HERE/'runs'/('assets-unit-'+uuid.uuid4().hex)
        for mode in ('modern','stock'):
            for name in assets.REQUIRED:
                path=root/mode/name;path.parent.mkdir(parents=True,exist_ok=True)
                path.write_bytes(('SYNTHETIC_GAME'if name=='fm.exe'else mode+'/'+name).encode())
        original={n:wb.digest(root/'stock'/n) for n in assets.EFA}
        return root,original,wb.digest(root/'modern/fm.exe'),wb.digest(root/'modern'/assets.EFA[1])

    def test_exact_footprint_ignores_unrelated_workspace_files_and_binds_both_modes(self):
        root,original,game,resource=self.fixture();(root/'stock/unrelated-not-an-asset.txt').write_bytes(b'PRIVATE OTHER WORK')
        result=assets.plan(root/'modern',root/'stock',game,resource,original)
        self.assertEqual(set(result['modern']),assets.REQUIRED);self.assertEqual(set(result['modern']),set(result['stock']))
        self.assertNotIn('unrelated-not-an-asset.txt',result['stock'])

    def test_missing_or_changed_stock_and_modern_identity_refuses(self):
        root,original,game,resource=self.fixture()
        for g,res,o in (('0'*64,resource,original),(game,'0'*64,original),(game,resource,{n:'0'*64 for n in original})):
            with self.assertRaises(ValueError):assets.plan(root/'modern',root/'stock',g,res,o)
        (root/'stock/fm.exe').write_bytes(b'UNSUPPORTED')
        with self.assertRaisesRegex(ValueError,'stock EXE'):assets.plan(root/'modern',root/'stock',game,resource,original)

    def test_nonowned_output_rejected_before_binding_or_copy(self):
        with patch.object(assets.binding,'verify') as check:
            with self.assertRaises(ValueError):assets.prepare('unused','unused','unused',wb.ROOT/'Dane/db/UNCREATED_ASSETS')
            check.assert_not_called()


if __name__=='__main__':unittest.main()
