import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import conversion_probe
import workbench as wb


class ProbeGuardTests(unittest.TestCase):
    def fixture(self,blocked):
        folder=wb.HERE/'runs'/('memory-probe-guard-'+uuid.uuid4().hex);folder.mkdir()
        profile=folder/'profile.json';wb.dump_new(profile,dict(profile_id='FIXTURE'))
        plan=folder/'plan.json';wb.dump_new(plan,dict(status='READ_ONLY_C03_REQUIREMENT_PLAN_NOT_APPLY_AUTHORIZATION',blocking_collisions=blocked,profile_id='FIXTURE',input_pins={str(profile):wb.digest(profile)},foreign_era_policy_sha256='0'*64))
        return folder,plan,profile

    def test_occupied_identity_blocks_before_source_read_or_output(self):
        folder,plan,profile=self.fixture(1)
        with patch.object(conversion_probe.ext_profile,'check',return_value=dict(profile_id='FIXTURE')):
            with self.assertRaisesRegex(ValueError,'Nonconflicting'):conversion_probe.probe(plan,profile,folder/'proof.json')
        self.assertFalse((folder/'proof.json').exists())

    def test_era_policy_change_refuses_before_source_read_or_output(self):
        folder,plan,profile=self.fixture(0)
        with patch.object(conversion_probe.ext_profile,'check',return_value=dict(profile_id='FIXTURE')):
            with self.assertRaisesRegex(ValueError,'era policy'):conversion_probe.probe(plan,profile,folder/'proof.json')
        self.assertFalse((folder/'proof.json').exists())


if __name__=='__main__':unittest.main()
