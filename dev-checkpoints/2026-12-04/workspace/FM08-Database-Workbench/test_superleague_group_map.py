"""Synthetic memory map using unchanged FM image RTTI; never opens a process."""
import hashlib
from pathlib import Path
import struct
import unittest
from unittest.mock import patch
import pefile
import superleague_group_map as sg


class Memory:
    def __init__(self,image):
        self.path=sg.wb.ROOT/'fm.exe';self.image=image;self.memory={};self.seen={};self.change=None

    def put(self,address,raw):
        for i,b in enumerate(raw):self.memory[address+i]=b

    def uint(self,address,value):self.put(address,struct.pack('<I',value))

    def read(self,address,size):
        key=(address,size);self.seen[key]=self.seen.get(key,0)+1
        if 0x400000<=address<address+size<=0x1c04000:
            image=self.image.get_data(address-0x400000,size)
            if len(image)<size:image+=b'\0'*(size-len(image))
            raw=bytes(self.memory.get(address+i,image[i]) for i in range(size))
        elif address in self.memory:
            try:raw=bytes(self.memory[address+i] for i in range(size))
            except KeyError as e:raise ValueError('Unreadable fixture region') from e
        else:raise ValueError('Unreadable fixture pointer')
        if self.change==key and self.seen[key]>1:raw=bytes([raw[0]^1])+raw[1:]
        return raw


