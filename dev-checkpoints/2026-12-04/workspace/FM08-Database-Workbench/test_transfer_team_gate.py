import json
from pathlib import Path
import unittest
from unittest.mock import patch
import uuid
import transfer_team_gate as gate
import workbench as wb


class DestinationGateTests(unittest.TestCase):
    def test_return_transfer_new_loan_checks_both_new_destination_roles(self):
        action=dict(action_id='three-steps',operation='loan-return-transfer-loan',uid=1,expected_owner_uid=100,target_uid=300,owner_target_uid=200)
        self.assertEqual(gate.destinations([action]),[
            dict(action_id='three-steps',field='target_uid',role='BORROWER_TEAM_TARGET',team_uid=300),
            dict(action_id='three-steps',field='owner_target_uid',role='CONTRACT_OWNER_TARGET',team_uid=200)])
        for field in ('target_uid','owner_target_uid'):
            with self.assertRaises(ValueError):gate.destinations([dict(action,**{field:True})])

    def test_exact_action_field_roles_no_old_owner_or_parent_substitution(self):
        actions=[dict(action_id='move',operation='transfer-loan',uid=1,target_uid=300,owner_target_uid=200,expected_owner_uid=100),
            dict(action_id='manager',operation='manager',uid=2,target_uid=200),dict(action_id='return',operation='loan-return',uid=3,expected_owner_uid=400)]
        self.assertEqual(gate.destinations(actions),[
            dict(action_id='move',field='target_uid',role='BORROWER_TEAM_TARGET',team_uid=300),
            dict(action_id='move',field='owner_target_uid',role='CONTRACT_OWNER_TARGET',team_uid=200),
            dict(action_id='manager',field='target_uid',role='MANAGER_TEAM_TARGET',team_uid=200)])
        for value in (True,0,-1,'200'):
            with self.assertRaises(ValueError):gate.destinations([dict(action_id='bad',operation='transfer',target_uid=value)])

    def test_source_path_must_match_before_selection_or_list_read(self):
        folder=wb.HERE/'runs'/('destination-unit-'+uuid.uuid4().hex);folder.mkdir();model=folder/'model.json'
        wb.dump_new(model,dict(binding=dict(source=str(folder/'other-source'))))
        with patch.object(gate.source_gate,'checked',side_effect=AssertionError('Wrong source must refuse first')):
            with self.assertRaisesRegex(ValueError,'another source path'):
                gate.bind(model,folder/'source',{},[dict(action_id='a',operation='transfer',target_uid=123)])
        with self.assertRaises(ValueError):gate.bind(model,folder,{},[dict(action_id='a',operation='release')])

    def test_native_binding_uses_distinct_club_team_and_complete_list_frames(self):
        folder=wb.HERE/'runs'/('destination-unit-'+uuid.uuid4().hex);folder.mkdir();model=folder/'model.json'
        wb.dump_new(model,dict(binding=dict(source=str(folder/'source'))))
        teams={200:dict(TeamUid=200,ClubUid=90,TeamIndex=7,FamilyIndex=4)}
        family=dict(ClubIndex=4,ClubUid=90,RecordStart=100,RecordFooter=200,ListOffset=170,Ignored='not native input')
        lists=dict(source_files={'source':'pin'},table=dict(CountOffset=10,EndOffset=208),rows=[family])
        actions=[dict(action_id='a',operation='transfer',target_uid=200),dict(action_id='b',operation='manager',target_uid=200)]
        with patch.object(gate.source_gate,'checked',return_value=({'source':'verified','model_sha256':wb.digest(model)},teams))as checked,patch.object(gate.source_lists,'projection',return_value=lists):
            binding=gate.bind(model,folder/'source',lists['source_files'],actions)
        checked.assert_called_once_with(model.resolve(),lists['source_files'],[200])
        self.assertEqual(binding['native']['references'][0]['club_uid'],90)
        self.assertEqual(binding['native']['references'][0]['team_index'],7)
        self.assertEqual([r['action_id']for r in binding['native']['references']],['a','b'])
        self.assertNotIn('Ignored',binding['native']['family_table']['rows'][0]);self.assertFalse(binding['runtime_eligibility_approved'])

    def test_warm_frames_are_immutable_and_never_bypass_source_verification(self):
        folder=wb.HERE/'runs'/('destination-unit-'+uuid.uuid4().hex);folder.mkdir();model=folder/'model.json'
        wb.dump_new(model,dict(binding=dict(source=str(folder/'source'))))
        teams={200:dict(TeamUid=200,ClubUid=90,TeamIndex=7,FamilyIndex=4)}
        family=dict(ClubIndex=4,ClubUid=90,RecordStart=100,RecordFooter=200,ListOffset=170)
        lists=dict(source_files={},table=dict(CountOffset=10,EndOffset=208),rows=[family])
        # A real checked binding includes the model digest; distinct fixtures never share it.
        source_binding=dict(model_sha256=wb.digest(model))
        actions=[dict(action_id='a',operation='transfer',target_uid=200)]
        with patch.object(gate.source_gate,'checked',return_value=(source_binding,teams)),patch.object(gate.source_lists,'projection',return_value=lists)as projection:
            first=gate.bind(model,folder/'source',{},actions);first['native']['family_table']['rows'][0]['ClubUid']=999
            second=gate.bind(model,folder/'source',{},actions)
            self.assertEqual(second['native']['family_table']['rows'][0]['ClubUid'],90);projection.assert_called_once()
        with patch.object(gate.source_gate,'checked',side_effect=ValueError('Source changed')):
            with self.assertRaisesRegex(ValueError,'Source changed'):gate.bind(model,folder/'source',{},actions)

    def test_missing_or_changed_gate_refuses_reuse(self):
        with self.assertRaises(ValueError):gate.restore(None,'source',{},[])
        binding=dict(model='model')
        with patch.object(gate,'bind',return_value=dict(model='changed',native={})):
            with self.assertRaisesRegex(ValueError,'changed'):gate.restore(binding,'source',{},[])


if __name__=='__main__':unittest.main()
