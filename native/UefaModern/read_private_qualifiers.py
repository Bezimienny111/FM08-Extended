"""Passive, pinned private UEFA readback; writes NEW evidence files only."""
import argparse
from datetime import datetime, date, timedelta
import hashlib
import json
from pathlib import Path
import re
import struct

from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATE

SUPPORTED = {
    "adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864",
    "9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7",
    "a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22",
    "13988483a50a28560112605fea84512606612c794dbafc40f376a08c3f22ffbd",
    "f2ee2f7b554dadb34814d01650fba1c2d7221d6262bdf98a81b7a0ce37c6bef2",
    # Exact build map02975f38: read_status/read_qualifying and backing symbols
    # retain these RVAs. Pinned passive I readback22Nov2026 verified both.
    "802c461436cccdf06f4a19b4b84273b211dac60f68b53cc836a5a45d776fea42",
    "1273f248aec29e50972dc1af74d995814f855d2cf19d82487a131e84a2890a2f",
    "77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34",
    # Build143144 map68cc3463: q/status RVAs unchanged; owner RVA moved.
    "2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761",
    # Build175124: status/qualifying RVAs checked in its pinned linker map.
    "d4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0",
    "9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1",
}
CUPS = [1301394, 1301396, 99000001]


def capture(pid, module, expected_date, previous, output_root, allow_draw_hold=False):
    # These RVAs are derived from the read_status/read_qualifying instructions
    # of SUPPORTED, never guessed for another build. No remote function calls.
    digest = hashlib.sha256(module.read_bytes()).hexdigest()
    if digest not in SUPPORTED:
        raise ValueError("Unsupported module digest; derive RVAs before adding a build")
    # Native112428 map backing symbols, pinned to its actual DLL hash above.
    q_rva, status_rva = ((0x1585730, 0x157F6B8) if digest in {
        "77a78f5abdd1ce6fbff83b2aae79d07a7293cebc024466dcd665958b353d4e34",
        "2c98543d339349c0cd9a213e6bf45ff485ae21defe685080f608c2d2951a0761",
        "d4967ae50535cee15fb5617e10f0ad3b112e54fb05386959fc11d4028e1985b0"}
        else (0x1584730, 0x157E6B8) if digest ==
        "1273f248aec29e50972dc1af74d995814f855d2cf19d82487a131e84a2890a2f"
        else (0x15446A0, 0x153E628))
    mapped_builds = {
        "adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864": ("native-draw-20261125-083728513", "335e21c66bb8f46d2319ad3944dc9e870539de7a09c7bee62e78fb54bd311f89"),
        "9e0c5f966ce3ea1afdc220d70094d84e4590b2f5007aeba93b571cbac133f9c1": ("native-draw-20261122-201955722", "943942ed92e63951b13022edcffd77f6259b4eeec3581032c7f55318984b9824"),
        "a5d40a82e7cbe429ff28776aa491916cde0ff87b076206d325aa2e075863db22": ("native-draw-20261123-092615910", "e361b5b31eed02e00c46594b6a43f437d8be5bd2353379a868a74bc19908e696"),
        "9d43952d8326c3172c47264c08820e6d91d521bb6fc15de31822409870ea66e7": ("native-draw-20261123-143818645", "886e7f69b276a50134c0c441dd0fb7c2e2b51dfdcd56577a94b0e68dc3322953"),
    }
    if digest in mapped_builds:
        build_name, map_hash = mapped_builds[digest]
        build = Path(r"J:\FM08dev\FmLauncher\data\research\UEFA_MODERN_PORT_20261117") / build_name
        assert hashlib.sha256((build / "Fm08UefaDraw.dll").read_bytes()).hexdigest() == digest
        map_bytes = (build / "Fm08UefaDraw.map").read_bytes()
        assert hashlib.sha256(map_bytes).hexdigest() == map_hash
        mapping = map_bytes.decode("utf-8-sig")
        def mapped(name):
            matches = re.findall(r"^\s*\S+\s+" + re.escape(name)
                                 + r"\s+([0-9a-fA-F]+)\s+.*Fm08UefaRuntime.obj\s*$", mapping, re.M)
            assert len(matches) == 1
            return int(matches[0], 16) - 0x10000000
        q_rva, status_rva = mapped("_qualifying"), mapped("_status")
    reader = PrivateReadOnly(pid, module, digest)
    try:
        q = reader.read(reader.base + q_rva, 25964)
        status = reader.read(reader.base + status_rva, 76)
        packed_date = reader.u32(DATE)
        actual_date = date(packed_date >> 16, 1, 1) + timedelta(days=packed_date & 65535)
        if actual_date.isoformat() != expected_date:
            raise ValueError(f"Expected paused {expected_date}, observed {actual_date}")
        values = struct.unpack("<6491i", q)
        assert values[:2] == (2, 25964)
        season = values[2]
        n, m, k, j = values[3:7]
        drawn, completed, revision = values[24:27]
        direct = [list(values[27+i*128:27+(i+1)*128]) for i in range(22)]
        pairs = [list(values[2843+i*128:2843+(i+1)*128]) for i in range(19)]
        wins = [list(values[5275+i*64:5275+(i+1)*64]) for i in range(19)]
        c, ell = n-28, m-8
        e = k-22+2*ell
        qq = 164+4*ell-2*e-j
        sizes = [2*c,24,12,10,2*m-16,8,4,2*e,22-2*ell,14,12,24,
                 j-qq,82+2*ell,52,38,2*c-16,8,10,36,36,36]
        counts = [2*c,52-n,0,4,2*m-16,16-m,0,2*e,44-4*ell-k,3,0,5,
                  j-qq,qq,0,5,0,0,0,29,13,0]
        feeds = [(0,0,1,c),(1,0,2,12),(2,0,3,6),(3,0,19,5),
                 (4,0,5,ell),(5,0,6,4),(6,0,19,2),
                 (0,1,16,2*c-16),(0,1,17,16-c),(1,1,10,12),
                 (2,1,11,6),(3,1,20,5),(4,1,9,ell),(5,1,20,4),(6,1,20,2),
                 (7,0,8,e),(8,0,9,11-ell),(9,0,11,7),(10,0,11,6),(11,0,20,12),
                 (7,1,13,e),(8,1,14,11-ell),(9,1,15,7),(10,1,18,6),(11,1,21,12),
                 (12,0,13,(j-qq)//2),(13,0,14,41+ell),(14,0,15,26),(15,0,21,19),
                 (16,0,17,c-8),(17,0,18,4),(18,0,21,5)]
        extras = set(values[8:8+values[7]])

        def resolve(token, depth=0):
            assert depth < 20
            if token > 0:
                return token
            code = -token-1
            node, tie, loser = code//128, (code//2)%64, code & 1
            assert token < 0 and node < 19 and completed & (1 << node)
            a, b = [resolve(t, depth+1) for t in pairs[node][tie*2:tie*2+2]]
            winner = wins[node][tie]
            assert winner in [a, b]
            return (b if winner == a else a) if loser else winner

        prior = struct.unpack("<6491i", previous.read_bytes())
        assert values[2:7] == prior[2:7] and values[27:2843] == prior[27:2843]
        assert prior[24] & ~drawn == 0 and prior[25] & ~completed == 0
        for node in range(19):
            if prior[24] & (1 << node):
                assert pairs[node] == list(prior[2843+node*128:2843+(node+1)*128])
            if prior[25] & (1 << node):
                assert wins[node] == list(prior[5275+node*64:5275+(node+1)*64])

        out = output_root / ("qualifier-read-" + datetime.now().strftime("%Y%m%d-%H%M%S-%f"))
        out.mkdir()
        comps, _ = reader.container(0x14, 10000)
        selected = {}
        for comp in comps:
            uid = reader.u32(comp+0x14)
            if uid in CUPS:
                assert uid not in selected
                selected[uid] = comp
        assert set(selected) == set(CUPS)
        cups, decided, route_checks = {}, 0, []
        for cup, uid in enumerate(CUPS):
            comp = selected[uid]
            raw = reader.read(comp, 0x140)
            assert struct.unpack_from("<H", raw, 0xD8)[0] == season
            stage_count = raw[0xD4]
            assert 0 < stage_count <= 13
            stages = struct.unpack("<"+str(stage_count)+"I",
                                   reader.read(struct.unpack_from("<I", raw, 0xD0)[0], 4*stage_count))
            records, union = [], set()
            for node in range(19):
                node_cup = 0 if node < 7 else 1 if node < 12 else 2
                if node_cup != cup or not drawn & (1 << node):
                    continue
                index = node+6 if node < 7 else node-1 if node < 12 else node-6
                if index >= stage_count or not stages[index]:
                    continue
                sr = reader.read(stages[index], 0x48)
                assert struct.unpack_from("<I", sr)[0] == 0x015F6914
                assert sr[0x18] == index and struct.unpack_from("<I", sr, 0x30)[0] == comp
                size = struct.unpack_from("<h", sr, 0x3C)[0]
                assert size == sizes[node]
                seats = reader.read(struct.unpack_from("<I", sr, 0x38)[0], size*8)
                uids = [reader.u32(struct.unpack_from("<I", seats, t*8)[0]+0x14) for t in range(size)]
                canonical = [resolve(t) for t in pairs[node][:size]]
                assert uids == canonical and len(set(uids)) == size
                expected = direct[node][:counts[node]]
                for source, loser, target, amount in feeds:
                    if target != node or not amount:
                        continue
                    assert completed & (1 << source)
                    incoming = []
                    for tie in range(sizes[source]//2):
                        if source == 0 and loser and ((target == 17) != (tie in extras)):
                            continue
                        incoming.append(resolve(-1-((source*64+tie)*2+loser)))
                    assert len(incoming) == amount
                    expected += incoming
                    route_checks.append({"Source":source,"Loser":loser,"Target":target,"Count":amount})
                assert len(expected) == size and set(expected) == set(uids)
                union.update(uids)
                record = {"Node":node,"Stage":index,"Teams":size,"Completed":sr[0x20],
                          "UIDs":uids,"PairOrderExact":True,"RouteFieldExact":True}
                (out/f"STAGE_{uid}_{index}.bin").write_bytes(sr)
                if completed & (1 << node):
                    assert sr[0x20] == 1
                    rr = reader.read(struct.unpack_from("<I", sr, 0x34)[0], 0x18)
                    assert rr[0x14] == 1
                    round_ptr = reader.u32(struct.unpack_from("<I", rr, 0x10)[0])
                    assert struct.unpack("<h", reader.read(round_ptr+0x2A, 2))[0] == size//2
                    ties = reader.read(reader.u32(struct.unpack_from("<I", sr, 0x40)[0]), (size//2)*0x46)
                    observed = {}
                    for t in range(size//2):
                        a = struct.unpack_from("<h", ties, t*0x46)[0]
                        b = struct.unpack_from("<h", ties, t*0x46+8)[0]
                        outcome = ties[t*0x46+0x10]
                        assert 0 <= a < size and 0 <= b < size and a != b and outcome in [0,1]
                        key = frozenset([uids[a], uids[b]])
                        assert key not in observed
                        observed[key] = uids[a] if outcome == 0 else uids[b]
                    for t in range(size//2):
                        assert observed[frozenset(canonical[t*2:t*2+2])] == wins[node][t]
                    decided += size//2
                    record["NativeWinnersExact"] = True
                    (out/f"TIES_{uid}_{index}.bin").write_bytes(ties)
                records.append(record)
            phase = None
            if stages[0]:
                league = reader.read(stages[0], 0x40)
                assert struct.unpack_from("<I", league)[0] == 0x015FF21C
                assert league[0x18] == 0 and league[0x38] == 36
                assert struct.unpack_from("<I", league, 0x30)[0] == comp
                rows = reader.read(struct.unpack_from("<I", league, 0x34)[0], 36*0x50)
                phase_uids = [reader.u32(struct.unpack_from("<I", rows, i*0x50)[0]+0x14) for i in range(36)]
                assert len(set(phase_uids)) == 36
                target = 19+cup
                expected = direct[target][:counts[target]]
                for source, loser, destination, amount in feeds:
                    if destination != target or not amount:
                        continue
                    assert completed & (1 << source)
                    incoming = [resolve(-1-((source*64+t)*2+loser)) for t in range(sizes[source]//2)]
                    assert len(incoming) == amount
                    expected += incoming
                    route_checks.append({"Source":source,"Loser":loser,"Target":target,"Count":amount})
                assert len(expected) == 36 and set(expected) == set(phase_uids)
                union.update(phase_uids)
                phase = {"UIDs":phase_uids,"ExactEarnedField":True,
                         "Played":[rows[i*0x50+0x14] for i in range(36)]}
            stats = struct.unpack_from("<I", raw, 0xE0)[0]
            stat_rows, _ = reader.pointer_list(stats+0x2C, 512, True)
            stats_uids = [reader.u32(reader.u32(p)+0x14) for p in stat_rows]
            assert len(set(stats_uids)) == len(stats_uids) and set(stats_uids) == union
            cups[str(uid)] = {"Pointer":comp,"Stages":records,"Phase":phase,
                              "StatsRows":len(stats_uids),"StatsExactUnion":True}
        assert decided == sum(sizes[node]//2 for node in range(19) if completed & (1 << node))
        assert q == reader.read(reader.base+q_rva, 25964) and packed_date == reader.u32(DATE)
        error = struct.unpack("<19i", status)[6]
        if allow_draw_hold:
            assert error == 11 and completed == 0x7FFFF and drawn == 0x7FFFF
        else:
            assert error == 0
        (out/"QUALIFYING.bin").write_bytes(q)
        (out/"RUNTIME_STATUS.bin").write_bytes(status)
        result = {"Status":("RUNTIME_ALL_QUALIFIERS_RESULTS_ROUTES_PASS_LEAGUE_PHASE_DRAW_HELD" if allow_draw_hold
                            else "RUNTIME_QUALIFIER_NATIVE_RESULTS_ROUTES_AND_PRIOR_RETENTION_PASS"),
                  "LeaguePhaseDrawHeld":allow_draw_hold,
                  "Pid":pid,"Date":expected_date,"ModuleSha256":digest,
                  "QualifyingHeader":list(values[:27]),"Drawn":hex(drawn),"Completed":hex(completed),
                  "NativeDecidedTiesMatchedBook":decided,"CrossRoutes":route_checks,"Cups":cups,
                  "Prior":str(previous),"PriorSha256":hashlib.sha256(previous.read_bytes()).hexdigest(),
                  "ReadCallsIncludingPreflight":reader.reads,"BytesRead":reader.bytes_read,
                  "RemoteWrites":0,"RemoteCalls":0,"Evidence":str(out)}
        (out/"RESULT.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
        return result
    finally:
        reader.close()


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--pid", type=int, required=True)
    p.add_argument("--module", type=Path, required=True)
    p.add_argument("--date", required=True)
    p.add_argument("--prior", type=Path, required=True)
    p.add_argument("--output-root", type=Path, required=True)
    p.add_argument("--allow-draw-hold", action="store_true")
    a = p.parse_args()
    result = capture(a.pid,a.module,a.date,a.prior,a.output_root,a.allow_draw_hold)
    print(json.dumps({k:v for k,v in result.items() if k not in ["Cups","CrossRoutes"]}))
