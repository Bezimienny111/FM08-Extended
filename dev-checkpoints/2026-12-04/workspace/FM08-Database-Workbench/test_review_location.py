import copy
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import review_location as location
import conversion_finalize as cf
import workbench as wb


class ReviewLocationTests(unittest.TestCase):
    def fixture(self):
        folder=wb.HERE/'runs'/('review-location-unit-'+uuid.uuid4().hex);private=folder/'private';private.mkdir(parents=True)
        target=private/'database/OwnedEXT';target.mkdir(parents=True);root=folder/'mock-normal-db';root.mkdir()
        old=dict(status='PREPARED_ISOLATED_SI_REVIEW_NATIVE_IDENTITY_NOT_SI_OR_RUNTIME_ADMITTED',database=str(target),source='PROTECTED',
            pre_si_files={'server_db.dat':{'sha256':'a'*64}},builder_sha256='OLD_EXACT_PRODUCER')
        origin=private/'REVIEW.json';wb.dump_new(origin,old)
        new=copy.deepcopy(old);new['database']=str(root/'OwnedEXT');new['builder_sha256']=wb.digest(Path(cf.__file__))
        new['si_location_copy']=dict(status=location.STATUS,origin_review=str(origin),origin_review_sha256=wb.digest(origin),
            user_statement='SYNTHETIC UNIT COPY REQUEST,not SI-save acceptance',byte_exact_copy_observed=False)
        return folder,root,new

    def test_exact_copy_location_preserves_original_policy_without_si_acceptance(self):
        folder,root,new=self.fixture()
        with patch.object(location,'normal_root',return_value=root):old=location.validate(folder/'adopted/REVIEW.json',new)
        self.assertEqual(old['source'],new['source']);self.assertNotIn('SiVerified',new)
        self.assertEqual(new['si_location_copy']['status'],location.STATUS)

    def test_wrong_target_source_inventory_and_missing_request_refuse(self):
        for case in ('other_folder','protected_source','inventory','source','no_statement','origin_sha'):
            folder,root,r=self.fixture()
            if case=='other_folder':r['database']=str(folder/'outside/OwnedEXT')
            elif case=='protected_source':r['database']=str(root/'TEST_X54')
            elif case=='inventory':r['pre_si_files']={}
            elif case=='source':r['source']='OTHER_SOURCE'
            elif case=='no_statement':r['si_location_copy']['user_statement']=''
            else:r['si_location_copy']['origin_review_sha256']='0'*64
            with self.subTest(case=case),patch.object(location,'normal_root',return_value=root):
                with self.assertRaises(ValueError):location.validate(folder/'adopted/REVIEW.json',r)


if __name__=='__main__':unittest.main()
