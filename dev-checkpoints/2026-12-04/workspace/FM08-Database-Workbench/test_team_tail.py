import copy
import struct
import unittest
import team_tail as tt
import team_identity as ti


class TeamTailTests(unittest.TestCase):
    def row(self,kind=0,names=False):
        return dict(OpaqueReferences=[123,-1],OpaquePrefixHex='11'*21,StoredTeamKind=kind,OpaqueFlagsHex='000013',
            FamilyIndex=3,FullNameOverride='Klub \u0141\u00f3d\u017a \U0001f600 B' if names else '',FullNameFlag=88,
            ShortNameOverride='Klub B' if names else '',ShortNameFlag=203)

    def test_empty_and_custom_names_roundtrip_all_bytes_and_opaque_flags(self):
        for kind in (0,3,9,16,255):
            for names in (False,True):
                row=self.row(kind,names);raw=tt.encode(row);parsed=tt.decode(raw,9)
                self.assertEqual(tt.encode(parsed),raw)
                self.assertEqual({k:parsed[k] for k in row},row)
                self.assertEqual(struct.unpack_from('<i',raw,parsed['FamilyOffset'])[0],3)
                self.assertEqual(raw[parsed['StoredKindOffset']],kind)

    def test_names_move_reference_relative_to_footer_and_never_define_eligibility(self):
        short=tt.encode(self.row());long=tt.encode(self.row(3,True))
        self.assertEqual(len(short)-tt.decode(short,9)['FamilyOffset'],14)
        self.assertNotEqual(len(long)-tt.decode(long,9)['FamilyOffset'],14)
        self.assertIsNone(ti.classify(123,club=456,file_tag=10)['UefaSeniorFirstEligible'])

    def test_missing_bytes_extra_bytes_bad_family_flags_and_terminator_refuse(self):
        raw=tt.encode(self.row(3,True));p=tt.decode(raw,9)
        mutations=[raw[:n] for n in (0,1,20,len(raw)-1)]+[raw+b'\0']
        bad=bytearray(raw);struct.pack_into('<i',bad,p['FamilyOffset'],9);mutations.append(bytes(bad))
        bad=bytearray(raw);bad[p['StoredKindOffset']+1]=1;mutations.append(bytes(bad))
        bad=bytearray(raw);bad[0]=255;mutations.append(bytes(bad))
        bad=bytearray(raw);first=p['FamilyOffset']+4;units=struct.unpack_from('<i',raw,first)[0];bad[first+4+2*units]=1;mutations.append(bytes(bad))
        for changed in mutations:
            with self.subTest(bytes=len(changed)),self.assertRaises(ValueError):tt.decode(changed,9)

    def test_record_binds_roster_extent_tag_index_and_uid(self):
        raw=tt.encode(self.row(3,True));start=8;tail=start+65;footer=tail+len(raw)
        data=bytearray(footer+8);struct.pack_into('<ii',data,0,50,999);data[start]=10
        data[tail:footer]=raw;struct.pack_into('<ii',data,footer,51,123)
        row=dict(RecordStart=start,RecordFooter=footer,TeamIndex=51,TeamUID=123,RosterCount=0)
        p=tt.record(bytes(data),row,9)
        self.assertEqual(p['FamilyFieldOffset'],tail+p['FamilyOffset'])
        for key,value in (('TeamUID',124),('TeamIndex',52),('RosterCount',1),('RecordFooter',footer-1)):
            with self.subTest(key=key),self.assertRaises(ValueError):tt.record(bytes(data),dict(row,**{key:value}),9)


if __name__=='__main__':unittest.main()
