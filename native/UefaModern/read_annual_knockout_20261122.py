"""Read pinned trial playoff winners from native CUP records, no process calls."""
from pathlib import Path
from datetime import date, datetime
import json
import struct
import xml.etree.ElementTree as ET
import argparse
import hashlib
import re
import pefile
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

root=Path(r'J:\FM08dev');base=root/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--pid',type=int,required=True)
parser.add_argument('--module',type=Path,required=True)
parser.add_argument('--prior',type=Path,required=True)
parser.add_argument('--snapshot',type=Path,required=True)
parser.add_argument('--season',type=int,default=2008)
parser.add_argument('--manifest',type=Path)
parser.add_argument('--date',required=True)
args=parser.parse_args();target=date.fromisoformat(args.date)
finals=target in (date(args.season+1,5,23),date(args.season+1,5,26))
final_tag='MAY26' if finals and target.day==26 else 'MAY23'
assert 1900<=args.season<2200
assert target in (date(args.season+1,2,22),date(args.season+1,5,23),date(args.season+1,5,26))
module=args.module;digest=hashlib.sha256(module.read_bytes()).hexdigest()
assert digest in {'c3e6a759af62ebe2d23c3a2b5c1a15dea9644cef04b9b53bf1f7576c0c0fedb4',                 '9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7',
                 '77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34',
                 '2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761',
                 'd4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0',
                 '9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1','a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22'}
phase_proof=args.prior
metadata=json.loads((args.snapshot/'RESULT.json').read_text(encoding='utf-8-sig'))
assert metadata['Date']==args.date and metadata['Pid']==args.pid and metadata['ModuleSha256']==digest
map_path=Path(metadata['StaticMap'])
assert hashlib.sha256(map_path.read_bytes()).hexdigest()==metadata['StaticMapSha256']if digest=='c3e6a759af62ebe2d23c3a2b5c1a15dea9644cef04b9b53bf1f7576c0c0fedb4':    assert metadata['StaticMapSha256']=='9bb536c5a33d30484d9bcb43122f3439a4d29c35b023bc3850a0c11e6a1e3bd5'
if digest=='9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7':
    assert metadata['StaticMapSha256']=='886e7f69b276a50134c0c441dd0fb7c2e2b51dfdcd56577a94b0e68dc3322953'
mapping=map_path.read_text(encoding='utf-8-sig');pe=pefile.PE(str(module))
def symbol(name):
    hits=re.findall(r'^\s*\S+\s+'+re.escape(name)+r'\s+([0-9a-fA-F]+)\s+.*Fm08UefaRuntime.obj\s*$',mapping,re.MULTILINE)
    assert len(hits)==1;return int(hits[0],16)-pe.OPTIONAL_HEADER.ImageBase
