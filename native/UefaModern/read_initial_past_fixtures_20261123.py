"""Bounded passive review of native fixtures before a career's current date.
No remote calls, writes, allocations, suspension or implicit calendar loading.
This records actual scores; it does not simulate or claim payout equivalence.
"""
import argparse
from datetime import datetime, date, timedelta
from pathlib import Path
import hashlib
import json
import struct
from private_readonly_process import PrivateReadOnly

SUPPORTED = {'9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7', '6810ea67ac1a45f656d3a9f5265b054f354f0c4f2f962dd49dd6f88d59051a04', 'd62c15c05d1d4386c36a2aecd8ae1847015e10a12b527371b2203df27f3b5912', 'f1a56c1d15763ccb717ff066db8601943612dd826802365bbc1b4adff74c87ef', "a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22", "a083207c7c6c29fb675afa20a87019c94f70bf59440c3bfd9259fafa9fbd05df"}
CUPS = (1301394, 1301396, 99000001)
DATE = 0x01B1EE14

def capture(pid, module, output_root):
    digest = hashlib.sha256(module.read_bytes()).hexdigest()
    if digest not in SUPPORTED:
        raise ValueError("Unsupported module digest")
    r = PrivateReadOnly(pid, module, digest)
    try:
        packed = r.u32(DATE)
        actual = date(packed >> 16, 1, 1) + timedelta(days=packed & 65535)
        comps, head = r.container(0x14, 10000)
        selected = {p:r.u32(p+0x14) for p in comps if r.u32(p+0x14) in CUPS}
        if len(selected) != 3:
            raise ValueError("A completed new-career competition world is required")
        years = set()
        for p in selected:
            if r.u32(p) != 0x015F6D4C:
                raise ValueError("Not a canonical owned modern competition")
            years.add(struct.unpack("<H",r.read(p+0xD8,2))[0])
        if len(years) != 1 or not 1901 <= next(iter(years)) <= 2200:
            raise ValueError("Three canonical competition seasons must agree")
        season = next(iter(years))
        root = r.u32(0x01B1FAB8)
        if r.read(root+0x5CC,1) != b"\x01":
            raise ValueError("Native root calendar not active")
        def array(at, vt, bound):
            raw = r.read(at,16)
            v,data,n,capacity = struct.unpack("<IIh2xh2x",raw)
            if v != vt or not 0 <= n <= capacity <= bound:
                raise ValueError("Unsupported calendar array")
            return list(struct.unpack("<"+str(n)+"I",r.read(data,n*4))) if n else []
        history = array(r.u32(root+0x5E0),0x015FC470,301)
        categories = struct.unpack("<b",r.read(0x01B1FB38,1))[0]
        if not 0 < categories <= 127:
            raise ValueError("Invalid category count")
        observations = []; managers = []; seen = set(); scanned = 0
        for manager in [root]+history:
            year = struct.unpack("<H",r.read(manager+0x5CA,2))[0]
            if year not in (season,season+1):
                continue
            managers.append(dict(Year=year,Address=manager,Current=manager==root))
            buckets = struct.unpack("<366I",r.read(manager,1464))
            for day,bucket in enumerate(buckets):
                if not bucket:
                    raise ValueError("Null day bucket")
                for arr in struct.unpack("<"+str(categories)+"I",r.read(bucket,categories*4)):
                    for fixture in array(arr,0x015FC378,32767):
                        scanned += 1
                        if scanned > 1000000:
                            raise ValueError("Calendar scan bound exceeded")
                        raw = r.read(fixture,0x6C)
                        comp = struct.unpack_from("<I",raw,8)[0]
                        if comp not in selected or struct.unpack_from("<H",raw,0x4C)[0] != season:
                            continue
                        if fixture in seen:
                            raise ValueError("Duplicate calendar fixture pointer")
                        seen.add(fixture)
                        if struct.unpack_from("<I",raw,0x38)[0] != 0x0121A5BC:
                            raise ValueError("Unexpected short-date type")
                        fd,fy = struct.unpack_from("<hH",raw,0x3C)
                        if fd != day or fy != year:
                            raise ValueError("Fixture date differs from calendar bucket")
                        native_date = (fy<<16)|fd
                        home,away = [r.u32(struct.unpack_from("<I",raw,off)[0]+0x14) for off in (0x1C,0x28)]
                        vt = struct.unpack_from("<I",raw)[0]
                        if vt not in (0x0152CFD0,0x0152CC74):
                            raise ValueError("Unexpected current/past fixture class")
                        record = dict(Cup=selected[comp],Season=season,Stage=raw[0x68],Round=raw[0x69],Pointer=fixture,
                                      Home=home,Away=away,PackedDate=native_date,
                                      Date=(date(fy,1,1)+timedelta(days=fd)).isoformat(),
                                      BeforeCurrentDate=native_date<packed,Vtable=vt)
                        if native_date < packed:
                            if vt == 0x0152CC74:
                                past = r.read(fixture,0x94)
                                hr,ar = past[0x8D],past[0x93]
                                hg,ag = [struct.unpack_from("<b",past,i)[0] for i in (0x88,0x8E)]
                                outcomes=(hr,ar)==(9,9) or (hr in (1,2,3,7) and ar==10) or (hr==10 and ar in (1,2,3,7))
                                record.update(HomeGoals=hg,AwayGoals=ag,HomeOutcome=hr,AwayOutcome=ar,
                                              PendingFlags=past[0x6E]&3,Completed=bool(outcomes and hg>=0 and ag>=0 and not past[0x6E]&3),
                                              NativeResultHex=past[0x84:0x94].hex())
                            else:
                                record.update(Completed=False,Reason="CURRENT_FIXTURE_NOT_PAST_SCORE_OBJECT")
                        observations.append(record)
        if packed != r.u32(DATE) or head != r.container(0x14,10000)[1]:
            raise ValueError("World changed during observation")
        earlier = [x for x in observations if x["BeforeCurrentDate"]]
        per_cup = [dict(Cup=uid,EarlierFixtures=sum(x["Cup"]==uid for x in earlier),
                        Completed=sum(x["Cup"]==uid and x.get("Completed",False) for x in earlier),
                        Pending=sum(x["Cup"]==uid and not x.get("Completed",False) for x in earlier)) for uid in CUPS]
        output_root.mkdir(exist_ok=True)
        out = output_root/("initial-past-fixtures-"+datetime.now().strftime("%Y%m%d-%H%M%S-%f"));out.mkdir()
        result=dict(Status="ACTUAL_NATIVE_PRESTART_FIXTURE_REVIEW_NOT_SIMULATION_IMPLEMENTATION",Pid=pid,
                    ExeSha256="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d",ModuleSha256=digest,
                    Date=actual.isoformat(),Season=season,Managers=managers,Scanned=scanned,UEFAFixtures=len(observations),
                    EarlierFixtures=len(earlier),PerCup=per_cup,EarlierFixturesAllCompleted=bool(earlier) and all(x.get("Completed",False) for x in earlier),
                    RemoteWrites=0,RemoteCalls=0,ReadCalls=r.reads,ReadBytes=r.bytes_read,
                    Limit="Native scores only; no coefficient, finance or first-start policy completeness claim.")
        (out/"fixtures.json").write_text(json.dumps(observations,indent=2)+"\n",encoding="utf-8")
        (out/"RESULT.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
        print(json.dumps(result,indent=2));print("Evidence",out)
    finally:
        r.close()

if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--pid",type=int,required=True);p.add_argument("--module",type=Path,required=True)
    p.add_argument("--output-root",type=Path,required=True);a=p.parse_args()
    capture(a.pid,a.module,a.output_root)
