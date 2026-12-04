import copy
import unittest
from unittest.mock import patch
import team_identity as ti
import queue_view as qv


class TeamIdentityTests(unittest.TestCase):
    def source_fixture(self):
        import club_team_source as source
        rows=[]
        for index,uid,kind in ((7,200,0),(3,100,255)):
            row=ti.classify(uid,club=90,file_tag=10)
            row.update(TeamIndex=index,FamilyIndex=4,StoredTeamKind=kind);rows.append(row)
        club=source.join_club(4,90,[7,3],{r['TeamIndex']:r for r in rows})
        return rows,[club]

    def test_source_structure_preserves_recorded_order_and_runtime_unknown(self):
        rows,clubs=self.source_fixture();before=copy.deepcopy(rows)
        result=ti.attach_source_structure(rows,clubs)
        self.assertEqual(rows,before)
        self.assertEqual(result[0]['SourceStructure']['ClubFirstTeamUid'],200)
        self.assertEqual(result[1]['SourceStructure']['Relationship'],'NON_FIRST_TEAM')
        self.assertEqual(result[1]['SourceStructure']['SerializedNativeTypeSigned'],-1)
        for row in result:
            self.assertIsNone(row['UefaSeniorFirstEligible']);self.assertIsNone(row['NativeTeamType'])
            self.assertIsNone(row['ClubFirstTeamUid']);self.assertFalse(row['SourceStructure']['RuntimeObserved'])
        result[0]['SourceStructure']['Reviews'].append('caller')
        self.assertEqual(clubs[0]['Reviews'],[])

    def test_source_structure_refuses_order_type_identity_and_coverage_corruption(self):
        for field,value in (('SourceFirstTeamUid',100),('SourceFirstTeamIndex',3)):
            rows,clubs=self.source_fixture();clubs[0][field]=value
            with self.subTest(field=field),self.assertRaises(ValueError):ti.attach_source_structure(rows,clubs)
        for field,value in (('Position',1),('TeamUid',999),('SerializedNativeTypeSigned',3)):
            rows,clubs=self.source_fixture();clubs[0]['SourceTeamSlots'][0][field]=value
            with self.subTest(field=field),self.assertRaises(ValueError):ti.attach_source_structure(rows,clubs)
        rows,clubs=self.source_fixture()
        with self.assertRaises(ValueError):ti.attach_source_structure(rows,[])
        with self.assertRaises(ValueError):ti.attach_source_structure(rows,clubs+clubs)

    def test_dat_tag_or_equal_uid_never_proves_first_team_or_runtime_type(self):
        row=ti.classify(100,club=100,file_tag=10)
        self.assertIsNone(row['UefaSeniorFirstEligible']);self.assertIsNone(row['NativeTeamType'])
        self.assertEqual(row['Relationship'],'UNRESOLVED')

    def test_multiple_teams_one_club_keep_exact_identity_and_type_scope(self):
        first=ti.classify(100,20,100,0,relation='FIRST_TEAM')
        reserve=ti.classify(101,20,100,3,relation='NON_FIRST_TEAM')
        separate_b=ti.classify(102,21,102,4,relation='FIRST_TEAM')
        self.assertEqual(len(ti.unique([first,reserve,separate_b])),3)
        self.assertTrue(first['UefaSeniorFirstEligible']);self.assertFalse(reserve['UefaSeniorFirstEligible'])
        self.assertFalse(separate_b['UefaSeniorFirstEligible']);self.assertEqual(reserve['TeamUid'],101)
        self.assertNotIn('ReserveCategory',reserve)

    def test_conflicting_nonfirst_senior_zero_requires_review(self):
        row=ti.classify(101,20,100,0,relation='NON_FIRST_TEAM')
        self.assertIsNone(row['UefaSeniorFirstEligible'])
        self.assertIn('CONFLICT_NONFIRST_WITH_SENIOR_TYPE_ZERO',row['Reviews'])

    def test_invalid_unknown_types_and_duplicate_identity_refuse(self):
        for kwargs in (dict(uid=True),dict(uid=1,native_type=256),dict(uid=1,relation='FIRST_TEAM'),
                       dict(uid=1,first=2),dict(uid=1,first=1,relation='NON_FIRST_TEAM')):
            with self.subTest(kwargs=kwargs),self.assertRaises(ValueError):ti.classify(**kwargs)
        row=ti.classify(1)
        with self.assertRaises(ValueError):ti.unique([row,row])
        with self.assertRaises(ValueError):ti.unique([ti.classify(1,5,1,0,relation='FIRST_TEAM'),ti.classify(2,5,2,0,relation='FIRST_TEAM')])

    def test_complete_table_keeps_secondary_rows_and_exact_sporting_order(self):
        rows=[dict(TeamUid=101,QualificationKey=0),dict(TeamUid=100,QualificationKey=1)]
        before=copy.deepcopy(rows)
        evidence=[ti.classify(100,20,100,0,relation='FIRST_TEAM'),ti.classify(101,native_type=3,relation='NON_FIRST_TEAM')]
        result=ti.table(rows,evidence,555,2009)
        self.assertEqual([r['SportingRow'] for r in result],before);self.assertEqual(rows,before)
        self.assertFalse(result[0]['Team']['UefaSeniorFirstEligible'])
        with self.assertRaisesRegex(ValueError,'COMP 555, season 2009'):ti.table(rows[:1],evidence[:1],555,2009)
        with self.assertRaises(ValueError):ti.table(rows+rows,evidence,555,2009)

    def test_preview_keeps_contract_owner_separate_from_playing_roster(self):
        preview=dict(ownership=dict(OwnerTeamUIDVerified='100'),roster_teams=[dict(TeamUID='101')],review_reasons=[])
        evidence={100:ti.classify(100,20,100,0,relation='FIRST_TEAM'),101:ti.classify(101,20,100,3,relation='NON_FIRST_TEAM')}
        with patch.object(ti,'load',return_value=evidence) as load:
            result=ti.annotate_preview(preview,'owned-report',{'source':'pin'})
        load.assert_called_once_with('owned-report',{'source':'pin'})
        self.assertEqual(result['ownership'],preview['ownership']);self.assertEqual(result['roster_teams'],preview['roster_teams'])
        self.assertEqual([r['TeamUid'] for r in result['team_identity_diagnostics']],[100,101])
        self.assertNotIn('team_identity_diagnostics',preview)

    def test_queue_default_unchanged_and_optional_team_evidence_bound(self):
        preview=dict(roster_teams=[],ownership=dict(OwnerTeamUIDVerified='-1'),review_reasons=[])
        with patch.object(qv.ri,'inspect',return_value=preview) as inspect:
            self.assertIs(qv.relation_preview('index',123,'2008-01-01',{'a':'pin'}),preview)
            inspect.assert_called_once_with('index',123,'2008-01-01',{'a':'pin'})
        with patch.object(qv.ri,'inspect',return_value=preview),patch.object(ti,'load',side_effect=ValueError('another source/world')):
            with self.assertRaisesRegex(ValueError,'another source'):qv.relation_preview('index',123,'2008-01-01',{},'wrong-report')


if __name__=='__main__':unittest.main()
