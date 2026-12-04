import struct
import unittest
import zlib
import conversion_audit as audit
import database_inspect as intake


class TypedAuditTests(unittest.TestCase):
    def test_stage_identity_is_typed_not_arbitrary_uid_hit(self):
        data=b'prefix'+struct.pack('<i',3)+b''.join(struct.pack('<Bii',0,i,uid) for i,uid in enumerate((1,2,186)))+b'tail'
        self.assertEqual(audit.stage_table(data,[1,2,186])['count_offset'],6)
        with self.assertRaises(ValueError):audit.stage_table(data,[1,2,187])
        with self.assertRaises(ValueError):audit.stage_table(data+data,[1,2,186])
        with self.assertRaises(ValueError):audit.stage_table(data,[1,2,2])

    def test_compression_rejects_truncation_trailing_and_expansion(self):
        data=zlib.compress(b'body'*10)
        self.assertEqual(audit.expand(data,40),b'body'*10)
        for raw,limit in ((data[:-1],40),(data+b'extra',40),(data,39)):
            with self.assertRaises(ValueError):audit.expand(raw,limit)

    def archive(self,entries=None):
        blocks=[zlib.compress(bytes([i])*12) for i in range(20)]
        if entries is None:
            entries=[];offset=161
            for i,block in enumerate(blocks):entries.append((i,offset));offset+=len(block)
        return intake.HEADER_802+bytes([20])+b''.join(struct.pack('<II',*r) for r in entries)+b''.join(blocks)

    def test_archive_boundaries_and_language_uniqueness(self):
        self.assertEqual(len(list(audit.language_blocks(self.archive()))),20)
        raw=self.archive()
        for damaged in (raw[:-1],raw[:10]+raw[10:18]*20+raw[170:],raw[:9]+bytes([19])+raw[10:]):
            with self.assertRaises(ValueError):list(audit.language_blocks(damaged))

    def test_label_collision_never_becomes_rename(self):
        self.assertEqual(audit.label_action(186,None,['a'])['action'],'ADD_MISSING_TYPED_UID')
        self.assertEqual(audit.label_action(186,['a'],['a'])['action'],'REUSE_EXACT')
        self.assertTrue(audit.label_action(186,['another'],['a'])['action'].startswith('BLOCK'))

    def test_team_family_join_preserves_local_index_not_uid(self):
        rows=[dict(TeamUID='777',TeamIndex='4',FamilyReference='0',CurrentDivisionIndex='13')]
        families=[dict(uid=555,index=0,country_index=22,embedded_full_name='Example',embedded_short_name='Ex')]
        result=audit.team_records(rows,families,{555:dict(names=['Example'])},{777,888})
        self.assertEqual(result[0]['uid'],777);self.assertEqual(result[0]['family_uid'],555)
        self.assertEqual(result[0]['country_index'],22);self.assertTrue(result[1]['status'].startswith('MISSING'))
        with self.assertRaises(ValueError):audit.team_records(rows+rows,families,{555:dict(names=['Example'])},{777})
        with self.assertRaises(ValueError):audit.team_records([dict(rows[0],FamilyReference='7')],families,{555:dict(names=['Example'])},{777})


if __name__=='__main__':unittest.main()
