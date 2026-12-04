import copy
from pathlib import Path
import unittest
import uuid
import conversion_bundle as cb
import workbench as wb


class RuntimeBundleTests(unittest.TestCase):
    def fixture(self):
        pins={r:dict(Path='inputs/'+r.replace(':','/')+'/owned.bin',Sha256='a'*64) for r in cb.ROLES}
        era=dict(Schema=1,Policy='PRESERVE_SOURCE_ERA_V1',SourceDatabaseSha256='b'*64,NativeSeasonMappings={'2006':'2006/07','2007':'2007/08'})
        return pins,era

    def test_rule_fingerprint_is_relocation_independent_and_binds_all_roles(self):
        pins,era=self.fixture();before=copy.deepcopy((pins,era));expected=cb.fingerprint(pins,era)
        for pin in pins.values():pin['Path']='relocated/'+pin['Path']
        self.assertEqual(expected,cb.fingerprint(pins,era))
        for role in pins:
            changed=copy.deepcopy(pins);changed[role]['Sha256']='c'*64
            self.assertNotEqual(expected,cb.fingerprint(changed,era))
        moved=copy.deepcopy(era);moved['SourceDatabaseSha256']='d'*64
        self.assertNotEqual(expected,cb.fingerprint(pins,moved))
        self.assertEqual(before[1],era)

    def test_missing_unknown_roles_unbound_source_and_implicit_seasons_refuse(self):
        for change in ('missing','extra','bad_hash','no_source','bad_source','legacy','swapped_years'):
            pins,era=self.fixture()
            if change=='missing':pins.pop('Helper')
            elif change=='extra':pins['UNKNOWN']=dict(Path='somewhere',Sha256='a'*64)
            elif change=='bad_hash':pins['Game']['Sha256']='NOT_A_HASH'
            elif change=='no_source':era.pop('SourceDatabaseSha256')
            elif change=='bad_source':era['SourceDatabaseSha256']='NOT_A_HASH'
            elif change=='legacy':era['Policy']='GUESS_CURRENT_MODERN_CLUBS'
            else:era['NativeSeasonMappings']={'2006':'2007/08','2007':'2006/07'}
            with self.subTest(change=change),self.assertRaises(ValueError):cb.fingerprint(pins,era)

    def test_contained_paths_refuse_drive_absolute_parent_and_absence(self):
        root=wb.HERE/'runs'/('bundle-unit-'+uuid.uuid4().hex);(root/'payload').mkdir(parents=True)
        inside=root/'payload/owned.bin';inside.write_bytes(b'OWNED_UNIT_FILE');outside=root/'outside.bin';outside.write_bytes(b'OUTSIDE_UNIT_FILE')
        self.assertEqual(cb.local(root/'payload','owned.bin'),inside)
        for value in ('../outside.bin',str(outside),'C:outside.bin','missing.bin',''):
            with self.subTest(value=value),self.assertRaises(ValueError):cb.local(root/'payload',value)

    def test_candidate_deployment_does_not_invent_final_world_or_admission(self):
        pins,era=self.fixture();holders={str(u):100+i for i,u in enumerate(cb.ep.CUPS)}
        d=cb.deployment(pins,era,cb.fingerprint(pins,era),holders)
        self.assertIsNone(d['DatabaseSourceSha256']);self.assertEqual(d['Status'],cb.DEPLOYMENT_STATUS)
        self.assertEqual(d['Annual']['SourceEraDatabaseSha256'],era['SourceDatabaseSha256'])
        self.assertEqual(d['InitialSeasonBundle']['NativeSeasonMappings'],era['NativeSeasonMappings'])
        self.assertEqual(d['Annual']['InitialHolderTeams'],holders)
        holders[str(cb.ep.CUPS[1])]=holders[str(cb.ep.CUPS[0])]
        with self.assertRaises(ValueError):cb.deployment(pins,era,'a'*64,holders)


if __name__=='__main__':unittest.main()
