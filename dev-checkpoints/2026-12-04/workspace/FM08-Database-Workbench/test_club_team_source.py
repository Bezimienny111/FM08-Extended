import copy
import struct
import unittest
from unittest.mock import patch
from pathlib import Path
import json
import uuid
import family_team_tail as tail
import club_team_source as source


class FamilyTeamSuffixTests(unittest.TestCase):
    def row(self):
        return dict(TeamIndices=[200,3],OpaqueReferenceRowsHex=['0102030405060708'],
            OpaqueTripleReferenceRowsHex=['11'*14],OpaqueFlagsHex='22'*17,OpaqueKitRowsHex=['33'*20])

    def test_complete_inverse_preserves_order_and_every_opaque_byte(self):
        row=self.row();raw=tail.encode(row);self.assertEqual(tail.decode(raw),row)
        self.assertEqual(tail.encode(tail.decode(raw)),raw)
        empty=dict(row,TeamIndices=[],OpaqueReferenceRowsHex=[],OpaqueTripleReferenceRowsHex=[],OpaqueKitRowsHex=[])
        self.assertEqual(len(tail.encode(empty)),22);self.assertEqual(tail.decode(tail.encode(empty)),empty)

    def test_truncation_extra_bytes_invalid_signed_counts_and_duplicate_teams_refuse(self):
        raw=tail.encode(self.row())
        changes=[raw[:i]for i in(0,21,30,len(raw)-1)]+[raw+b'\0']
        for at in(0,9):
            bad=bytearray(raw);bad[at]=128;changes.append(bytes(bad))
        bad=bytearray(raw);struct.pack_into('<i',bad,5,200);changes.append(bytes(bad))
        bad=bytearray(raw);struct.pack_into('<i',bad,1,-1);changes.append(bytes(bad))
        for changed in changes:
            with self.subTest(length=len(changed)),self.assertRaises(ValueError):tail.decode(changed)

    def test_invalid_inverse_field_sizes_refuse(self):
        row=self.row()
        for changed in(dict(row,OpaqueFlagsHex='00'),dict(row,OpaqueReferenceRowsHex=['00']),
            dict(row,OpaqueTripleReferenceRowsHex=['00']),dict(row,OpaqueKitRowsHex=['00']),dict(row,TeamIndices=[True])):
            with self.assertRaises(ValueError):tail.encode(changed)

    def test_first_team_is_exact_source_slot_not_sorted_uid_or_parent_guess(self):
        teams={200:dict(TeamUid=999,FamilyIndex=4,ClubUid=88,StoredTeamKind=0),3:dict(TeamUid=2,FamilyIndex=4,ClubUid=88,StoredTeamKind=3)}
        row=source.join_club(4,88,[200,3],teams)
        self.assertEqual(row['SourceFirstTeamUid'],999);self.assertEqual([r['TeamUid']for r in row['SourceTeamSlots']],[999,2])
        self.assertIsNone(row['RuntimeFirstTeamUid']);self.assertFalse(row['UefaEligibilityApproved'])

    def test_missing_first_entry_is_retained_and_never_replaced_by_later_known_team(self):
        teams={3:dict(TeamUid=2,FamilyIndex=4,ClubUid=88,StoredTeamKind=0)}
        row=source.join_club(4,88,[200,3],teams)
        self.assertEqual(len(row['SourceTeamSlots']),2);self.assertIsNone(row['SourceFirstTeamUid']);self.assertTrue(row['Reviews'])
        self.assertEqual(row['SourceFirstTeamIndex'],200)
        with self.assertRaises(ValueError):source.join_club(5,88,[3],teams)

    def test_serialized_byte_sign_extends_without_claiming_runtime_observation(self):
        teams={1:dict(TeamUid=22,FamilyIndex=4,ClubUid=88,StoredTeamKind=255)}
        row=source.join_club(4,88,[1],teams)
        self.assertEqual(row['SourceTeamSlots'][0]['SerializedNativeTypeSigned'],-1)
        self.assertIn('NOT_OBSERVED_RUNTIME',row['EvidenceLevel'])

    def test_report_load_rebuilds_every_source_field_and_refuses_forgery_or_other_source(self):
        root=source.wb.HERE/'runs'/('club-team-test-'+uuid.uuid4().hex);root.mkdir()
        row=dict(schema=1,status='SOURCE_ORDERED_CLUB_TEAM_LISTS_NOT_RUNTIME_ALLOCATION_OR_WRITE_ADMISSION',
            source_files={'source':'one'},source_code_pins={str(Path(source.__file__)):source.wb.digest(Path(source.__file__))},
            model='source-model',rows=[dict(SourceFirstTeamUid=99)])
        path=root/'report.json';source.wb.dump_new(path,row)
        with patch.object(source,'projection',return_value=row)as rebuild:
            self.assertEqual(source.load(path,{'source':'one'}),row);rebuild.assert_called_once_with('source-model')
        bad=copy.deepcopy(row);bad['rows'][0]['SourceFirstTeamUid']=55;forged=root/'forged.json';source.wb.dump_new(forged,bad)
        with patch.object(source,'projection',return_value=row),self.assertRaises(ValueError):source.load(forged,{'source':'one'})
        with self.assertRaises(ValueError):source.load(path,{'source':'other'})


if __name__=='__main__':unittest.main()
