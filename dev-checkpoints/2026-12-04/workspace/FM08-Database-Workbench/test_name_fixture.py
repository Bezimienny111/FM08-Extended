import copy
import json
from pathlib import Path
import struct
import unittest
from unittest.mock import patch
import uuid
import zlib
import name_fixture as nf
import workbench as wb


def table(rows):
    data=bytearray(struct.pack('<i',len(rows)))
    for index,(text,uid,count) in enumerate(rows):
        encoded=text.encode('utf-16-le');row=bytearray(22+len(encoded))
        struct.pack_into('<i',row,1,len(encoded)//2);row[5:5+len(encoded)]=encoded
        struct.pack_into('<H',row,7+len(encoded),count);struct.pack_into('<2i',row,len(row)-8,index,uid);data.extend(row)
    return bytes(data)


class NameFixtureTests(unittest.TestCase):
    def fixture(self):
        raw=[table([('Ivica',1,1),('Ivica',2,5)]),table([('Surname',3,1)]),table([('Alias',4,1)])]
        plan=dict(tables=[dict(Kind=k,Start=100*k,End=100*k+len(r)) for k,r in enumerate(raw)],
                  players=[dict(Uid=20,Before=dict(first_name=dict(Offset=1000,Index=1)),
                                Targets=dict(first_name=dict(Text='Ivica',Index=1,Disposition='KEEP_REFERENCE')))],additions=[])
        return raw,plan

    def run_plan(self,raw,plan):
        with patch.object(nf.ns,'read_ranges',return_value=iter((100*k,v) for k,v in enumerate(raw))):return nf.expected_tables('unused',plan)

    def test_duplicate_text_noop_keeps_exact_old_reference_and_counters(self):
        raw,plan=self.fixture();result,refs=self.run_plan(raw,plan)
        self.assertEqual(result,raw);self.assertEqual(refs,[(1000,struct.pack('<i',1))])

    def test_new_name_shared_once_and_clear_common_delta(self):
        raw,plan=self.fixture();plan['additions']=[dict(kind=0,text='Nowe',uid=1850000001)]
        for uid,old in [(20,1),(21,0)]:
            p=dict(Uid=uid,Before=dict(first_name=dict(Offset=uid*100,Index=old)),
                   Targets=dict(first_name=dict(Text='Nowe',Index=-1,Disposition='NEW_NAME_REQUIRED')))
            if uid==20:plan['players']=[p]
            else:plan['players'].append(p)
        plan['players'].append(dict(Uid=22,Before=dict(common_name=dict(Offset=2200,Index=0)),Targets=dict(common_name=dict(Text='',Index=-1,Disposition='CLEAR_COMMON'))))
        result,refs=self.run_plan(raw,plan);rows=nf.ns.decode_table(result[0])
        self.assertEqual([(r['text'],r['references']) for r in rows],[('Ivica',0),('Ivica',4),('Nowe',2)])
        self.assertEqual(rows[-1]['uid'],1850000001);self.assertEqual(nf.ns.decode_table(result[2])[0]['references'],0)
        self.assertEqual(refs[-1],(2200,struct.pack('<i',-1)))

    def test_counter_underflow_is_refused_without_clamping(self):
        raw,plan=self.fixture();raw[0]=table([('Ivica',1,0),('Ivica',2,0)])
        plan['players'][0]['Targets']['first_name']=dict(Text='Ivica',Index=0,Disposition='REUSE_NAME')
        with self.assertRaisesRegex(ValueError,'under/overflow'):self.run_plan(raw,plan)

    def test_explicit_expected_fields_and_unknown_keys(self):
        action=dict(action_id='name',uid=20,expected_names=dict(first_name='Ivica',last_name='Surname',common_name=''),first_name='Ivica',effective_date_fm='2007-07-01')
        nf.validate(action)
        for changed in [dict(action,ca=100),dict(action,uid=True),dict(action,expected_names={}),{k:v for k,v in action.items() if k!='first_name'}]:
            with self.assertRaises(ValueError):nf.validate(changed)

    def test_different_paired_target_binding_refuses_and_new_ids_common(self):
        _,p=self.fixture();plans={k:dict(name_plan=dict(players=copy.deepcopy(p['players']),free_uids=[1850000001,1850000003])) for k in ('CLASSIC','EXT')}
        plans['EXT']['name_plan']['players'][0]['Targets']['first_name']['Index']=0
        with self.assertRaises(ValueError):nf.allocate_pair(plans)

    def test_full_client_inverse_rejects_unrelated_corruption(self):
        folder=wb.HERE/'runs'/('names-inverse-test-'+uuid.uuid4().hex);source=folder/'source';source.mkdir(parents=True)
        raw=[table([('First',1,2)]),table([('Last',2,2)]),table([('Alias',3,2)])]
        data=b'prefix'+b''.join(raw)+b'suffix';tables=[];at=6
        for kind,r in enumerate(raw):tables.append(dict(Kind=kind,Start=at,End=at+len(r),ClientStart=at,Count=1));at+=len(r)
        for name in ('client_db.dat','server_db.dat'):(source/name).write_bytes(b'WBTEST123'+zlib.compress(data))
        plan=dict(source=str(source),name_plan=dict(tables=tables,players=[],additions=[]))
        for label,actual in [('valid',data),('bad',b'X'+data[1:])]:
            run=folder/label;(run/'database-fixture').mkdir(parents=True);(run/'native-output').mkdir()
            (run/'database-fixture/client_db.dat').write_bytes(b'WBTEST123'+zlib.compress(actual))
            (run/'database-fixture/server_db.dat').write_bytes(b'WBTEST123'+zlib.compress(data))
            (run/'native-output/names-after.json').write_text(json.dumps(tables),encoding='utf-8')
            if label=='valid':self.assertEqual(nf.verify_copy(run,plan),[])
            else:
                with self.assertRaisesRegex(ValueError,'outside NAME'):nf.verify_copy(run,plan)


if __name__=='__main__':unittest.main()
