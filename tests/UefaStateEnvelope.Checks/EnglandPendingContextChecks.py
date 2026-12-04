"""Synthetic memory fixture for static call-site decoder; no FM runtime claim."""
import importlib.util
from pathlib import Path
import struct
import unittest

ROOT=Path(__file__).resolve().parents[3]
SPEC=importlib.util.spec_from_file_location('pending_context', ROOT/'FmLauncher/native/EnglandDomesticPermit/pending_context.py')
MODULE=importlib.util.module_from_spec(SPEC);SPEC.loader.exec_module(MODULE)

class ContextChecks(unittest.TestCase):
    def setUp(self):
        self.mem=bytearray(0x20000);self.esp=0x11000;self.pending=0x12000
        self.person=0x13000;self.rules=0x14000;self.event=0x15000;self.contract=0x16000
        self.put(self.esp, '<5I',0x902345,self.person,0x17000,1,0xFFFFFFFF)
        self.put(self.esp+0x9C,'<I',self.event)
        self.put(self.event+8,'<II',self.person,0x18000)
        self.put(self.pending+4,'<I',self.contract)
        self.put(self.pending+0x0C,'<i',25)
        self.put(self.contract,'<I',0x12345678)
        self.put(self.contract+8,'<I',0x18000)
        self.put(self.contract+0x10,'<I',0xFFFFFFFF)
        self.put(self.person,'<I',0x015AB12C)
        self.put(self.person+0x28,'<I',0x19000)
        self.put(0x19004,'<i',-0x28)
        self.put(self.person+0xA4,'<b',2)
        self.put(self.person+0x9C,'<II',0x159CC44,0x1A000)
        self.put(0x1A000,'<II',0x1B000,0x1C000)
        self.put(0x1B000,'<I',0x12A7F74)
        self.put(0x1B008,'<I',0x1D000)
        self.put(0x1C000,'<I',0x154CF9C)
        self.put(0x1C008,'<I',0x1E000)
        self.put(self.rules,'<I',0x165CEF4)
    def put(self,p,f,*v):struct.pack_into(f,self.mem,p,*v)
    def read(self,p,n):return bytes(self.mem[p:p+n])
    def decode(self,read=None):return MODULE.decode_pending_context(read or self.read,self.pending,self.esp,self.rules)
    def test_complete_identity(self):
        r=self.decode();self.assertEqual(r['event_club'],0x18000)
        self.assertEqual(r['contract_aggregate'],self.person+0x24)
        self.assertEqual(r['contract_list_count_raw'],2)
        self.assertEqual(r['unique_full_contract_candidate']['club'],0x1D000)
        self.assertEqual(r['listed_contracts'][1]['native_class'],'LOAN')
        self.assertFalse(r['owner_proven']);self.assertFalse(r['transaction_kind_proven'])
    def test_wrong_callsite(self):
        self.put(self.esp,'<I',0x902346)
        with self.assertRaises(ValueError):self.decode()
    def test_wrong_person(self):
        self.put(self.event+8,'<I',self.person+4)
        with self.assertRaises(ValueError):self.decode()
    def test_wrong_buyer_club(self):
        self.put(self.event+12,'<I',0x18004)
        with self.assertRaises(ValueError):self.decode()
    def test_wrong_estimate(self):
        self.put(self.contract+0x10,'<I',100)
        with self.assertRaises(ValueError):self.decode()
    def test_wrong_dynamic_person(self):
        self.put(self.person,'<I',0x12345678)
        with self.assertRaises(ValueError):self.decode()
    def test_wrong_aggregate(self):
        self.put(0x19004,'<i',0)
        with self.assertRaises(ValueError):self.decode()
    def test_negative_count(self):
        self.put(self.person+0xA4,'<b',-1)
        with self.assertRaises(ValueError):self.decode()
    def test_ambiguous_main_contract(self):
        self.put(0x1C000,'<I',0x12A7F74)
        self.assertIsNone(self.decode()['unique_full_contract_candidate'])
    def test_unknown_array_type(self):
        self.put(self.person+0x9C,'<I',0x12345678)
        with self.assertRaises(ValueError):self.decode()
    def test_duplicate_contract_entry(self):
        self.put(0x1A004,'<I',0x1B000)
        with self.assertRaises(ValueError):self.decode()
    def test_unreadable(self):
        with self.assertRaises(ValueError):self.decode(lambda p,n:b'')
    def test_changed_pending(self):
        calls=[0]
        def read(p,n):
            if p==self.pending:
                calls[0]+=1
                if calls[0]>1:return bytes([1])+self.read(p+1,n-1)
            return self.read(p,n)
        with self.assertRaises(ValueError):self.decode(read)

