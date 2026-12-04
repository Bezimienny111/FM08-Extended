"""Passive, typed snapshots of real CLUB finance balances for UEFA cash checks.
Does not pay, convert currency, invoke game functions or prove an isolated award.
"""
import argparse
from datetime import datetime, date, timedelta
import hashlib
import json
from pathlib import Path
import struct
from private_readonly_process import PrivateReadOnly

SUPPORTED = {'9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7', '6810ea67ac1a45f656d3a9f5265b054f354f0c4f2f962dd49dd6f88d59051a04', 'd62c15c05d1d4386c36a2aecd8ae1847015e10a12b527371b2203df27f3b5912', 
    "a083207c7c6c29fb675afa20a87019c94f70bf59440c3bfd9259fafa9fbd05df",
    "f1a56c1d15763ccb717ff066db8601943612dd826802365bbc1b4adff74c87ef",
}
FINANCE = {0x0159865C: "CLUB_FINANCE_BASE", 0x015994B4: "CLUB_FINANCE"}
CUPS = {1301394, 1301396, 99000001}
DATE = 0x01B1EE14


def capture(pid, module, uids, output):
    if not 1 <= len(uids) <= 512 or len(set(uids)) != len(uids) or any(x <= 0 for x in uids):
        raise ValueError("Distinct explicit 1..512 TEAM UIDs required")
    digest = hashlib.sha256(module.read_bytes()).hexdigest()
    if digest not in SUPPORTED:
        raise ValueError("Unsupported private module")
    r = PrivateReadOnly(pid, module, digest)
    try:
        packed = r.u32(DATE)
        actual = date(packed >> 16, 1, 1) + timedelta(days=packed & 65535)
        comps, comp_head = r.container(0x14, 10000)
        identities = []
        for p in comps:
            uid = r.u32(p + 0x14)
            if uid in CUPS:
                if r.u32(p) != 0x015F6D4C:
                    raise ValueError("Not an owned modern competition")
                identities.append(dict(UID=uid,Pointer=p,Season=struct.unpack("<H",r.read(p+0xD8,2))[0]))
        if len(identities) != 3 or len({x["UID"] for x in identities}) != 3:
            raise ValueError("Completed three-cup world required")
        if len({x["Season"] for x in identities}) != 1:
            raise ValueError("Competition seasons differ")
        teams, team_head = r.container(0x68, 100000)
        selected = {}
        for p in teams:
            uid = r.u32(p+0x14)
            if uid in uids:
                if uid in selected:
                    raise ValueError("Duplicate canonical TEAM UID")
                selected[uid] = p
        if set(selected) != set(uids):
            raise ValueError("Missing explicit TEAM UID: " + str(sorted(set(uids)-set(selected))))
        rows = []
        for uid in uids:
            p = selected[uid]
            team = r.read(p, 0x44)
            if struct.unpack_from("<I",team)[0] != 0x015A9E0C or struct.unpack_from("<i",team,0x3C)[0] or team[0x40]:
                raise ValueError("Not a canonical club-backed senior TEAM")
            club = struct.unpack_from("<I",team,0x38)[0]
            if not club or r.u32(club) != 0x015996C4 or r.u32(club+0x14) != uid:
                raise ValueError("CLUB identity mismatch")
            finance = r.u32(club+0x11C)
            vt = r.u32(finance) if finance else 0
            if vt not in FINANCE:
                raise ValueError("Unsupported finance object")
            credit = r.u32(vt+0x9C)
            expected = bytes.fromhex("8b51048b44240403d0895104c20400") if vt == 0x0159865C else bytes.fromhex("8b44240485c07d02f7d8014104018188000000")
            if r.read(credit,len(expected)) != expected:
                raise ValueError("Ordinary-credit implementation differs from pinned EXE")
            bank = struct.unpack("<i",r.read(finance+4,4))[0]
            row = dict(UID=uid,Team=p,Club=club,Finance=finance,Vtable=hex(vt),Type=FINANCE[vt],BalanceBase=bank,
                       OrdinaryCreditAddress=hex(credit))
            if vt == 0x015994B4:
                row["OrdinaryPrizeTotalsBase"] = [struct.unpack("<i",r.read(finance+off,4))[0] for off in (0x88,0x154,0x234)]
            if r.u32(club+0x11C) != finance or r.u32(finance) != vt or struct.unpack("<i",r.read(finance+4,4))[0] != bank:
                raise ValueError("Financial object changed during snapshot")
            rows.append(row)
        if packed != r.u32(DATE) or team_head != r.container(0x68,100000)[1] or comp_head != r.container(0x14,10000)[1]:
            raise ValueError("World changed during observation")
        out = output/("award-balances-"+datetime.now().strftime("%Y%m%d-%H%M%S-%f"))
        out.mkdir(parents=True)
        result = dict(Status="PASSIVE_REAL_BALANCE_SNAPSHOT_NOT_ISOLATED_AWARD_PROOF",Pid=pid,Date=str(actual),
                      Module=str(module),ModuleSha256=digest,Competitions=identities,Records=rows,
                      RemoteWrites=0,RemoteCalls=0,ReadCalls=r.reads,ReadBytes=r.bytes_read,
                      Unit="Native signed32 base units; no display-currency inference or conversion",
                      Limit="Before/after day balances include unrelated income/expenses. Exact prize attribution still requires bounded native callback observation.")
        (out/"RESULT.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
        print(json.dumps(result,indent=2));print(out)
        return out
    finally:
        r.close()


if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--pid",type=int,required=True)
    p.add_argument("--module",type=Path,required=True)
    p.add_argument("--team-uid",type=int,action="append",required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args();capture(a.pid,a.module,a.team_uid,a.output)
