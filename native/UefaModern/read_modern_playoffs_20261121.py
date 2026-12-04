"""Read pinned trial playoff winners from native CUP records, no process calls."""
from pathlib import Path
from datetime import date, datetime
import json
import struct
import xml.etree.ElementTree as ET
import argparse
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

root=Path(r'J:\FM08dev');base=root/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
module=root/'UEFA_Private_20261121_151945484291/Fm08UefaDraw.dll'
digest='f2ee2f7b554dadb34814d01650fba1c2d7221d6262bdf98a81b7a0ce37c6bef2'
phase_proof=Path((base/'ACTIVE_MODERN_PHASE_FEB02.txt').read_text(encoding='utf-8-sig').strip()).parent
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--date',choices=['2008-02-22','2008-05-23'],default='2008-02-22')
args=parser.parse_args();target=date.fromisoformat(args.date);finals=args.date=='2008-05-23'
r=PrivateReadOnly(17524,module,digest)
try:
    packed=(target.year<<16)+(target-date(target.year,1,1)).days
    assert r.u32(DATE)==packed
    status=r.read(r.base+0x153E628,76);st=struct.unpack('<19i',status)
    assert st[0]==1 and st[6]==0 and st[11:14]==((63,63,63) if finals else (3,3,3)) and st[17]==2
    cards=r.read(r.base+0x153F228,21624)
    assert cards==(phase_proof/'cards.bin').read_bytes()
    owner=r.u32(r.base+0x156E430);financeaddr=r.u32(owner+132)
    finance=r.large(financeaddr,8163136);expected_finance=bytearray((phase_proof/'finance.bin').read_bytes())
    if finals:
        struct.pack_into('<i',expected_finance,12,513)
        struct.pack_into('<i',expected_finance,24,513)
        for row in range(620,728):
            at=384+row*32;assert struct.unpack_from('<i',expected_finance,at+28)[0]==0
            struct.pack_into('<i',expected_finance,at+28,1)
    assert finance==expected_finance,'Only the 108 frozen TV receipts and matching counters may change'
    captureaddr=r.exports['fm08_uefa_private_modern_capture'];capture=r.large(captureaddr,8235508)
    ch=struct.unpack_from('<8i',capture);assert ch[0:3]==(5,8235508,0) and ch[5]==(968 if finals else 848)
    comps,_=r.container(0x14,10000)
    selected={r.u32(c+0x14):c for c in comps if r.u32(c+0x14) in (1301394,1301396,99000001)}
    assert len(selected)==3
    proofs=[];stagebytes={}
    for cup,uid in enumerate((1301394,1301396,99000001)):
        comp=selected[uid];assert r.u32(comp)==0x015F6D4C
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
        phase=32+32+24;at=phase+8736+cup*988
        bracket=struct.unpack_from('<223i',capture,at);winners=struct.unpack_from('<23i',capture,at+892);complete=struct.unpack_from('<i',capture,at+984)[0]
        assert bracket[:2]==(1,uid) and complete==(23 if finals else 8) and all(v==0 for v in winners[complete:])
        ranked=bracket[2:38];assert set(entrants)==set(ranked[8:24])
        wins=[]
        for i in range(8):
            tie=bracket[39+i*8:39+(i+1)*8]
            assert tie[:3]==(0,i,2) and tie[3]==tie[5]==1
            h,a=tie[4],tie[6];winner=observed[frozenset((h,a))];assert winner==winners[i]
            wins.append({'HomeFirstLeg':h,'AwayFirstLeg':a,'NativeWinner':winner})
        resource=root/'UEFA_Private_20261121_141226182476'/('eur_champions_cup.xml' if cup==0 else 'eur_europa_league.xml' if cup==1 else 'eur_conference_league.xml')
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
                award=struct.unpack_from('<8i',finance,384+(620+cup*36+i)*32)
                assert award[1:5]==(uid,0,2,1) and award[5]>0 and award[6]>0 and award[7]==1
                tv.append({'TeamUid':award[0],'Euro':award[5],'NativeBase':award[6]})
            assert sum(q['Euro'] for q in tv)==(853000000,198000000,57000000)[cup]
            resultcup.update({'All23NativeWinnersExact':True,'FinalWinner':winners[22],'TvReturnedCredits':36,'TvPoolPaidEUR':sum(q['Euro'] for q in tv),'TvRows':tv})
        proofs.append(resultcup)
        stagebytes[f'{uid}-stage1.bin']=header;stagebytes[f'{uid}-ties.bin']=ties
    assert packed==r.u32(DATE) and status==r.read(r.base+0x153E628,76) and cards==r.read(r.base+0x153F228,21624)
    assert capture[:32]==r.read(captureaddr,32) and finance==r.large(financeaddr,8163136)
    out=base/(('modern-finals-may23-' if finals else 'modern-playoffs-feb22-')+datetime.now().strftime('%Y%m%d-%H%M%S-%f'));out.mkdir()
    for name,value in {'capture.bin':capture,'finance.bin':finance,'status.bin':status,**stagebytes}.items():(out/name).write_bytes(value)
    result={'Status':('ALL69_NATIVE_KNOCKOUT_WINNERS_AND_108_FROZEN_TV_CREDITS_RUNTIME_PASS' if finals else 'ALL24_NATIVE_PLAYOFF_WINNERS_AND_PRIOR394_CREDITS_RETAINED_RUNTIME_PASS'),'Pid':17524,'Date':args.date,'ModuleSha256':digest,'CaptureHeader':ch,'RuntimeStatus':st,'Cups':proofs,'All396PhaseCardsUnchanged':True,'WholeFinanceExactExceptApprovedTvReceiptChanges':True,'TvPaid':finals,'TotalReturnedFinancialCredits':502 if finals else 394,'RemoteWrites':0,'RemoteCalls':0,'ReadCalls':r.reads,'ReadBytes':r.bytes_read}
    (out/'RESULT.json').write_text(json.dumps(result,indent=2),encoding='utf-8');(base/('ACTIVE_MODERN_FINALS_MAY23.txt' if finals else 'ACTIVE_MODERN_PLAYOFFS_FEB22.txt')).write_text(str(out/'RESULT.json'),encoding='utf-8');print(json.dumps({**result,'Cups':[{k:v for k,v in c.items() if k!='TvRows'} for c in proofs]}))
finally:r.close()