class TypedContextChecks(unittest.TestCase):
    def setUp(self):
        self.f=ContextChecks();self.f.setUp()
        self.f.mem.extend(bytes(0x40000))
        self.p=self.f.put;self.mem=self.f.mem
        self.external={0x1B1EE14:struct.pack('<I',2008<<16|300),0x1B1EDE4:b'\1',
                       0x1923EB0:struct.pack('<IIi',0x2E000,0x2D000,26)}
        self.ids={('PERSON',100):self.f.person,('CLUB',600):0x1D000,('CLUB',700):0x18000,
                  ('TEAM',200):0x21000,('TEAM',300):0x17000,('NATION',765):0x25000}
        self.p(self.f.person+0x14,'<I',100)
        self.p(self.f.contract,'<II',0x12A7F74,self.f.person)
        self.p(0x1B004,'<I',self.f.person)
        self.p(0x1B014,'<IhH',0x154E4C0,0,2007)
        self.p(0x1B01C,'<IhH',0x154E4C0,180,2010)
        self.p(self.f.esp+0x24,'<I',0x2C000)
        self.p(0x2D000+25*4,'<I',0x2C000)
        self.p(0x2E000+0x2C,'<I',0x2F000)
        code=bytes.fromhex('8b44240485c07c0e3b41087d098b49048b0481c20400')
        self.mem[0x2F000:0x2F000+len(code)]=code
        for club,uid,team,tuid,data in [(0x1D000,600,0x21000,200,0x23000),(0x18000,700,0x17000,300,0x24000)]:
            self.p(club,'<I',0x26000);self.p(club+0x14,'<I',uid)
            self.p(club+0x64,'<IIb',0x28000,data,1);self.p(club+0xDC,'<I',0x25000)
            self.p(data,'<I',team);self.p(team+0x14,'<I',tuid);self.p(team+0x38,'<I',club)
        self.p(0x26000+0x6C,'<I',0x27000)
        self.mem[0x27000:0x27007]=bytes.fromhex('8b81dc000000c3')
        self.p(0x28000+0x2C,'<I',0x29000)
        code=bytes.fromhex('8a44240484c07c113a41087d0c8b49040fbec08b0481c20400')
        self.mem[0x29000:0x29000+len(code)]=code
        self.p(0x25000,'<I',0x15AA73C);self.p(0x25014,'<I',765)
        self.p(0x25000+0x1CC,'<I',0x2A000)
        self.p(0x2A028,'<I',0x2B000);self.p(0x2B05C,'<I',self.f.rules)
    def read(self,p,n):
        if p in self.external:return self.external[p][:n]
        return self.f.read(p,n)
    def resolve(self):return MODULE.resolve_pending_purchase(self.read,lambda k,u:self.ids.get((k,u)),self.f.pending,self.f.esp,self.f.rules)
    def test_full_plus_loan_owner(self):
        r=self.resolve();self.assertEqual(r['contract_owner_uid'],200);self.assertEqual(r['buyer_uid'],300)
        self.assertEqual(r['owner_rules_vtable'],0x165CEF4)
    def test_foreign_rules_preserved_for_policy(self):
        # A typed foreign rules object is returned as foreign, never converted.
        self.p(self.f.rules,'<I',0x12345678)
        self.assertEqual(self.resolve()['owner_rules_vtable'],0x12345678)
    def test_future_main_unresolved(self):
        self.p(0x1B014,'<IhH',0x154E4C0,0,2009)
        with self.assertRaises(ValueError):self.resolve()
    def test_expired_main_unresolved(self):
        self.p(0x1B01C,'<IhH',0x154E4C0,299,2008)
        with self.assertRaises(ValueError):self.resolve()
    def test_boundary_unresolved(self):
        self.p(0x1B01C,'<IhH',0x154E4C0,300,2008)
        with self.assertRaises(ValueError):self.resolve()
    def test_noncanonical_owner(self):
        self.ids[('CLUB',600)]=0x1D004
        with self.assertRaises(ValueError):self.resolve()
    def test_loan_proposal_unresolved(self):
        self.p(self.f.contract,'<I',0x154CF9C)
        with self.assertRaises(ValueError):self.resolve()
    def test_renewal_not_purchase(self):
        self.p(0x1B008,'<I',0x18000)
        with self.assertRaises(ValueError):self.resolve()
    def test_native_excluded_transfer(self):
        self.mem[0x2C024]=0x14
        with self.assertRaises(ValueError):self.resolve()
    def test_wrong_transfer_index(self):
        self.p(0x2D000+25*4,'<I',0x2C004)
        with self.assertRaises(ValueError):self.resolve()
    def test_missing_league_context(self):
        self.p(0x25000+0x1CC,'<I',0)
        with self.assertRaises(ValueError):self.resolve()

if __name__=='__main__':unittest.main()