class GroupMap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw=(sg.wb.ROOT/'fm.exe').read_bytes();cls.image=pefile.PE(data=cls.raw,fast_load=True)
        r=Memory(cls.image);cls.data=0x20000000;cls.groups=[0x21000000+i*0x100 for i in range(11)]
        cls.continents=[0x22000000+i*0x100 for i in range(6)]
        cls.nations=[0x23000000+i*0x300 for i in range(2)]
        r.put(sg.MANAGER+0xc,struct.pack('<IIb7x',sg.GROUP_VTABLE,cls.data,11))
        r.put(cls.data,struct.pack('<11I',*cls.groups))
        for i,pointer in enumerate(cls.groups):
            raw=bytearray(0x40);struct.pack_into('<I',raw,0,sg.GROUP_VTABLE)
            raw[0x2d]=i if i<9 else 9;raw[0x3e]=i
            if 3<=i<9:struct.pack_into('<I',raw,0x10,cls.continents[i-3])
            elif i>=9:struct.pack_into('<II',raw,0xc,cls.nations[i-9],cls.continents[0])
            r.put(pointer,raw)
        for i,pointer in enumerate(cls.continents):
            raw=bytearray(0x80);struct.pack_into('<I',raw,0,0x15ca6ec)
            struct.pack_into('<i',raw,0x14,i+1);struct.pack_into('<I',raw,0x7c,cls.groups[i+3]);r.put(pointer,raw)
        for i,pointer in enumerate(cls.nations):
            raw=bytearray(0x1d0);struct.pack_into('<I',raw,0,0x15aa73c)
            struct.pack_into('<i',raw,0x14,i+765);struct.pack_into('<I',raw,0xc8,cls.continents[0])
            struct.pack_into('<I',raw,0x1cc,cls.groups[i+9]);r.put(pointer,raw)
        cls.template=r

    def setUp(self):
        self.reader=Memory(self.image);self.reader.memory=dict(self.template.memory)

    def collect(self,**kwargs):
        args=dict(world_identity='a'*64,generation=7,current_generation=lambda:7);args.update(kwargs)
        return sg.snapshot(self.reader,**args)

    def test_complete_ordered_map_and_owners(self):
        result=self.collect();rows=result['groups']
        self.assertEqual([x['pointer'] for x in rows],self.groups)
        self.assertEqual([x['nation']['uid'] for x in rows if x['nation']],[765,766])
        self.assertEqual(len([x for x in rows if x['continent'] and not x['nation']]),6)
        self.assertLess(result['bytes_captured'],1048576)
        self.assertFalse(result['policy_installed']);self.assertFalse(result['global_suppression_ready'])

    def test_world_identity_and_generation_required(self):
        for changes in (dict(world_identity=''),dict(world_identity='z'*64),dict(generation=0),
                        dict(generation=True),dict(current_generation=lambda:8)):
            with self.subTest(changes=changes),self.assertRaises(ValueError):self.collect(**changes)
        self.assertFalse(self.reader.seen)

    def test_generation_changes_during_capture(self):
        values=iter((7,8))
        with self.assertRaisesRegex(ValueError,'World changed'):self.collect(current_generation=lambda:next(values))

    def test_header_and_master_pointer_refusals(self):
        mutations=[(sg.MANAGER+0x14,b'\0'),(sg.MANAGER+0x14,b'\xff'),
                   (self.data,struct.pack('<I',0)),(self.data+4,struct.pack('<I',self.groups[0]))]
        for address,raw in mutations:
            self.setUp();self.reader.put(address,raw)
            with self.subTest(address=hex(address)),self.assertRaises(ValueError):self.collect()

    def test_group_type_ordinal_and_owner_refusals(self):
        mutations=[(self.groups[0],struct.pack('<I',0xdeadbeef)),
                   (self.groups[9]+0x3e,b'\x08'),(self.groups[9]+0x2d,b'\x0b'),
                   (self.groups[0]+0xc,struct.pack('<I',self.nations[0])),
                   (self.nations[0]+0x1cc,struct.pack('<I',self.groups[10])),
                   (self.nations[0]+0xc8,struct.pack('<I',self.continents[1])),
                   (self.nations[0],struct.pack('<I',0x15ca6ec)),
                   (self.nations[0]+0x14,struct.pack('<i',-1)),
                   (self.continents[0]+0x7c,struct.pack('<I',self.groups[4])),
                   (self.continents[0]+0x14,struct.pack('<I',0)),
                   (self.nations[1]+0x14,struct.pack('<I',765)),
                   (self.groups[1]+0x2d,b'\0')]
        for address,raw in mutations:
            self.setUp();self.reader.put(address,raw)
            with self.subTest(address=hex(address)),self.assertRaises(ValueError):self.collect()

    def test_partial_shared_groups_refused(self):
        self.reader.put(sg.MANAGER+0x14,b'\x03')
        with self.assertRaisesRegex(ValueError,'Incomplete initial'):self.collect()

    def test_image_getter_or_rtti_tampering_refused(self):
        for address in (sg.GROUP_VTABLE+0x2c,0x15aa73c-4,0x18acc00):
            self.setUp();raw=self.image.get_data(address-0x400000,160 if address==0x18acc00 else 4)
            self.reader.put(address,bytes([raw[0]^1])+raw[1:])
            with self.subTest(address=hex(address)),self.assertRaisesRegex(ValueError,'Native image read differs'):self.collect()

    def test_adjacent_rtti_cache_is_not_part_of_type_name(self):
        for address,offset in ((0x18acc00,21),(0x187f868,80)):
            self.setUp();at=address+offset;raw=self.image.get_data(at-0x400000,4)
            self.reader.put(at,bytes([raw[0]^1])+raw[1:])
            self.assertNotEqual(self.reader.read(address,160),self.image.get_data(address-0x400000,160))
            self.assertEqual(len(self.collect()['groups']),11)

    def test_changed_buffers_refused_at_end(self):
        for key in ((sg.MANAGER+0xc,16),(self.data,44),(self.groups[9],0x40)):
            self.setUp();self.reader.change=key
            with self.subTest(key=key),self.assertRaisesRegex(ValueError,'bytes changed'):self.collect()

    def test_foreign_image_refused_before_state_reads(self):
        with patch.object(Path,'read_bytes',return_value=b'wrong'),self.assertRaisesRegex(ValueError,'Exact original'):
            self.collect()
        self.assertFalse(self.reader.seen)

    def test_original_layout_operands_have_independent_guard(self):
        raw=bytearray(self.raw);at=self.image.get_offset_from_rva(0xd68c1a-0x400000);raw[at]^=1;raw=bytes(raw)
        with patch.object(Path,'read_bytes',return_value=raw),patch.object(sg.registration,'GAME',hashlib.sha256(raw).hexdigest()),self.assertRaisesRegex(ValueError,'layout instructions differ'):
            self.collect()
        self.assertFalse(self.reader.seen)


if __name__=='__main__':unittest.main()
