from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import runtime_pair_checks as rp
import workbench as wb


class RuntimePairGuardTests(unittest.TestCase):
    def fixture(self):
        root=wb.HERE/'runs'/('runtime-pair-unit-'+uuid.uuid4().hex);root.mkdir();package=root/'package';(package/'native').mkdir(parents=True)
        build=root/'native-build';build.mkdir();(package/'native/Fm08UefaDraw.dll').write_bytes(b'OWNED_FAKE_NATIVE_DO_NOT_RUN');(build/'Fm08UefaDraw.dll').write_bytes(b'OWNED_FAKE_NATIVE_DO_NOT_RUN')
        (build/'example.obj').write_bytes(b'OWNED_FAKE_OBJECT_DO_NOT_RUN');(root/'controller.dll').write_bytes(b'OWNED_FAKE_CONTROLLER_DO_NOT_RUN')
        (root/'rates.json').write_bytes(b'OWNED_FAKE_RATES');(root/'approval.json').write_bytes(b'OWNED_FAKE_APPROVAL')
        baseline=dict(NativeBuild=str(build),NativeDllSha256=wb.digest(build/'Fm08UefaDraw.dll'),RatesSha256=wb.digest(root/'rates.json'),ApprovalSha256=wb.digest(root/'approval.json'),FinancialMemoryCorrection=dict(ChangedNativeObjects={'example.obj':wb.digest(build/'example.obj')},UnchangedNativeObjects={},Sources={}))
        proof=package/'runtime-binding-proof.json';wb.dump_new(proof,baseline)
        target=dict(active_artifacts={'ModernMoney:Rates':dict(source_path=str(root/'rates.json')),'ModernMoney:Approval':dict(source_path=str(root/'approval.json'))})
        return root,package,build,proof,baseline,target

    def test_mismatched_baseline_native_object_and_policy_refuse_before_build(self):
        for change in ('proof','native','object','rates'):
            root,package,build,proof,baseline,target=self.fixture();original_proof=wb.digest(proof)
            if change=='proof':proof.write_bytes(proof.read_bytes()+b' ')
            elif change=='native':(package/'native/Fm08UefaDraw.dll').write_bytes(b'CHANGED_FAKE_NATIVE')
            elif change=='object':(build/'example.obj').write_bytes(b'CHANGED_FAKE_OBJECT')
            else:(root/'rates.json').write_bytes(b'CHANGED_FAKE_POLICY')
            output=root/'output'
            with patch.object(rp,'BASE_PACKAGE',package),patch.object(rp,'BASE_PROOF_SHA',original_proof),patch.object(rp.final,'checked_consumer',return_value={'controller':str(root/'controller.dll')}),patch.object(rp.ep,'check',return_value=target),patch.object(rp,'run') as runner:
                with self.subTest(change=change),self.assertRaises(ValueError):rp.check(root/'consumer.json',root/'profile.json',output)
                runner.assert_not_called()
            self.assertFalse(output.exists())


if __name__=='__main__':unittest.main()
