"""Passive season-bound phase results/table/cards readback; no calls/writes."""
import argparse
from collections import Counter
from datetime import datetime, date as calendar_date
import hashlib
import json
from pathlib import Path
import re
import struct
import pefile

from private_readonly_process import PrivateReadOnly

ROOT = Path('J:/FM08dev')
EVIDENCE = ROOT / 'FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120'
BUILDS = {
    '9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7': 'native-draw-20261123-143818645',
    'a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22': 'native-draw-20261123-092615910',
    '77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34': 'native-draw-20261122-114837105',
    '2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761': 'native-draw-20261122-143144385',
    'd4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0': 'native-draw-20261122-175124628',
    '9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1': 'native-draw-20261122-201955722',
}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--pid', type=int, required=True)
    p.add_argument('--module', type=Path, required=True)
    p.add_argument('--calendar', type=Path, required=True)
    p.add_argument('--snapshot', type=Path, required=True)
    p.add_argument('--prior', type=Path, required=True)
    p.add_argument('--season', type=int, default=2008)
    p.add_argument('--date', default='2008-10-05')
    p.add_argument('--manifest', type=Path)
    a = p.parse_args()
    sha = hashlib.sha256(a.module.read_bytes()).hexdigest()
    assert sha in BUILDS
    assert 1900 <= a.season < 2200
    post_playoffs = a.date == calendar_date(a.season+1,2,22).isoformat()
    post_finals = a.date == calendar_date(a.season+1,5,26).isoformat()
    assert a.date in (calendar_date(a.season,10,5).isoformat(),calendar_date(a.season+1,2,2).isoformat(),
                      calendar_date(a.season+1,2,22).isoformat(),calendar_date(a.season+1,5,26).isoformat())
    captured = json.loads((a.snapshot/'RESULT.json').read_text(encoding='utf-8-sig'))
    final = post_finals or post_playoffs or a.date == calendar_date(a.season+1,2,2).isoformat()
    assert captured['Date'] == a.date and captured['ModuleSha256'] == sha
    cal = json.loads((a.calendar/'RESULT.json').read_text(encoding='utf-8-sig'))
    assert cal['CompleteExactCalendar'] and cal['NativeDate'] == captured['PackedDate']
    assert cal['Pid'] == captured['Pid'] == a.pid and cal['ModuleSha256'] == sha
    schedule = json.loads((a.calendar/'fixtures.json').read_text(encoding='utf-8-sig'))
    assert len(schedule) == 396
    packed = captured['PackedDate']
    due = [x for x in schedule if x['Date'] < packed]
    expected = {(x['Cup'], x['Home'], x['Away'], x['Date']) for x in due}
    assert len(expected) == len(due) == (396 if final else 90)
    assert Counter(x['Cup'] for x in due) == ({1301394:144,1301396:144,99000001:108} if final else {1301394:36,1301396:36,99000001:18})
    prior_finance = (a.prior/'finance.bin').read_bytes()
    frozen_full = (a.prior/'full.bin').read_bytes()
    assert len(frozen_full)==64372 and struct.unpack_from('<3i',frozen_full)==(2,64372,a.season)
    deployment_path = a.manifest or a.module.parent/'private-deployment.json'
    deployment = json.loads(deployment_path.read_text(encoding='utf-8-sig'))
    rate_ref = deployment['ModernMoney']['Rates']; rate_path = Path(rate_ref['Path'])
    assert hashlib.sha256(rate_path.read_bytes()).hexdigest()==rate_ref['Sha256']
    rates_all = json.loads(rate_path.read_text(encoding='utf-8-sig'))['Rates']
    map_path=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117'/BUILDS[sha]/'Fm08UefaDraw.map'
    assert hashlib.sha256(map_path.read_bytes()).hexdigest()==captured['StaticMapSha256']
    native_base=pefile.PE(str(a.module)).OPTIONAL_HEADER.ImageBase
    matches=re.findall(r'^\s*\S+\s+_knockout\s+([0-9a-fA-F]+)\s+.*Fm08UefaRuntime.obj\s*$',map_path.read_text(encoding='utf-8-sig'),re.MULTILINE)
    assert len(matches)==1
    knockout_rva=int(matches[0],16)-native_base
    prior_header=struct.unpack_from('<4i',prior_finance)
    assert prior_header[:2]==(2,8163136) and 0<prior_header[2]<=301
    season_indexes=[i for i in range(prior_header[2]) if struct.unpack_from('<i',prior_finance,16+i*27120)[0]==a.season]
    assert len(season_indexes)==1
    year_at=16+season_indexes[0]*27120
    prior_credit_count=sum(struct.unpack_from('<i',prior_finance,16+y*27120+368+i*32+28)[0]
                           for y in range(prior_header[2]) for i in range(836))
    r = PrivateReadOnly(a.pid, a.module, sha)
    try:
        assert r.u32(0x1B1EE14) == packed
        status = r.read(r.base+captured['DerivedRvas']['_status'],76)
        cards = r.read(r.base+captured['DerivedRvas']['_cards'],21624)
        q = r.read(r.base+captured['DerivedRvas']['_qualifying'],25964)
        owner = r.u32(r.base+captured['DerivedRvas']['_owner'])
        finance_addr = r.u32(owner+132)
        finance = r.large(finance_addr,8163136)
        assert finance == (a.snapshot/'finance.bin').read_bytes()
        if not final:
            assert finance==prior_finance
        else:
            if post_finals:
                # The May check uses an actual pre-rank/pre-TV capture. Permit
                # precisely the 108 already frozen TV acknowledgements, keeping
                # every quote and every other earlier receipt byte-identical.
                expected_prior = bytearray(prior_finance)
                struct.pack_into('<i',expected_prior,12,prior_header[3]+108)
                prior_events = struct.unpack_from('<i',expected_prior,year_at+8)[0]
                struct.pack_into('<i',expected_prior,year_at+8,prior_events+108)
                for row in range(620,728):
                    receipt_at=year_at+368+row*32+28
                    assert struct.unpack_from('<i',expected_prior,receipt_at)[0]==0
                    struct.pack_into('<i',expected_prior,receipt_at,1)
                prior_finance=bytes(expected_prior)
                prior_header=struct.unpack_from('<4i',prior_finance)
            prior_year=struct.unpack_from('<4i',prior_finance,year_at)
            assert prior_year[0] == a.season and prior_year[1] & 127 == 127 and not prior_year[1] & ~1023
            # January entry already completed/rank-paid Conference. Preserve
            # those rows/facts; only unpaid rank groups may add36credits each.
            unpaid_rank_cups = [c for c in range(3) if not prior_year[1] & (1 << (7+c))]
            added_events=37*len(unpaid_rank_cups)
            assert struct.unpack_from('<4i',finance)==(2,8163136,prior_header[2],prior_header[3]+added_events)
            assert finance[16:year_at]==prior_finance[16:year_at]
            assert struct.unpack_from('<4i',finance,year_at)==(a.season,1023,prior_year[2]+added_events,prior_year[3])
            assert finance[year_at+16:year_at+48+7*32]==prior_finance[year_at+16:year_at+48+7*32]
            for c in range(3):
                if c not in unpaid_rank_cups:
                    fact_at=year_at+48+(7+c)*32
                    rows_at=year_at+368+(728+c*36)*32
                    assert finance[fact_at:fact_at+32]==prior_finance[fact_at:fact_at+32]
                    assert finance[rows_at:rows_at+36*32]==prior_finance[rows_at:rows_at+36*32]
            assert finance[year_at+368:year_at+368+728*32]==prior_finance[year_at+368:year_at+368+728*32]
            assert finance[year_at+27120:]==prior_finance[year_at+27120:]
        assert q == (a.snapshot/'qualifying.bin').read_bytes() == (a.prior/'qualifying.bin').read_bytes()
        assert cards == (a.snapshot/'cards.bin').read_bytes()
        st = struct.unpack('<19i', status)
        # Diagnostic observations restart after load and event_sequence also
        # includes stage completions. Exact persistent coverage is proved below
        # from every ledger event, every native result and all 108 table rows.
        assert st[0] == 1 and st[6] == 0 and st[17] == 2 and st[18] > 0
        knockout=r.read(r.base+knockout_rva,988*3)
        comps,_ = r.container(0x14,10000)
        selected = {r.u32(c+0x14):c for c in comps if r.u32(c+0x14) in (1301394,1301396,99000001)}
        assert len(selected)==3
        # Calendar history objects can be replaced even within the same loaded
        # world. Captured addresses are evidence, never reusable live handles.
        calendar_root = r.u32(0x01B1FAB8)
        assert r.read(calendar_root+0x5CC,1)==b'\x01'
        history_array = r.u32(calendar_root+0x5E0)
        history_header = r.read(history_array,16)
        history_vt,history_data,history_count,history_capacity=struct.unpack('<IIh2xh2x',history_header)
        assert history_vt==0x015FC470 and 0<=history_count<=history_capacity<=301
        history_items=r.read(history_data,history_count*4) if history_count else b''
        history=struct.unpack('<'+'I'*history_count,history_items) if history_count else ()
        years={}
        for manager in (calendar_root,*history):
            manager_year=struct.unpack('<H',r.read(manager+0x5CA,2))[0]
            if manager_year not in (a.season,a.season+1):
                continue
            assert manager_year not in years,'Duplicate current rooted calendar year'
            years[manager_year]=manager
        assert {x['Date']>>16 for x in due}<=years.keys()
        categories = cal['Categories']
        matches = {}
        for daypacked in sorted({x['Date'] for x in due}):
            day,year = daypacked&65535,daypacked>>16
            buckets = r.u32(years[year]+day*4)
            for category in range(categories):
                arr = r.u32(buckets+category*4)
                vt,data,n,cap = struct.unpack('<IIh2xh2x', r.read(arr,16))
                assert vt == 0x15FC378 and 0<=n<=cap<=10000
                items = struct.unpack('<'+'I'*n,r.read(data,n*4)) if n else ()
                for pointer in items:
                    b = r.read(pointer,0x94)
                    comp = struct.unpack_from('<I',b,8)[0]
                    if comp not in selected.values() or b[0x68] or struct.unpack_from('<H',b,0x4C)[0]!=a.season:
                        continue
                    assert struct.unpack_from('<I',b)[0] == 0x152CC74
                    uid = r.u32(comp+0x14)
                    h,a_uid = (r.u32(struct.unpack_from('<I',b,off)[0]+0x14) for off in (0x1C,0x28))
                    assert struct.unpack_from('<I',b,0x38)[0] == 0x121A5BC
                    date = (struct.unpack_from('<H',b,0x3E)[0]<<16)|struct.unpack_from('<h',b,0x3C)[0]
                    key = (uid,h,a_uid,date)
                    assert key in expected and key not in matches and not b[0x6E]&3
                    hr,ar = b[0x8D],b[0x93]
                    assert (hr,ar)==(9,9) or (hr in (1,2,3,7) and ar==10) or (hr==10 and ar in (1,2,3,7))
                    hg,ag,he,ae = (struct.unpack_from('<b',b,i)[0] for i in (0x88,0x8E,0x8A,0x90))
                    assert hg>=0 and ag>=0 and he==ae==-1
                    matches[key] = {'Cup':uid,'Home':h,'Away':a_uid,'Date':date,'HomeGoals':hg,'AwayGoals':ag}
        assert set(matches)==expected
        cups=[]
        for cup,uid in enumerate((1301394,1301396,99000001)):
            games=[m for m in matches.values() if m['Cup']==uid]
            ledger=cards[cup*7208:(cup+1)*7208]
            count,problem=struct.unpack_from('<2i',ledger)
            assert problem==0 and count==len(games)
            events=[struct.unpack_from('<12i',ledger,296+i*48) for i in range(count)]
            assert {tuple(sorted((m['Home'],m['Away']))) for m in games}=={e[:2] for e in events}
            comp=selected[uid]; assert r.u32(comp)==0x15F6D4C
            phase=r.u32(r.u32(comp+0xD0))
            assert r.u32(phase)==0x15FF21C and r.u32(phase+0x30)==comp and r.read(phase+0x38,1)==b'$'
            rows=r.read(r.u32(phase+0x34),36*0x50); seen=set(); totals={}
            for i in range(36):
                row=rows[i*0x50:(i+1)*0x50]; team=r.u32(struct.unpack_from('<I',row)[0]+0x14)
                assert team not in seen; seen.add(team); values=[0]*7
                for m in games:
                    if team not in (m['Home'],m['Away']): continue
                    home=team==m['Home']; gf=m['HomeGoals'] if home else m['AwayGoals']; ga=m['AwayGoals'] if home else m['HomeGoals']
                    delta=(1,3 if gf>ga else 1 if gf==ga else 0,gf,ga,gf if not home else 0,int(gf>ga),int(gf>ga and not home))
                    values=[x+y for x,y in zip(values,delta)]
                actual=[row[0x14],struct.unpack_from('<h',row,0x1E)[0],struct.unpack_from('<H',row,0x1A)[0],struct.unpack_from('<H',row,0x1C)[0],struct.unpack_from('<H',row,0x3A)[0],row[0x16],row[0x36]]
                assert actual==values,(uid,team,actual,values)
                totals[team]=values
            frozen=set(cal['CapturedSlots'][str(uid)])
            assert seen==frozen
            recorded=dict.fromkeys(seen,0)
            for event in events:
                for side in (0,1): recorded[event[side]]+=event[8+side]
            assert recorded==dict(zip(cal['CapturedSlots'][str(uid)],struct.unpack_from('<36i',ledger,8)))
            resultcup={'Cup':uid,'Matches':len(games),'CardFixtures':count,'All36TableRowsExact':True,'DisciplinaryTotalsMatchAllEvents':True,'Same36ClubSetDespiteSortedTable':True}
            if final:
                assert all(v[0]==(6 if cup==2 else 8) for v in totals.values()) and st[11+cup]==(63 if post_finals else 3 if post_playoffs else 1)
                seeds={}
                for i in range(36):
                    seed=struct.unpack_from('<19i',frozen_full,24+516+(cup*36+i)*76); seeds[seed[0]]=seed
                assert set(seeds)==seen
                def rankkey(team):
                    v=totals[team]; opponents=seeds[team][11:11+(6 if cup==2 else 8)]
                    aggregate=[sum(totals[o][j] for o in opponents) for j in (1,2,3)]
                    return (-v[1],-(v[2]-v[3]),-v[2],-v[4],-v[5],-v[6],-aggregate[0],-(aggregate[1]-aggregate[2]),-aggregate[1],recorded[team],-seeds[team][9],seeds[team][10])
                ranked=sorted(totals,key=rankkey)
                native_rank=list(struct.unpack_from('<36i',knockout,cup*988+8))
                assert ranked==native_rank==list(totals)
                rates=rates_all[('CL','EL','CONF')[cup]]
                draws=sum(m['HomeGoals']==m['AwayGoals'] for m in games)
                pool=rates['RankShareBase']*666+rates['LeagueDraw']*draws
                shares=[pool*(36-i)//666 for i in range(36)]
                residual=pool-sum(shares)
                for i in sorted(range(36),key=lambda i:(-(pool*(36-i)%666),i))[:residual]: shares[i]+=1
                expected_awards={t:shares[i]+(rates['Top8Extra'] if i<8 else rates['Places9To16Extra'] if i<16 else 0) for i,t in enumerate(ranked)}
                awards=[]
                for i in range(36):
                    award=struct.unpack_from('<8i',finance,year_at+368+(728+cup*36+i)*32)
                    assert award[1:5]==(uid,0,3,1) and award[0] in expected_awards and award[5]==expected_awards[award[0]] and award[6]>0 and award[7]==1
                    awards.append({'TeamUid':award[0],'Euro':award[5],'NativeBase':award[6]})
                assert {x['TeamUid'] for x in awards}==seen
                resultcup.update({'All36UEFARanksExact':True,'RankPoolEUR':pool,'RankAwards':awards,'RankPaymentsEUR':sum(x['Euro'] for x in awards)})
            cups.append(resultcup)
        assert r.u32(0x1B1EE14)==packed and r.read(r.base+captured['DerivedRvas']['_status'],76)==status
        assert cards==r.read(r.base+captured['DerivedRvas']['_cards'],21624) and finance==r.large(finance_addr,8163136)
        assert knockout==r.read(r.base+knockout_rva,988*3)
        assert r.u32(0x01B1FAB8)==calendar_root and r.u32(calendar_root+0x5E0)==history_array
        assert r.read(history_array,16)==history_header
        assert not history_count or r.read(history_data,history_count*4)==history_items
        out=EVIDENCE/('annual-phase-'+('may26-' if post_finals else 'feb22-' if post_playoffs else 'feb02-' if final else 'oct05-')+datetime.now().strftime('%Y%m%d-%H%M%S-%f')); out.mkdir()
        result={'Status':('ALL396_MATCHES_108_UEFA_RANKS_AND_RANK_CREDITS_RUNTIME_PASS' if final else '90_MATCHES_108_TABLE_ROWS_CARDS_AND_PRIOR_RECEIPTS_RUNTIME_PASS'),'Season':a.season,'Date':a.date,'Pid':a.pid,'ModuleSha256':sha,'Cups':cups,'PriorReturnedCreditCount':prior_credit_count,'PriorCreditRowsAndQualifyingExact':True,'EntirePriorFinanceExact':not final,'TvUnpaidAndQuotesUnchanged':not post_finals,'TvFrozenQuotesUnchanged':True,'TvReceiptsPaid':post_finals,'Calendar':str(a.calendar),'Snapshot':str(a.snapshot),'Prior':str(a.prior),'NativeMap':str(map_path),'NativeKnockoutRva':knockout_rva,'RateSourceSha256':rate_ref['Sha256'],'ReadCalls':r.reads,'ReadBytes':r.bytes_read,'RemoteWrites':0,'RemoteCalls':0,'Limit':'Match XML premiums are not independently bank-isolated by this readback.'}
        (out/'RESULT.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
        (out/'matches.json').write_text(json.dumps(list(matches.values()),indent=2),encoding='utf-8')
        (EVIDENCE/('ACTIVE_ANNUAL_PHASE_MAY26.txt' if post_finals else 'ACTIVE_ANNUAL_PHASE_FEB22.txt' if post_playoffs else 'ACTIVE_ANNUAL_PHASE_FEB02.txt' if final else 'ACTIVE_ANNUAL_PHASE_OCT05.txt')).write_text(str(out/'RESULT.json'),encoding='utf-8')
        print(json.dumps({**result,'Cups':[{k:v for k,v in c.items() if k!='RankAwards'} for c in cups]}))
    finally:
        r.close()


if __name__=='__main__':
    main()
