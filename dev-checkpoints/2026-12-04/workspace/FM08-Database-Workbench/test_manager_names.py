import copy
import hashlib
import struct
import unittest
import manager_names as mn
import manager_plan as mp


def name_table(names):
    data=bytearray(struct.pack('<i',len(names)))
    for index,(uid,text,count) in enumerate(names):
        text=text.encode('utf-16-le');row=bytearray(22+len(text))
        struct.pack_into('<i',row,1,len(text)//2);row[5:5+len(text)]=text
        struct.pack_into('<H',row,7+len(text),count);struct.pack_into('<2i',row,len(row)-8,index,uid);data.extend(row)
    return bytes(data)


class ManagerNameTests(unittest.TestCase):
    def fixture(self):
        raw=bytearray(100);struct.pack_into('<i',raw,0,10);raw[4]=1
        struct.pack_into('<2i',raw,29,0,0);struct.pack_into('<2i',raw,92,10,1000)
        return bytes(raw),{0:mn.decode(name_table([(501,'Georg',37)])),1:mn.decode(name_table([(601,'Zellhofer',1)]))}

    def test_source_ordinals_differ_but_uid_and_complete_name_content_agree(self):
        raw,tables=self.fixture();before=copy.deepcopy(tables);other=bytearray(raw);struct.pack_into('<i',other,29,1)
        shifted={0:mn.decode(name_table([(502,'Franz',2),(501,'Georg',37)])),1:tables[1]}
        left,refs=mn.fingerprint(raw,1000,10,tables);right,newrefs=mn.fingerprint(bytes(other),1000,10,shifted)
        self.assertEqual(left,right);self.assertNotEqual(refs,newrefs);self.assertEqual(tables,before)
        a=dict(left,record_sha256=hashlib.sha256(raw).hexdigest(),source_start=1,source_footer=101)
        b=dict(right,record_sha256=hashlib.sha256(other).hexdigest(),source_start=9,source_footer=109)
        self.assertEqual(mp.semantic_person(a),mp.semantic_person(b))

    def test_equal_text_with_different_uid_refused_by_semantics(self):
        raw,tables=self.fixture();other=copy.deepcopy(tables);other[0]=mn.decode(name_table([(503,'Georg',37)]))
        self.assertNotEqual(mn.fingerprint(raw,1000,10,tables)[0],mn.fingerprint(raw,1000,10,other)[0])

    def test_complete_name_content_changes_are_not_ignored(self):
        raw,tables=self.fixture();original=mn.fingerprint(raw,1000,10,tables)[0]
        for entries in ([(501,'George',37)],[(501,'Georg',38)]):
            changed=copy.deepcopy(tables);changed[0]=mn.decode(name_table(entries))
            self.assertNotEqual(original,mn.fingerprint(raw,1000,10,changed)[0])
        encoded=bytearray(name_table([(501,'Georg',37)]));encoded[4]=1
        changed=copy.deepcopy(tables);changed[0]=mn.decode(bytes(encoded))
        self.assertNotEqual(original,mn.fingerprint(raw,1000,10,changed)[0])

    def test_other_person_bytes_common_reference_and_footer_remain_protected(self):
        raw,tables=self.fixture();original=mn.fingerprint(raw,1000,10,tables)[0]
        for slot in (11,37,64,85):
            changed=bytearray(raw);changed[slot]=1
            self.assertNotEqual(original,mn.fingerprint(bytes(changed),1000,10,tables)[0])
        for slot in (0,4,92,96):
            changed=bytearray(raw);changed[slot]^=1
            with self.assertRaises(ValueError):mn.fingerprint(bytes(changed),1000,10,tables)

    def test_invalid_reference_and_ambiguous_name_table_refuse(self):
        raw,tables=self.fixture()
        for reference in (-1,1,2147483647):
            changed=bytearray(raw);struct.pack_into('<i',changed,29,reference)
            with self.assertRaises(ValueError):mn.fingerprint(bytes(changed),1000,10,tables)
        for entries in ([(-1,'Georg',37)],[(501,'Georg',37),(501,'Other',1)]):
            with self.assertRaises(ValueError):mn.decode(name_table(entries))

    def test_historical_comparison_still_uses_raw_record_hash(self):
        a=dict(uid=1000,record_sha256='one',source_start=1,source_footer=20)
        b=dict(a,record_sha256='two',source_start=30,source_footer=49)
        self.assertNotEqual(mp.semantic_person(a),mp.semantic_person(b))
        self.assertEqual(mp.semantic_person(a),mp.semantic_person(dict(a,source_start=9)))
        self.assertIsNone(mp.semantic_person(None))


if __name__=='__main__':unittest.main()
