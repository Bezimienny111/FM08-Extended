import struct
import unittest
import zlib
import conversion_audit as audit
import conversion_language as language
import conversion_native as native
import database_inspect


class LanguageTransformTests(unittest.TestCase):
    def fixture(self,extended=False,conflict=False):
        comp,rounds=native.helpers();readers=audit.load_pure(audit.READERS,'fixture_names');encoded=[]
        definitions={r[0]:r for r in rounds.NAMES};uids=[1301394,1301396]+([99000001] if extended else [])
        for lang in [8,18]+list(range(100,118)):
            data=[]
            for table,pattern,alternatives in readers.LANG_TABLES:
                rows=list(range(1,200 if extended else 186)) if table=='stage_name' else uids if table=='comp' else [555] if table=='club' else []
                data.append(struct.pack('<i',len(rows)))
                for uid in rows:
                    values=['Field']*pattern.count('s')
                    if table=='stage_name':
                        values=['Stage'+str(uid),'Short'+str(uid),'Stage'+str(uid)]
                        if uid>=186:
                            row=definitions[uid];values=[row[4],row[5],row[4]] if lang==18 else [row[2],row[3],row[2]]
                            if conflict and uid==186:values=['Other phase']*3
                    elif table=='comp':values=['Old full'+str(uid),'Old short','OLD']
                    if table=='comp' and uid==99000001:values=['Liga Konferencji UEFA','Liga Konferencji','LK'] if lang==18 else ['UEFA Conference League','Conference League','UECL']
                    data.append(struct.pack('<i',uid));it=iter(values)
                    for token in pattern:data.append(rounds.s(next(it)) if token=='s' else b'\x01')
                    if alternatives:data.append(b'\0')
            encoded.append((lang,zlib.compress(b''.join(data)+b'protected-unparsed-tail')))
        return language.pack_archive(database_inspect.HEADER_802,encoded),set(uids)

    def test_twenty_languages_complete_inverse_and_protected_payload(self):
        source,uids=self.fixture();reference,ref_uids=self.fixture(True)
        output,proof=language.transform(source,uids,reference,ref_uids)
        self.assertEqual(len(proof['languages']),20)
        self.assertTrue(all(r['inverse_expanded_exact'] and r['added_aliases']==14 and r['added_conference'] for r in proof['languages']))
        self.assertTrue(all(block.endswith(b'protected-unparsed-tail') for _,block in audit.language_blocks(output)))
        self.assertEqual(source,self.fixture()[0])

    def test_second_conversion_is_byte_unchanged_no_duplicate(self):
        source,uids=self.fixture();reference,ref_uids=self.fixture(True);first,_=language.transform(source,uids,reference,ref_uids)
        second,proof=language.transform(first,ref_uids,reference,ref_uids)
        self.assertEqual(first,second);self.assertTrue(all(r['added_aliases']==0 and not r['added_conference'] and not r['renamed_existing_comp_uids'] for r in proof['languages']))

    def test_occupied_different_stage_alias_is_not_overwritten(self):
        source,uids=self.fixture(True,True);reference,ref_uids=self.fixture(True)
        with self.assertRaises(ValueError):language.transform(source,uids,reference,ref_uids)


if __name__=='__main__':unittest.main()
