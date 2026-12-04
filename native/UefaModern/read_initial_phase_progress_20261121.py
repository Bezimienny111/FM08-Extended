"""Bounded passive first-phase results/table/cards readback for the pinned trial."""
from pathlib import Path
from datetime import datetime, date
from collections import Counter
import hashlib
import json
import struct
import xml.etree.ElementTree as ET
import pefile
import argparse
import base64
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

root=Path(r'J:\FM08dev')
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--date', choices=['2007-10-05','2008-02-02'], default='2007-10-05')
args=parser.parse_args()
target=date.fromisoformat(args.date)
base=root/'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
module=root/'UEFA_Private_20261121_151945484291/Fm08UefaDraw.dll'
digest='f2ee2f7b554dadb34814d01650fba1c2d7221d6262bdf98a81b7a0ce37c6bef2'
saved=base/'modern-september01-money-20261121-153202-303786'
calendar=(saved/'calendar.bin').read_bytes()
assert struct.unpack_from('<4I',calendar)==(1,7936,2007,396)
schedule=[struct.unpack_from('<5I',calendar,16+i*20) for i in range(396)]
pe=pefile.PE(str(module))
exports={e.name.decode():e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
# Static 21Nov disassembly: read_cards imul7208; add preferred1153f228.
getter=pe.get_data(exports['fm08_uefa_runtime_read_cards'],180)
assert bytes.fromhex('69c0281c0000') in getter and bytes.fromhex('0528f25311') in getter
r=PrivateReadOnly(17524,module,digest)
try:
    packed=(target.year<<16)+(target-date(target.year,1,1)).days
    assert r.u32(DATE)==packed
    status=r.read(r.base+0x153E628,76)
    st=struct.unpack('<19i',status)
    assert st[0]==1 and st[2]>=1 and st[6]==0 and st[17]==2 and st[18]>0
    cards=r.read(r.base+0x153F228,7208*3)
    owner=r.u32(r.base+0x156E430);finance_address=r.u32(owner+132)
    finance=r.large(finance_address,8163136)
    priorfinance=(saved/'finance.bin').read_bytes()
    capture=r.large(r.exports['fm08_uefa_private_modern_capture'],8235508)
    currentcalendar=capture[8227572:]
    assert struct.unpack_from('<4I',currentcalendar)==(1,7936,2007,396)
    current_schedule=[struct.unpack_from('<5I',currentcalendar,16+i*20) for i in range(396)]
    before_dates={x[:4]:x[4] for x in schedule}
    after_dates={x[:4]:x[4] for x in current_schedule}
    assert len(before_dates)==len(after_dates)==396 and before_dates.keys()==after_dates.keys()
    rescheduled=[{'Cup':k[0],'Home':k[2],'Away':k[3],'OriginalDate':before_dates[k],'CurrentDate':after_dates[k]} for k in before_dates if before_dates[k]!=after_dates[k]]
    schedule=current_schedule # native scheduling may move a match after September
    if args.date=='2007-10-05':
        assert finance==priorfinance,'Initial credit receipts or TV quotes changed before phase completion'
    else:
        assert struct.unpack_from('<4i',finance)==(2,8163136,1,405)
        assert struct.unpack_from('<4i',finance,16)==(2007,1023,405,234)
        assert finance[32:288]==priorfinance[32:288] # policy and first seven frozen fact hashes
        assert finance[384:384+728*32]==priorfinance[384:384+728*32] # all entry/qualification/TV rows
        assert all(x==0 for x in finance[16+27120:])
    q=r.read(r.base+0x15446A0,25964)
    assert q==(saved/'qualifying.bin').read_bytes()
    comps,_=r.container(0x14,10000)
    selected={r.u32(c+0x14):c for c in comps if r.u32(c+0x14) in (1301394,1301396,99000001)}
    assert len(selected)==3
    manager=r.u32(0x01B1FAB8)
    assert r.read(manager+0x5CC,1)==b'\1'
    managers=[manager]
    history=r.u32(manager+0x5E0)
    historyhead=r.read(history,16);vt,data=struct.unpack_from('<II',historyhead);hn,hcap=struct.unpack_from('<h',historyhead,8)[0],struct.unpack_from('<h',historyhead,12)[0]
    assert vt==0x015FC470 and 0<=hn<=hcap<=301
    if hn:managers+=list(struct.unpack('<'+str(hn)+'I',r.read(data,hn*4)))
    years={struct.unpack('<H',r.read(m+0x5CA,2))[0]:m for m in managers}
    categories=r.read(0x01B1FB38,1)[0]
    assert 1<=categories<=127
    due=[x for x in schedule if x[4]<packed]
    expected={(c,h,a,d) for c,y,h,a,d in due};assert len(expected)==len(due)
    matches={}
    for daypacked in sorted({x[4] for x in due}):
        day=daypacked&65535;year=daypacked>>16;assert year in years
        buckets=r.u32(years[year]+day*4)
        for category in range(categories):
            arr=r.u32(buckets+category*4);head=r.read(arr,16)
            vt,data=struct.unpack_from('<II',head);n=struct.unpack_from('<h',head,8)[0];cap=struct.unpack_from('<h',head,12)[0]
            assert vt==0x015FC378 and 0<=n<=cap<=10000
            items=struct.unpack('<'+str(n)+'I',r.read(data,n*4)) if n else []
            for pointer in items:
                b=r.read(pointer,0x94);comp=struct.unpack_from('<I',b,8)[0]
                if comp not in selected.values() or b[0x68]!=0 or struct.unpack_from('<H',b,0x4C)[0]!=2007:continue
                assert struct.unpack_from('<I',b)[0]==0x0152CC74
                uid=r.u32(comp+0x14);home=r.u32(struct.unpack_from('<I',b,0x1C)[0]+0x14);away=r.u32(struct.unpack_from('<I',b,0x28)[0]+0x14)
                assert struct.unpack_from('<I',b,0x38)[0]==0x0121A5BC
                native_date=(struct.unpack_from('<H',b,0x3E)[0]<<16)|struct.unpack_from('<h',b,0x3C)[0]
                key=(uid,home,away,native_date);assert key in expected and key not in matches
                assert not b[0x6E]&3
                hr,ar=b[0x8D],b[0x93];assert (hr,ar)==(9,9) or (hr in (1,2,3,7) and ar==10) or (hr==10 and ar in (1,2,3,7))
                h,a,he,ae=[struct.unpack_from('<b',b,i)[0] for i in (0x88,0x8E,0x8A,0x90)]
                assert h>=0 and a>=0 and he==ae==-1
                matches[key]={'Cup':uid,'Home':home,'Away':away,'PackedDate':native_date,'HomeGoals':h,'AwayGoals':a}
    assert set(matches)==expected, {'Expected':len(expected),'Found':len(matches),'Missing':list(expected-set(matches))[:12]}
    cups=[]
    for cup,uid in enumerate((1301394,1301396,99000001)):
        games=[m for m in matches.values() if m['Cup']==uid]
        ledger=cards[cup*7208:(cup+1)*7208];count,problem=struct.unpack_from('<2i',ledger)
        assert problem==0 and count==len(games)
        pairs={tuple(sorted((m['Home'],m['Away']))) for m in games}
        ledgerpairs={struct.unpack_from('<2i',ledger,296+i*48) for i in range(count)}
        assert len(ledgerpairs)==count and pairs==ledgerpairs
        comp=selected[uid];assert r.u32(comp)==0x015F6D4C
        stage=r.u32(r.u32(comp+0xD0));assert r.u32(stage)==0x015FF21C and r.u32(stage+0x30)==comp
        assert r.read(stage+0x38,1)==bytes([36])
        rows=r.read(r.u32(stage+0x34),36*0x50)
        totals={}
        for i in range(36):
            row=rows[i*0x50:(i+1)*0x50];team=r.u32(struct.unpack_from('<I',row)[0]+0x14)
            values=[0,0,0,0,0,0,0]
            for m in games:
                if team not in (m['Home'],m['Away']):continue
                home=team==m['Home'];gf=m['HomeGoals'] if home else m['AwayGoals'];ga=m['AwayGoals'] if home else m['HomeGoals']
                values[0]+=1;values[1]+=3 if gf>ga else 1 if gf==ga else 0;values[2]+=gf;values[3]+=ga;values[4]+=gf if not home else 0;values[5]+=gf>ga;values[6]+=gf>ga and not home
            actual=[row[0x14],struct.unpack_from('<h',row,0x1E)[0],struct.unpack_from('<H',row,0x1A)[0],struct.unpack_from('<H',row,0x1C)[0],struct.unpack_from('<H',row,0x3A)[0],row[0x16],row[0x36]]
            assert actual==values,(uid,team,actual,values)
            assert team not in totals;totals[team]=values
        # XML is evidence of configured rates, not isolated bank-credit proof.
        resource=root/'UEFA_Private_20261121_141226182476'/('eur_champions_cup.xml' if cup==0 else 'eur_europa_league.xml' if cup==1 else 'eur_conference_league.xml')
        phase=ET.parse(resource).getroot().find("./list[@id='stages']/record[@index='0']")
        win=int(phase.find("./record[@id='win_prize_money']").get('cash'));draw=int(phase.find("./record[@id='draw_prize_money']").get('cash'))
        draws=sum(m['HomeGoals']==m['AwayGoals'] for m in games)
        resultcup={'Cup':uid,'NativePlayedMatches':len(games),'Draws':draws,'CardsRecorded':count,'All36NativeTableRowsExactResults':True,'ConfiguredWinEUR':win,'ConfiguredDrawEUR':draw,'ExpectedMatchPremiumTotalEUR':(len(games)-draws)*win+draws*2*draw,'ActualMatchBankCreditIndependentlyMeasured':False}
        if args.date=='2008-02-02':
            assert all(v[0]==(6 if cup==2 else 8) for v in totals.values())
            assert st[11+cup]==1
            phase_start=32+32+24
            slots=struct.unpack_from('<36i',capture,phase_start+84+cup*144)
            seeds={}
            for i in range(36):
                seed=struct.unpack_from('<19i',capture,phase_start+516+(cup*36+i)*76);seeds[seed[0]]=seed
            discipline=dict(zip(slots,struct.unpack_from('<36i',ledger,8)))
            recorded=dict.fromkeys(slots,0)
            for i in range(count):
                event=struct.unpack_from('<12i',ledger,296+i*48)
                for side in (0,1):recorded[event[side]]+=event[8+side]
            assert recorded==discipline
            def rankkey(team):
                v=totals[team];opponents=seeds[team][11:11+(6 if cup==2 else 8)]
                aggregate=[sum(totals[o][j] for o in opponents) for j in (1,2,3)]
                return (-v[1],-(v[2]-v[3]),-v[2],-v[4],-v[5],-v[6],-aggregate[0],-(aggregate[1]-aggregate[2]),-aggregate[1],discipline[team],-seeds[team][9],seeds[team][10])
            ranked=sorted(totals,key=rankkey)
            native_rank=list(struct.unpack_from('<36i',capture,phase_start+8736+cup*988+8))
            assert ranked==native_rank and ranked==list(totals)
            f=json.loads((base/'modern-save-E-readback-20261121-154221-493495/result/modern-facts.json').read_text(encoding='utf-8-sig'))
            rates=json.loads(base64.b64decode(f['Policies'][0]['Source']))['Rates'][('CL','EL','CONF')[cup]]
            pool=rates['RankShareBase']*666+rates['LeagueDraw']*draws
            shares=[pool*(36-i)//666 for i in range(36)]
            residual=pool-sum(shares)
            for i in sorted(range(36),key=lambda i:(-(pool*(36-i)%666),i))[:residual]:shares[i]+=1
            expected_awards={t:shares[i]+(rates['Top8Extra'] if i<8 else rates['Places9To16Extra'] if i<16 else 0) for i,t in enumerate(ranked)}
            actual_awards=[]
            for i in range(36):
                award=struct.unpack_from('<8i',finance,384+(728+cup*36+i)*32)
                assert award[1:5]==(uid,0,3,1) and award[5]==expected_awards[award[0]] and award[6]>0 and award[7]==1
                actual_awards.append({'TeamUid':award[0],'Euro':award[5],'NativeBase':award[6],'Paid':award[7]})
            resultcup.update({'All36UEFAFinalPositionsExact':True,'DisciplinaryPointsAll36MatchEvents':True,'NativeReturnedRankReceipts':36,'RankPaymentsEUR':sum(a['Euro'] for a in actual_awards),'RankPoolEUR':pool,'RankAwards':actual_awards})
        cups.append(resultcup)
    assert r.u32(DATE)==packed and status==r.read(r.base+0x153E628,76) and cards==r.read(r.base+0x153F228,7208*3)
    assert finance==r.large(finance_address,8163136)
    out=base/('modern-phase-'+args.date.replace('-','')+'-'+datetime.now().strftime('%Y%m%d-%H%M%S-%f'));out.mkdir()
    (out/'finance.bin').write_bytes(finance);(out/'cards.bin').write_bytes(cards);(out/'status.bin').write_bytes(status)
    (out/'matches.json').write_text(json.dumps(list(matches.values()),indent=2),encoding='utf-8')
    result={'Status':('FIRST_MODERN_LEAGUE_MATCHES_TABLES_CARDS_AND_PRIOR_CREDITS_RUNTIME_PASS' if args.date=='2007-10-05' else 'ALL396_PHASE_MATCHES_UEFA_TABLES_AND_108_RANK_CREDITS_RUNTIME_PASS'),'Pid':17524,'Date':args.date,'ModuleSha256':digest,'RuntimeStatus':st,'Matches':len(matches),'Cups':cups,'NativeRescheduledMatchesSinceSeptember':rescheduled,'PriorQualificationAndEntryReceiptsUnchanged':True,'TvQuotesUnchangedUnpaid':True,'ReadCalls':r.reads,'ReadBytes':r.bytes_read,'RemoteWrites':0,'RemoteCalls':0,'Limit':'Configured XML match premiums verified; isolated native match-credit measurement remains pending.'}
    (out/'RESULT.json').write_text(json.dumps(result,indent=2),encoding='utf-8');(base/('ACTIVE_MODERN_PHASE_OCT05.txt' if args.date=='2007-10-05' else 'ACTIVE_MODERN_PHASE_FEB02.txt')).write_text(str(out/'RESULT.json'),encoding='utf-8');print(json.dumps({**result,'Cups':[{k:v for k,v in c.items() if k!='RankAwards'} for c in cups]}))
finally:r.close()
