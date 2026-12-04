import copy
import unittest
import season_inputs as si


class SourceEraInputsTests(unittest.TestCase):
    def team_fixture(self):
        args=list(self.fixture());teams={}
        for uid,club in args[3].items():
            family=90000+uid;club['family_uid']=family
            teams[uid]=dict(TeamUid=uid,ClubUid=family,SourceStructure=dict(ClubFirstTeamUid=uid,ClubFirstTeamIndex=uid,Position=0,
                Relationship='FIRST_TEAM',SerializedNativeTypeSigned=0,Reviews=[],RuntimeObserved=False,
                EvidenceLevel='SOURCE_SERIALIZATION_NOT_OBSERVED_RUNTIME'))
        return args,teams

    def test_source_model_replaces_equal_uid_candidate_without_runtime_promotion(self):
        args,teams=self.team_fixture();args[3][1001]['identity_status']='TEAM_FAMILY_UID_DIFFER_CANDIDATE'
        out,proof=si.compile_inputs(*args,source_teams=teams)
        self.assertEqual(out['domestic']['Seasons'],args[0]['Seasons'])
        self.assertTrue(all(s['source_team_model_bound']for s in proof['seasons']))
        self.assertFalse(proof['runtime_admission'])
        with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_full_domestic_table_and_retention_keep_nonfirst_identity(self):
        args,teams=self.team_fixture();uid=9001
        args[3][uid]=dict(nation_uid=1,family_uid=args[3][1001]['family_uid'],identity_status='TEAM_FAMILY_UID_DIFFER_CANDIDATE')
        teams[uid]=copy.deepcopy(teams[1001]);teams[uid]['TeamUid']=uid
        teams[uid]['SourceStructure'].update(Position=1,Relationship='NON_FIRST_TEAM',SerializedNativeTypeSigned=3)
        for season in args[0]['Seasons']:season['Countries'][0]['LeagueTable']=[uid,1001]
        for season in args[1]['Seasons']:
            season['Data']['Rows'].append(dict(season['Data']['Rows'][0],TeamUid=uid))
        before=copy.deepcopy(args);out,proof=si.compile_inputs(*args,source_teams=teams)
        self.assertEqual(args,before)
        self.assertEqual(out['domestic']['Seasons'],args[0]['Seasons'])
        self.assertIn('"9001"',out['retention'])
        for season in proof['seasons']:
            self.assertEqual(season['domestic_nonfirst_rows_preserved'][0]['TeamUid'],uid)
            self.assertFalse(season['table_membership_is_uefa_eligibility'])
            self.assertFalse(season['domestic_table_filtering'])

    def test_source_unknown_foreign_club_and_nonfirst_titleholder_refuse(self):
        for case in ('missing','foreign_club','unresolved','nonfirst_holder'):
            args,teams=self.team_fixture()
            if case=='missing':teams.pop(1001)
            elif case=='foreign_club':teams[1001]['ClubUid']=99999
            elif case=='unresolved':teams[1001]['SourceStructure']['Reviews']=['UNKNOWN_FIRST']
            else:teams[1001]['SourceStructure'].update(ClubFirstTeamUid=99999,Position=1,Relationship='NON_FIRST_TEAM')
            with self.subTest(case=case),self.assertRaises(ValueError):si.compile_inputs(*args,source_teams=teams)

    def fixture(self):
        bindings={'2006':'2006/07','2007':'2007/08'}
        sources=[dict(Url='https://example.invalid/fixture-a',Sha256='a'*64),dict(Url='https://example.invalid/fixture-b',Sha256='b'*64)]
        clubs={1000+n:dict(nation_uid=n,identity_status='TEAM_FAMILY_UID_MATCH_CANDIDATE') for n in range(1,54)}
        clubs[9999]=dict(nation_uid=1,identity_status='TEAM_FAMILY_UID_MATCH_CANDIDATE')
        roles={n:10000+n for n in range(1,54)};domestic=dict(Schema=1,Sources=sources,Seasons=[]);draw=dict(Schema=2,Seasons=[])
        for year in (2006,2007):
            countries=[dict(NationUid=n,LeagueUid=roles[n],LeagueTable=[1000+n],MainCupWinner=1000+n,LeagueCupWinner=None,SourceSeason='source-domestic-fact',SourceIndexes=[0],CupFactsVerified=True) for n in range(1,54)]
            holders=[dict(CompetitionUid=c,TeamUid=1001+i,SourceIndexes=[1]) for i,c in enumerate(sorted(si.CUPS))]
            domestic['Seasons'].append(dict(NativeSeason=year,CompetitionSeason=bindings[str(year)],Countries=countries,ExplicitFallbacks=[],Titleholders=holders))
            rows=[dict(TeamUid=1000+n,NationUid=n,EffectiveTotalMilli=21000+n,OwnRecentNewest5Milli=[21000+n,0,0,0,0],Status='RANK_ROW_EXACT_ANNUAL',Proof={'Synthetic':True}) for n in range(1,54)]
            rows.append(dict(rows[0],TeamUid=9999))
            data=dict(Schema=1,SourceSeason=bindings[str(year)],Sources=sources,Rows=rows,Nations=[dict(NationUid=n,TotalMilli=100000,FloorMilli=20000) for n in range(1,54)])
            draw['Seasons'].append(dict(NativeSeason=year,Data=data))
        return domestic,draw,bindings,clubs,roles,'c'*64

    def test_preserves_source_era_values_facts_and_inputs_and_exact_retention(self):
        args=self.fixture();before=copy.deepcopy(args);out,proof=si.compile_inputs(*args)
        self.assertEqual(args,before);self.assertEqual(out['domestic']['Schema'],2);self.assertEqual(out['first_draw']['Schema'],3)
        self.assertEqual(out['domestic']['SourceEra'],out['first_draw']['SourceEra'])
        self.assertEqual(out['first_draw']['SourceEra']['NativeSeasonMappings'],args[2])
        self.assertEqual(out['domestic']['Seasons'],args[0]['Seasons'])
        self.assertEqual(out['first_draw']['Seasons'][0]['Data']['Rows'],args[1]['Seasons'][0]['Data']['Rows'])
        self.assertEqual(proof['seasons'][0]['supplemental_draw_team_uids_preserved'],[9999])
        self.assertEqual(len(out['retention'].splitlines()),53);self.assertNotIn('9999',out['retention']);self.assertFalse(proof['runtime_admission']);self.assertTrue(proof['all_source_draw_rows_preserved'])

    def test_missing_swapped_nonconsecutive_and_implicit_mapping_refuse(self):
        for bindings in ({'2007':'2007/08'},{'2006':'2007/08','2007':'2006/07'},{'2006':'2006/07','2007':'2008/09'},{'2006':'2006/08','2007':'2007/08'}):
            args=list(self.fixture());args[2]=bindings
            with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['SourceSeason']='2025/26'
        with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_missing_duplicate_and_out_of_source_clubs_refuse(self):
        for change in ('missing','identity','country','duplicate'):
            args=list(self.fixture())
            if change=='missing':args[3].pop(1001)
            elif change=='identity':args[3][1001]['identity_status']='TEAM_DIFFERS_FROM_FAMILY_UID_REVIEW'
            elif change=='country':args[3][1001]['nation_uid']=2
            else:args[0]['Seasons'][0]['Countries'][0]['LeagueTable']=[1001,1001]
            with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_source_roles_and_fallback_decision_not_silently_inferred(self):
        args=list(self.fixture());args[0]['Seasons'][0]['Countries'][0]['LeagueUid']=10002
        with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[0]['Seasons'][0]['ExplicitFallbacks']=[dict(NationUid=1,Reason='not yet approved')]
        with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[0]['Seasons'][0]['Countries'].pop()
        with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_required_draw_row_and_native_country_coverage_refuse(self):
        args=list(self.fixture());args[3].pop(9999)
        with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['Rows'].pop(0)
        with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['Rows'][0]['NationUid']=2
        with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['Nations'][0]['NationUid']=True
        with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['Rows'][0]['NationUid']=True
        with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_coefficients_remain_exact_no_default_or_reputation_derived_values(self):
        for field,value in (('EffectiveTotalMilli',0),('OwnRecentNewest5Milli',[1,2]),('Status','GUESS'),('OwnRecentNewest5Milli',[True,0,0,0,0])):
            args=list(self.fixture());args[1]['Seasons'][0]['Data']['Rows'][0][field]=value
            with self.assertRaises(ValueError):si.compile_inputs(*args)
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['Nations'][0]['FloorMilli']=1
        with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_titleholders_source_refs_and_hashes_require_explicit_facts(self):
        for change in ('holders','source','hash','cupfacts'):
            args=list(self.fixture())
            if change=='holders':args[0]['Seasons'][0]['Titleholders'][1]['TeamUid']=1001
            elif change=='source':args[0]['Seasons'][0]['Titleholders'][0]['SourceIndexes']=[99]
            elif change=='hash':args[0]['Sources'][0]['Sha256']='unverified'
            else:args[0]['Seasons'][0]['Countries'][0]['CupFactsVerified']=False
            with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_compact_bytes_preserve_limit_without_pruning_or_raising_it(self):
        value={'sample':['x'*20]*170000}
        import json
        self.assertGreater(len(json.dumps(value,indent=2).encode('utf-8')),4000000)
        encoded=si.encode_payload(value)
        self.assertLessEqual(len(encoded),4000000);self.assertEqual(json.loads(encoded),value)
        with self.assertRaises(ValueError):si.encode_payload({'sample':'x'*4000000})

    def test_non_json_nan_inside_opaque_proof_is_not_published(self):
        args=list(self.fixture());args[1]['Seasons'][0]['Data']['Rows'][0]['Proof']['invalid']=float('nan')
        with self.assertRaises(ValueError):si.compile_inputs(*args)

    def test_unknown_output_version_and_undeclared_source_era_do_not_enter_as_legacy(self):
        for slot,key,value in ((0,'Schema',2),(1,'Schema',3),(1,'SourceEra',{'Policy':'unreviewed'})):
            args=list(self.fixture());args[slot][key]=value
            with self.assertRaises(ValueError):si.compile_inputs(*args)


if __name__=='__main__':unittest.main()
