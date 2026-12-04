import struct
import unittest
import batch_plan as bp
import club_names as cn
import conversion_audit as audit
import workbench as wb


class ClubNameTests(unittest.TestCase):
    def action(self):return dict(action_id='club',uid=654,expected_name='Fulham',expected_short_name='Fulham',name='Workbench Fulham',short_name='WB Fulham',effective_date_fm='2007-07-01')
    def block(self):
        raw=struct.pack('<i',0)+struct.pack('<i',2)
        for uid,names in [(654,['Fulham','Fulham','FUL','Other','Nickname']),(1139,['Juventus','Juve','JUV','Other2','Nick2'])]:
            raw+=struct.pack('<i',uid)
            for i,name in enumerate(names):raw+=cn.string(name)+(bytes([30+i]) if i<4 else b'')
        return raw+b'opaque-tail'
    def test_all_other_names_flags_and_opaque_tail_exact(self):
        reader=audit.load_pure(audit.READERS,'club_names_test_reader');raw=self.block();after,rows=cn.language_patch(raw,[self.action()],reader)
        actual=cn.language_rows(after,reader)
        self.assertEqual(actual[0]['names'],['Workbench Fulham','WB Fulham','FUL','Other','Nickname'])
        self.assertEqual(actual[1]['names'],rows[1]['names']);self.assertTrue(after.endswith(b'opaque-tail'))
        self.assertEqual(after,raw.replace(cn.string('Fulham'),cn.string('Workbench Fulham'),1).replace(cn.string('Fulham'),cn.string('WB Fulham'),1))
    def test_schema_and_duplicate_language_identity(self):
        a=self.action();cn.validate(a)
        for bad in [dict(a,uid=True),dict(a,name=''),dict(a,name='x\x85'),dict(a,new_person=True)]:
            with self.assertRaises(ValueError):cn.validate(bad)
        raw=self.block().replace(struct.pack('<i',1139),struct.pack('<i',654),1)
        with self.assertRaisesRegex(ValueError,'Duplicate CLUB'):cn.language_rows(raw,audit.load_pure(audit.READERS,'club_duplicate_reader'))
    def test_missing_target_and_nonunique_boundary_refuse(self):
        a=dict(self.action(),uid=999)
        with self.assertRaises(ValueError):cn.language_patch(self.block(),[a],audit.load_pure(audit.READERS,'club_missing_reader'))
        for data in (b'none',b'marker-marker'):
            with self.assertRaises(ValueError):cn.unique(data,b'marker')
    def test_subject_namespaces_remain_distinct(self):
        player=dict(operation='ability',action_id='player',uid=654,depends_on=[])
        club=dict(self.action(),operation='club-name',depends_on=[])
        self.assertEqual(len(bp.ordered_actions([player,club])),2)
        with self.assertRaisesRegex(ValueError,'Repeated CLUB'):bp.ordered_actions([club,dict(club,action_id='second')])


if __name__=='__main__':unittest.main()
