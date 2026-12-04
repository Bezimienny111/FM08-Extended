"""Captured map trust-boundary and owned-output guards; no process access."""
import copy
import json
import struct
import unittest
from unittest.mock import patch
import superleague_map_owner_checks as bridge


class MapOwnerBridge(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.delivery=bridge.wb.HERE/'runs/SUPERLEAGUE_MASTER_MAP_LIVE_DELIVERY_20261201.json'
        cls.raw,cls.inputs=bridge.checked_input(cls.delivery)

    def test_exact_captured61_value_wire_and_distinct_epoch_namespace(self):
        self.assertEqual(self.raw[:8],b'SGMTEST1')
        self.assertEqual(struct.unpack_from('<II',self.raw,8),(61,2))
        self.assertEqual(len(self.raw),48+61*12)
        expected=[(x['pointer'],x['kind'],x['nation']['uid'] if x['nation'] else 0) for x in self.inputs['snapshot']['groups']]
        self.assertEqual(list(struct.iter_unpack('<III',self.raw[48:])),expected)

    def test_world_schema_count_and_epoch_refusals(self):
        for field,value in (('schema',True),('world_identity','0'*64),('world_identity','z'*64),
                            ('generation',0),('generation',True),('groups',[]),('groups',[None])):
            data=copy.deepcopy(self.inputs['snapshot']);data[field]=value
            with self.subTest(field=field,value=str(value)[:20]),self.assertRaises(ValueError):bridge.encode_test_values(data)

    def test_group_identity_and_kind_forgeries(self):
        original=self.inputs['snapshot'];country=next(i for i,x in enumerate(original['groups']) if x['kind']==9)
        cases=[(0,'pointer',0),(1,'pointer',original['groups'][0]['pointer']),
               (0,'ordinal',False),(0,'kind',True),(0,'kind',11),(1,'kind',0),
               (country,'nation',None),(country,'nation',{'uid':0}),(country,'nation',{'uid':0x80000000})]
        for i,field,value in cases:
            data=copy.deepcopy(original);data['groups'][i][field]=value
            with self.subTest(row=i,field=field),self.assertRaises(ValueError):bridge.encode_test_values(data)

    def test_duplicate_country_and_incomplete_shared_groups(self):
        original=self.inputs['snapshot'];countries=[i for i,x in enumerate(original['groups']) if x['kind']==9]
        data=copy.deepcopy(original);data['groups'][countries[1]]['nation']['uid']=data['groups'][countries[0]]['nation']['uid']
        with self.assertRaisesRegex(ValueError,'Unique positive'):bridge.encode_test_values(data)
        data=copy.deepcopy(original);data['groups']=data['groups'][:3]
        with self.assertRaisesRegex(ValueError,'Complete shared'):bridge.encode_test_values(data)

    def test_changed_delivery_or_live_snapshot_hash_refused(self):
        original=bridge.wb.digest
        for suffix in ('superleague_group_map.py','RESULT.json'):
            with self.subTest(suffix=suffix),patch.object(bridge.wb,'digest',side_effect=lambda p:'0'*64 if str(p).endswith(suffix) else original(p)),self.assertRaises(ValueError):
                bridge.checked_input(self.delivery)

    def test_passive_scope_world_tag_and_epoch_independent_guards(self):
        delivery=json.loads(self.delivery.read_text());live=json.loads(bridge.wb.ROOT.joinpath(delivery['live_report']).read_text())
        for field in ('RemoteWrites','SuperleagueRuntimeAdmitted','world_identity','generation'):
            data=copy.deepcopy(live)
            if field=='RemoteWrites':data[field]=1
            elif field=='SuperleagueRuntimeAdmitted':data[field]=True
            elif field=='world_identity':data['Snapshot'][field]='b'*64
            else:data['Snapshot'][field]+=1
            with self.subTest(field=field),patch.object(bridge.json,'loads',side_effect=[delivery,data]),self.assertRaises(ValueError):
                bridge.checked_input(self.delivery)

    def test_output_scope_refused_before_input_access(self):
        for output in (bridge.wb.HERE/'runs',bridge.wb.ROOT/'unadmitted-map-owner-output'):
            with self.subTest(output=output),self.assertRaisesRegex(ValueError,'New owned map-owner output'):
                bridge.prepare('missing-delivery',output)


if __name__=='__main__':unittest.main()
