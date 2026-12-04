"""One passive required-club snapshot AFTER completed career creation.
Source is the exact paired 359-UID DDT; no remote calls/writes/allocations.
"""
import argparse
from datetime import datetime,date,timedelta
import hashlib
import json
from pathlib import Path
import re
import struct
from private_readonly_process import PrivateReadOnly

SUPPORTED={
    "a083207c7c6c29fb675afa20a87019c94f70bf59440c3bfd9259fafa9fbd05df",
    "f1a56c1d15763ccb717ff066db8601943612dd826802365bbc1b4adff74c87ef",
    '9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7', '6810ea67ac1a45f656d3a9f5265b054f354f0c4f2f962dd49dd6f88d59051a04', "d62c15c05d1d4386c36a2aecd8ae1847015e10a12b527371b2203df27f3b5912",
}
DDT_SHA="82b41047cb26837fd6d836ccaedffa5cce3329a4b08591559f7187c729f33de7"
CUPS={1301394,1301396,99000001}
DATE=0x01B1EE14


def capture(pid,module,ddt,output,expected_date=None):
    body=ddt.read_bytes()
    if hashlib.sha256(body).hexdigest()!=DDT_SHA:
        raise ValueError("Explicit reviewed 359-UID DDT required")
    lines=body.decode("ascii").splitlines()
    matches=[re.fullmatch(r'"RETAIN_PLAYERS" "([0-9]+)"',line) for line in lines]
    if any(x is None for x in matches):
        raise ValueError("Unrecognized required-club record")
    wanted={int(x.group(1)) for x in matches}
    if len(lines)!=359 or len(wanted)!=359 or min(wanted)<=0:
        raise ValueError("Distinct exact 359 source UIDs required")
    digest=hashlib.sha256(module.read_bytes()).hexdigest()
    if digest not in SUPPORTED:
        raise ValueError("Unsupported exact module hash")
    r=PrivateReadOnly(pid,module,digest)
    try:
        packed=r.u32(DATE);actual=date(packed>>16,1,1)+timedelta(days=packed&65535)
        if expected_date and str(actual)!=expected_date:
            raise ValueError("Unexpected career date")
        comps,comphead=r.container(0x14,10000);identities=[]
        for comp in comps:
            uid=r.u32(comp+0x14)
            if uid in CUPS:
                if r.u32(comp)!=0x015F6D4C:
                    raise ValueError("Not an owned modern competition")
                identities.append(dict(UID=uid,Pointer=comp,Season=struct.unpack("<H",r.read(comp+0xD8,2))[0]))
        if len(identities)!=3 or len({x["UID"] for x in identities})!=3 or len({x["Season"] for x in identities})!=1:
            raise ValueError("Completed canonical three-cup world required")
        if r.read(r.u32(0x01B1FAB8)+0x5CC,1)!=b"\x01":
            raise ValueError("Active native career calendar required")
        teams,head=r.container(0x68,100000);records=[]
        for team in teams:
            uid=r.u32(team+0x14)
            if uid not in wanted:
                continue
            raw=r.read(team,0xBC);kind=struct.unpack_from("<i",raw,0x3C)[0]
            backed=raw[0x40]==0;club=struct.unpack_from("<I",raw,0x38)[0] if backed else 0
            cvt=r.u32(club) if club else 0;cuid=r.u32(club+0x14) if club else 0
            records.append(dict(UID=uid,Team=team,TeamVtable=hex(struct.unpack_from("<I",raw)[0]),
                                TeamType=kind,ClubBacked=backed,Club=club,ClubVtable=hex(cvt),ClubUID=cuid,
                                RetainFlagBit3=bool(struct.unpack("<H",r.read(club+0xEC,2))[0]&8) if cvt==0x015996C4 else False,
                                RosterCount=struct.unpack_from("<h",raw,0xB8)[0]))
        missing=sorted(wanted-{x["UID"] for x in records})
        duplicates=sorted(uid for uid in wanted if sum(x["UID"]==uid for x in records)>1)
        invalid=[x["UID"] for x in records if x["TeamVtable"]!="0x15a9e0c" or x["TeamType"]!=0 or not x["ClubBacked"]
                 or x["ClubVtable"]!="0x15996c4" or x["ClubUID"]!=x["UID"]]
        unmarked=[x["UID"] for x in records if not x["RetainFlagBit3"]]
        if packed!=r.u32(DATE) or head!=r.container(0x68,100000)[1] or comphead!=r.container(0x14,10000)[1]:
            raise ValueError("World changed during passive snapshot")
        success=not(missing or duplicates or invalid or unmarked)
        out=output/("required-club-retention-"+datetime.now().strftime("%Y%m%d-%H%M%S-%f"));out.mkdir(parents=True)
        result=dict(Status="RUNTIME_REQUIRED_359_CLUBS_TYPED_PRESENT_PASS" if success else "RUNTIME_REQUIRED_CLUBS_INCOMPLETE_OR_INVALID",
                    Pid=pid,Module=str(module.resolve()),ModuleSha256=digest,Date=str(actual),Source=str(ddt.resolve()),SourceSha256=DDT_SHA,
                    Expected=359,Present=len(records),Missing=missing,DuplicateUIDs=duplicates,InvalidSeniorClubUIDs=invalid,
                    MissingDDTMarks=unmarked,TeamTable=head,Competitions=identities,Records=records,
                    RemoteWrites=0,RemoteCalls=0,ReadCalls=r.reads,ReadBytes=r.bytes_read,
                    Limit="Completed-career passive retention evidence only; not February initialization, squad import or season progression proof.")
        (out/"RESULT.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
        print(json.dumps({k:v for k,v in result.items() if k!="Records"},indent=2));print(out)
        return out
    finally:
        r.close()


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--pid",type=int,required=True);p.add_argument("--module",type=Path,required=True)
    p.add_argument("--ddt",type=Path,required=True);p.add_argument("--output",type=Path,required=True)
    p.add_argument("--expect-date");a=p.parse_args();capture(a.pid,a.module,a.ddt,a.output,a.expect_date)