rvas=metadata['DerivedRvas'];knockout_rva=symbol('_knockout')
manifest=json.loads((args.manifest or module.parent/'private-deployment.json').read_text(encoding='utf-8-sig'))
assert manifest['Module']['Sha256']==digest
r=PrivateReadOnly(args.pid,module,digest)
try:
    packed=(target.year<<16)+(target-date(target.year,1,1)).days
    assert r.u32(DATE)==packed
    status=r.read(r.base+rvas['_status'],76);st=struct.unpack('<19i',status)
    assert st[0]==1 and st[6]==0 and st[11:14]==((63,63,63) if finals else (3,3,3)) and st[17]==2
    cards=r.read(r.base+rvas['_cards'],21624)
    assert cards==(phase_proof/'cards.bin').read_bytes()
    owner=r.u32(r.base+rvas['_owner']);financeaddr=r.u32(owner+132)
    finance=r.large(financeaddr,8163136);expected_finance=bytearray((phase_proof/'finance.bin').read_bytes())
    prior_header=struct.unpack_from('<4i',expected_finance)
    assert prior_header[:2]==(2,8163136) and 0<prior_header[2]<=301
    indexes=[i for i in range(prior_header[2]) if struct.unpack_from('<i',expected_finance,16+i*27120)[0]==args.season]
    assert len(indexes)==1
    year_at=16+indexes[0]*27120
    prior_year=struct.unpack_from('<4i',expected_finance,year_at)
    assert prior_year[1]==1023
    if finals:
        struct.pack_into('<i',expected_finance,12,prior_header[3]+108)
        struct.pack_into('<i',expected_finance,year_at+8,prior_year[2]+108)
        for row in range(620,728):
            at=year_at+368+row*32;assert struct.unpack_from('<i',expected_finance,at+28)[0]==0
            struct.pack_into('<i',expected_finance,at+28,1)
    assert finance==expected_finance,'Only the 108 frozen TV receipts and matching counters may change'
    qualifying=r.read(r.base+rvas['_qualifying'],25964)
    assert qualifying==(phase_proof/'qualifying.bin').read_bytes()==(args.snapshot/'qualifying.bin').read_bytes()
    knockout=r.read(r.base+knockout_rva,988*3)
    assert finance==(args.snapshot/'finance.bin').read_bytes() and cards==(args.snapshot/'cards.bin').read_bytes()
    comps,_=r.container(0x14,10000)
    selected={r.u32(c+0x14):c for c in comps if r.u32(c+0x14) in (1301394,1301396,99000001)}
    assert len(selected)==3
    proofs=[];stagebytes={}
    for cup,uid in enumerate((1301394,1301396,99000001)):
        comp=selected[uid];assert r.u32(comp)==0x015F6D4C and struct.unpack('<H',r.read(comp+0xD8,2))[0]==args.season
        stages=r.u32(comp+0xD0);stage=r.u32(stages+4)
        header=r.read(stage,0x48)
        assert struct.unpack_from('<I',header)[0]==0x015F6914 and header[0x18]==1 and header[0x20]==1
        assert struct.unpack_from('<I',header,0x30)[0]==comp and struct.unpack_from('<h',header,0x3C)[0]==16
        seats=r.read(struct.unpack_from('<I',header,0x38)[0],16*8)
        entrants=[r.u32(struct.unpack_from('<I',seats,i*8)[0]+0x14) for i in range(16)]
        assert len(set(entrants))==16
        ties=r.read(r.u32(struct.unpack_from('<I',header,0x40)[0]),8*0x46)
        observed={}
        for i in range(8):
            a,b=struct.unpack_from('<h',ties,i*0x46)[0],struct.unpack_from('<h',ties,i*0x46+8)[0];winner=ties[i*0x46+0x10]
            assert 0<=a<16 and 0<=b<16 and a!=b and winner in (0,1)
            key=frozenset((entrants[a],entrants[b]));assert key not in observed
            observed[key]=entrants[a] if winner==0 else entrants[b]
        at=cup*988
        bracket=struct.unpack_from('<223i',knockout,at);winners=struct.unpack_from('<23i',knockout,at+892);complete=struct.unpack_from('<i',knockout,at+984)[0]
        assert bracket[:2]==(1,uid) and complete==(23 if finals else 8) and all(v==0 for v in winners[complete:])
        ranked=bracket[2:38];assert set(entrants)==set(ranked[8:24])
        wins=[]
        for i in range(8):
            tie=bracket[39+i*8:39+(i+1)*8]
            assert tie[:3]==(0,i,2) and tie[3]==tie[5]==1
            h,a=tie[4],tie[6];winner=observed[frozenset((h,a))];assert winner==winners[i]
            wins.append({'HomeFirstLeg':h,'AwayFirstLeg':a,'NativeWinner':winner})
        resource=Path(manifest['Cups'][str(uid)]['Path'])
        assert hashlib.sha256(resource.read_bytes()).hexdigest()==manifest['Cups'][str(uid)]['Sha256']
        xml=ET.parse(resource).getroot().find("./list[@id='stages']/record[@index='1']/list[@id='rounds']/record")
        appearance=xml.find("./record[@id='appearance_money']");assert appearance.get('currency')=='euro'
        rate=int(appearance.get('cash'));assert rate==(1000000,300000,200000)[cup]
        resultcup={'Cup':uid,'NativeCompletedTies':complete,'EntrantsFromFinalPlaces9To24':True,'NativeWinnersExactOwnedBracket':True,'Winners':wins,'ConfiguredPlayoffParticipationEUR':rate,'ExpectedSixteenClubPremiumEUR':16*rate,'ActualXmlCashIndependentlyMeasured':False}
        if finals:
            for index,start,count in [(2,8,8),(3,16,4),(4,20,2),(5,22,1)]:
                sn=r.u32(stages+index*4);h=r.read(sn,0x48)
                assert struct.unpack_from('<I',h)[0]==0x015F6914 and h[0x18]==index and h[0x20]==1 and struct.unpack_from('<I',h,0x30)[0]==comp
                n=struct.unpack_from('<h',h,0x3C)[0];assert n==count*2
                seats2=r.read(struct.unpack_from('<I',h,0x38)[0],n*8)
                field=[r.u32(struct.unpack_from('<I',seats2,i*8)[0]+0x14) for i in range(n)]
                assert len(set(field))==n
                tb=r.read(r.u32(struct.unpack_from('<I',h,0x40)[0]),count*0x46);native={}
                for i in range(count):
                    a,b=struct.unpack_from('<h',tb,i*0x46)[0],struct.unpack_from('<h',tb,i*0x46+8)[0];w=tb[i*0x46+0x10]
                    assert 0<=a<n and 0<=b<n and a!=b and w in (0,1)
                    k=frozenset((field[a],field[b]));assert k not in native;native[k]=field[a] if w==0 else field[b]
                expectedfield=set()
                for i in range(start,start+count):
                    tie=bracket[39+i*8:39+(i+1)*8]
                    def resolve(kind,value):return value if kind==1 else winners[value]
                    home,away=resolve(tie[3],tie[4]),resolve(tie[5],tie[6])
                    assert native[frozenset((home,away))]==winners[i];expectedfield.update((home,away))
                assert set(field)==expectedfield
                stagebytes[f'{uid}-stage{index}.bin']=h;stagebytes[f'{uid}-ties{index}.bin']=tb
            tv=[]
            for i in range(36):
                award=struct.unpack_from('<8i',finance,year_at+368+(620+cup*36+i)*32)
                assert award[1:5]==(uid,0,2,1) and award[5]>0 and award[6]>0 and award[7]==1
                tv.append({'TeamUid':award[0],'Euro':award[5],'NativeBase':award[6]})
            assert sum(q['Euro'] for q in tv)==(853000000,198000000,57000000)[cup]
            resultcup.update({'All23NativeWinnersExact':True,'FinalWinner':winners[22],'TvReturnedCredits':36,'TvPoolPaidEUR':sum(q['Euro'] for q in tv),'TvRows':tv})
        proofs.append(resultcup)
        stagebytes[f'{uid}-stage1.bin']=header;stagebytes[f'{uid}-ties.bin']=ties
    assert packed==r.u32(DATE) and status==r.read(r.base+rvas['_status'],76) and cards==r.read(r.base+rvas['_cards'],21624)
    assert knockout==r.read(r.base+knockout_rva,988*3) and finance==r.large(financeaddr,8163136)
    assert qualifying==r.read(r.base+rvas['_qualifying'],25964)
    out=base/((('annual-finals-'+final_tag.lower()+'-') if finals else 'annual-playoffs-feb22-')+datetime.now().strftime('%Y%m%d-%H%M%S-%f'));out.mkdir()
    for name,value in {'knockout.bin':knockout,'finance.bin':finance,'status.bin':status,**stagebytes}.items():(out/name).write_bytes(value)
    credits=sum(struct.unpack_from('<i',finance,16+y*27120+368+i*32+28)[0] for y in range(prior_header[2]) for i in range(836))
    result={'Status':('ALL69_NATIVE_KNOCKOUT_WINNERS_AND_108_FROZEN_TV_CREDITS_RUNTIME_PASS' if finals else 'ALL24_NATIVE_PLAYOFF_WINNERS_AND_PRIOR_CREDITS_RETAINED_RUNTIME_PASS'),'Season':args.season,'Pid':args.pid,'Date':args.date,'ModuleSha256':digest,'Prior':str(phase_proof),'Snapshot':str(args.snapshot),'RuntimeStatus':st,'Cups':proofs,'All396PhaseCardsUnchanged':True,'QualifyingUnchanged':True,'WholeFinanceExactExceptApprovedTvReceiptChanges':True,'TvPaid':finals,'TotalReturnedFinancialCredits':credits,'RemoteWrites':0,'RemoteCalls':0,'ReadCalls':r.reads,'ReadBytes':r.bytes_read}
    (out/'RESULT.json').write_text(json.dumps(result,indent=2),encoding='utf-8');(base/(('ACTIVE_ANNUAL_FINALS_'+final_tag+'.txt') if finals else 'ACTIVE_ANNUAL_PLAYOFFS_FEB22.txt')).write_text(str(out/'RESULT.json'),encoding='utf-8');print(json.dumps({**result,'Cups':[{k:v for k,v in c.items() if k!='TvRows'} for c in proofs]}))
finally:r.close()
