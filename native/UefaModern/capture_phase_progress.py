"""Read-only phase/finance/calendar evidence using an immediately pinned capture.

No remote calls, RNG, process writes, suspension, calendar allocation or file deletion.
"""
import argparse
import hashlib
import json
import re
import struct
from collections import Counter
from datetime import date, timedelta
from pathlib import Path
from read_annual_inputs import Reader

ROOT = Path(r'J:\FM08dev')

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--capture', type=Path, required=True)
    parser.add_argument('--map', type=Path, required=True)
    args = parser.parse_args()
    out = args.capture.resolve()
    meta = json.loads((out / 'RESULT.json').read_text())
    assert hashlib.sha256(Path(meta['Module']).read_bytes()).hexdigest() == meta['ModuleSha256']
    mapping = args.map.read_text()
    def address(symbol):
        match = re.search(r'^\s*\w+:\w+\s+'+re.escape(symbol)+r'\s+([0-9a-fA-F]{8})\b',mapping,re.M)
        assert match, symbol
        return meta['Base'] + int(match[1],16) - 0x10000000
    rd = Reader(meta['Pid'])
    try:
        assert rd.read(meta['Base'],2) == b'MZ'
        assert rd.u32(0x1B1EE14) == meta['NativeDate']
        assert rd.read(address('_status'),76) == (out/'status.bin').read_bytes()
        config = rd.read(address('_config'),8716)
        (out/'CONFIG.bin').write_bytes(config)
        ids = list(struct.unpack_from('<108i',config,40))
        assert len(set(ids)) == 108 and min(ids)>0
        slot_uids = [ids[i:i+36] for i in range(0,108,36)]
        owner = rd.u32(address('_financial_owner'))
        owner_raw = rd.read(owner,124)
        finance_pointer, ack, epoch, watermark, enabled, pending, next_year = struct.unpack_from('<7I',owner_raw,96)
        assert epoch == meta['Status'][18] and enabled==1 and pending==0
        finance = rd.read(finance_pointer,1000540)
        assert struct.unpack_from('<4I',finance)==(1,1000540,1,75)
        year,flags,bookabi = struct.unpack_from('<3I',finance,16)
        assert year==2007 and flags==3 and bookabi==1
        receipts=[dict(zip(('Uid','Paid','EntryBase','TvBase'),struct.unpack_from('<4I',finance,28+i*16))) for i in range(108)]
        assert [x['Uid'] for x in receipts]==ids
        for i,receipt in enumerate(receipts):
            assert receipt['Paid']==(1 if i<72 else 0) and receipt['TvBase']==0
            assert (receipt['EntryBase']>0) == (i<72)
            if i<72:
                quote_offset=16+(2340 if i<36 else 2628)+(i%36)*8
                assert struct.unpack_from('<2I',finance,quote_offset)==(receipt['Uid'],receipt['EntryBase'])
        (out/'FINANCE_STATE.bin').write_bytes(finance)
        (out/'FINANCIAL_OWNER_HEADER.bin').write_bytes(owner_raw)
        cups,_=rd.container(0x14,10000)
        cup_pointers={};phases=[]
        for comp in cups:
            uid=rd.u32(comp+0x14)
            if uid not in (1301394,1301396,99000001):continue
            assert rd.u32(comp)==0x15F6D4C and struct.unpack('<H',rd.read(comp+0xD8,2))[0]==year
            phase=rd.u32(rd.u32(comp+0xD0));raw=rd.read(phase,0x48)
            assert struct.unpack_from('<I',raw)[0]==0x15FF21C and raw[0x18]==0 and raw[0x38]==36 and struct.unpack_from('<I',raw,0x30)[0]==comp
            rows=rd.read(struct.unpack_from('<I',raw,0x34)[0],36*0x50)
            team_ids=[rd.u32(struct.unpack_from('<I',rows,i*0x50)[0]+0x14) for i in range(36)]
            index=(1301394,1301396,99000001).index(uid)
            assert len(set(team_ids))==36 and set(team_ids)==set(slot_uids[index])=={x['Uid'] for x in meta['Teams'][index]}
            rules=rd.read(struct.unpack_from('<I',raw,0x3C)[0],0x11)
            assert rules[0xB]==36 and rules[0x10]==(6 if index==2 else 8)
            cup_pointers[comp]=uid
            phases.append({'Cup':uid,'Phase':phase,'Count':36,'UIDs':team_ids,'RuleGames':rules[0x10]})
            (out/f'PHASE_{uid}.bin').write_bytes(raw)
            (out/f'ROWS_{uid}.bin').write_bytes(rows)
        assert len(phases)==3
        plans=(out/'annual_phase_plans.bin').read_bytes();expected={}
        for cup in range(3):
            cells=struct.unpack_from('<1024b',plans,cup*1104+20)
            for day in range(6 if cup==2 else 8):
                for slot in range(36):
                    opponent=cells[day*64+slot]
                    if opponent>0:
                        key=((1301394,1301396,99000001)[cup],slot_uids[cup][slot],slot_uids[cup][opponent-1])
                        assert key not in expected
                        expected[key]=day+1
        assert len(expected)==396
        def array(at,vt,bound):
            raw=rd.read(at,16);v,data,count,capacity=struct.unpack('<IIh2xh2x',raw)
            assert v==vt and 0<=count<=capacity<=bound
            return list(struct.unpack('<'+str(count)+'I',rd.read(data,count*4))) if count else []
        manager=rd.u32(0x1B1FAB8)
        assert rd.read(manager+0x5CC,1)==b'\x01'
        history=array(rd.u32(manager+0x5E0),0x15FC470,301)
        managers=[manager]+history
        categories=struct.unpack('<b',rd.read(0x1B1FB38,1))[0];assert 0<categories<=127
        observed={};years=[];seen_fixtures=set();scanned=0
        for cal in managers:
            cal_year=struct.unpack('<H',rd.read(cal+0x5CA,2))[0]
            if cal_year not in (year,year+1):continue
            assert cal_year not in years;years.append(cal_year)
            days=struct.unpack('<366I',rd.read(cal,366*4))
            for day,buckets in enumerate(days):
                assert buckets
                for arr in struct.unpack('<'+str(categories)+'I',rd.read(buckets,categories*4)):
                    for fixture in array(arr,0x15FC378,16384):
                        scanned+=1;assert scanned<=1000000
                        if fixture in seen_fixtures:continue
                        seen_fixtures.add(fixture)
                        raw=rd.read(fixture,0x6C);comp=struct.unpack_from('<I',raw,8)[0]
                        if comp not in cup_pointers or raw[0x68]!=0 or struct.unpack_from('<H',raw,0x4C)[0]!=year:continue
                        assert struct.unpack_from('<I',raw)[0] in (0x152CFD0,0x152CC74)
                        assert struct.unpack_from('<I',raw,0x38)[0]==0x121A5BC
                        fd,fy=struct.unpack_from('<hH',raw,0x3C);assert fd==day and fy==cal_year
                        hu=rd.u32(struct.unpack_from('<I',raw,0x1C)[0]+0x14);au=rd.u32(struct.unpack_from('<I',raw,0x28)[0]+0x14)
                        key=(cup_pointers[comp],hu,au);assert key in expected and key not in observed
                        observed[key]={'Cup':key[0],'Home':hu,'Away':au,'Round':expected[key],'Date':str(date(fy,1,1)+timedelta(days=fd)),'Pointer':fixture}
        (out/'PHASE_FIXTURES.json').write_text(json.dumps(list(observed.values()),indent=2))
        summary={'Evidence':'ACTUAL_FM_PASSIVE_READ_ONLY','Pid':meta['Pid'],'NativeDate':meta['NativeDate'],
                 'Phases':phases,'FinanceYear':year,'FinanceFlags':flags,'FinanceEvents':75,'ReturnedEntryReceipts':72,
                 'Receipts':receipts,'BaseAmountsByCup':[sorted({x['EntryBase'] for x in receipts[i:i+36]}) for i in range(0,108,36)],
                 'ExpectedFixtures':396,'ObservedFixtures':len(observed),'CalendarYears':years,
                 'FixturesPerCup':dict(Counter(x['Cup'] for x in observed.values())),
                 'DatesPerRound':{str(uid):{str(n):sorted({x['Date'] for x in observed.values() if x['Cup']==uid and x['Round']==n}) for n in range(1,7 if uid==99000001 else 9)} for uid in (1301394,1301396,99000001)},
                 'CompleteCalendar':len(observed)==396,'RemoteCalls':False,'RemoteWrites':False,
                 'ReceiptMeaning':'Original D6F310 returned, frozen quote and paid bit retained; isolated before/after cash delta not measured.'}
        assert rd.read(address('_status'),76)==(out/'status.bin').read_bytes()
        assert rd.read(finance_pointer,1000540)==finance
        (out/'PHASE_PROGRESS.json').write_text(json.dumps(summary,indent=2))
        print(json.dumps({k:v for k,v in summary.items() if k not in ('Receipts','Phases','DatesPerRound')}))
    finally:
        rd.close()

if __name__=='__main__':
    main()
