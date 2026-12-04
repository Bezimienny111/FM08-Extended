import unittest
from pathlib import Path
import struct
import uuid
import zlib
import release_fixture as rf
import verify_release_fixture as vr


class ReleasePreflightTests(unittest.TestCase):
    def action(self):return dict(action_id='technical-release',uid=123,expected_owner_uid=654,effective_date_fm='2007-07-01')
    def preview(self):return dict(review_reasons=[],all_loans=[],future_transfers=[],retirement=[],ownership=dict(Status='TYPED_OWNER_ONE_CONTRACT',OwnerTeamUIDVerified='654'),roster_memberships=[dict(TeamUID='654')])
    def test_no_retirement_or_unknown_fields(self):
        rf.validate_actions([self.action()]);rf.preflight(self.preview(),self.action())
        a=self.action();a['retirement_date_fm']='2007-01-01'
        with self.assertRaises(ValueError):rf.validate_actions([a])
        with self.assertRaises(ValueError):rf.validate_actions([self.action(),self.action()])
    def test_conflicting_relations_and_owner(self):
        for key in ('all_loans','future_transfers','retirement','review_reasons'):
            p=self.preview();p[key]=['exists']
            with self.assertRaises(ValueError):rf.preflight(p,self.action())
        p=self.preview();p['ownership']['OwnerTeamUIDVerified']='1139'
        with self.assertRaises(ValueError):rf.preflight(p,self.action())
        p=self.preview();p['roster_memberships'].append(dict(TeamUID='1139'))
        with self.assertRaises(ValueError):rf.preflight(p,self.action())


class ReleaseBinaryTests(unittest.TestCase):
    def test_variable_length_and_unrelated_damage(self):
        folder=Path(__file__).resolve().parent/'runs'/('release-binary-test-'+uuid.uuid4().hex)
        folder.mkdir()
        old=bytes(range(256))*8193
        at,length=123456,65
        prefix=bytearray(old[at:at+28]);struct.pack_into('<i',prefix,0,-1);struct.pack_into('<HH',prefix,5,0,1900);prefix[27]=0
        expected=old[:at]+prefix+old[at+28+length:]
        def write(name,data):
            path=folder/name
            with path.open('xb') as f:f.write(b'\0'*9+zlib.compress(data))
            return path
        source=write('source.dat',old);good=write('good.dat',expected)
        self.assertEqual(vr.verify_people(source,good,[(at,length)]),length)
        damaged=bytearray(expected);damaged[-1]^=1
        with self.assertRaises(ValueError):vr.verify_people(source,write('damaged.dat',damaged),[(at,length)])
        truncated=folder/'truncated.dat'
        with truncated.open('xb') as f:f.write(good.read_bytes()[:-3])
        with self.assertRaises(ValueError):vr.verify_people(source,truncated,[(at,length)])


if __name__=='__main__':unittest.main()
