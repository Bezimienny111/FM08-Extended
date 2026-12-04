"""Record verified count/ABI progress without touching packages or game saves."""
import json
from pathlib import Path
import pefile
import capstone
import workbench as wb


def prepare():
    out = wb.HERE/'runs/reputation-rankinfo-byte-delivery-20261203-a'
    out.mkdir(exist_ok=False)
    load = lambda p: json.loads(p.read_text(encoding='utf-8-sig'))
    evidence = [wb.HERE/('runs/'+name+'/RESULT.json') for name in (
        'reputation-rankinfo-j-history-20261203-a',
        'reputation-rankinfo-byte-20261203-b',
        'reputation-rankinfo-byte-regressions-20261203-a')]
    for path in evidence:
        report = load(path)
        assert report['Status'].startswith('PASS')
        assert all(wb.digest(Path(p))==digest for p,digest in report['InputPins'].items())
    original = wb.ROOT/'fm.exe'
    assert wb.digest(original)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    raw = pefile.PE(str(original)).get_data(0xDAE620-0x400000,0x2F)
    instructions = list(capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32).disasm(raw,0xDAE620))
    assert [(i.address,i.op_str) for i in instructions if i.mnemonic=='call']==[(0xDAE631,'dword ptr [eax]')]
    assert [(i.address,i.op_str) for i in instructions if i.mnemonic=='ret']==[(0xDAE63E,'4'),(0xDAE64C,'4')]
    wb.dump_new(out/'ARCHIVE_REPLACEMENT.json',dict(
        Status='STATIC_ORIGINAL_X86_ARCHIVE_REPLACEMENT_DESTRUCTS_OLD_OBJECT_BEFORE_POINTER_UPDATE',
        OriginalSha256=wb.digest(original),Start=0xDAE620,End=0xDAE64F,Hex=raw.hex(),
        Instructions=[dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str) for i in instructions],
        Limits=['Static original instructions; not an executed whole-function or actual lifecycle exclusion proof']))
    card = '''## Season-specific round counts: active goal and BYTE-index fix — 3 December 2026

User explicitly requested the continuing implementation goal; create_goal succeeded and goal is ACTIVE/incomplete. No release/main merge. Next agreed in-game source is the PROTECTED J (4 September 2009), not the overwritten normal save. Current process poll found no fm/FmLauncher; do not automatically start/reload a game before the candidate package is concrete and the fresh-process test is agreed.

Protected J was decoded with the retained actual95 controller and independently checked by the existing native graph validator: 3 authentic yearly graphs/99 count rows. 2008 has five differences from frozen XML; 2009 has only UEL Q1 5 instead of 6 and Conference Q1 23 instead of 24. Archived 2008 UEL Q1 remains 8; never replace every year with the current graph. Evidence: runs/reputation-rankinfo-j-history-20261203-a/RESULT.json and qualifying-book.bin (SHA256 2c5cb5821bc551940d0bedce77db316438198d504eb0a6c6f3f94bfb3e48cf50). No save or package writes.

ReputationRankInfoQuery.c now uses signed LOW BYTE of row index; original raw integer is still forwarded unchanged. Cached maximum-only ignores the index, as original D73AE0 does. Unsupported signed-byte rows preserve stock passthrough. Old candidate missed high-byte aliases used by actual native consumers. BEFORE sources/harness preserved in runs/reputation-rankinfo-byte-before-20261203-a. Original BYTE array getter found uniquely at 0x50E1A0 and executed with original cached D73AE0 and DA5BA0 in owned x86. 27,648 cases/123,113 checks PASS, 660 high-byte valid row aliases, all 10,032 granted leases released. Same new cases reproduce 19,938 failed checks with the frozen OLD candidate. Both frozen baseline and updated legacy harness pass 966 checks. Evidence: runs/reputation-rankinfo-byte-20261203-b/RESULT.json. Earlier-a is intermediate only; use final-b and preserved old sources when assessing historical hashes. Never weaken a stale historical source-pin guard.

Current shared harness now models BYTE indexing and tests invalid aliases 267/384 instead of valid 256/257. Current owner regression passes 671 owner + 48,004 worker checks/16,000 leases/8 threads; current passive trace regression passes 4,373 checks and 12 CPU comparisons. Evidence: runs/reputation-rankinfo-byte-regressions-20261203-a/RESULT.json. No current/native package was rebuilt or installed; count projection is STILL NOT in the game.

Integration must reuse the existing PickerNative canonical current lookup C21500 and already-loaded archive root *(1B1FAB8)+3514; never call D80AA0 from a getter to materialize an archive. D80AA0 may construct/read archive, then DAE620 destroys the OLD archive via vtable[0] at DAE631 BEFORE storing the new pointer at DAE637 (original raw disassembly retained in byte-delivery/ARCHIVE_REPLACEMENT.json). DB8650 also destroys the held archive on root teardown; inspect/pin that boundary before integration. Pointer/epoch comparisons alone do not keep objects alive. Count lease must cover original getter and all reset/free/year/archive replacement boundaries. Acquire a world read guard BEFORE reading receiver UID/year (current isolated query reads these before its year-specific acquire); do not claim the existing year lease solves this outer lifetime window.

Retained whole D6C930 cache-warmer test (runs/reputation-rankinfo-warm-owned-20261202-a) proves only captured load-thread D6C94F/D6C976 calls ignore returned rows and AL. Consider ONLY that exact held load/constructor context for stock warming before book publication; NOT blanket load-phase passthrough. D6B900 and D6C8C0 really consume counts. Real managed historical book publication, pre-reset/drain gates including archive exchange, canonical admission, new-career/annual hooks and native hold/abort transport remain pending. Do not install the isolated query alone.

Latest prior tested checkpoint K is protected under runs/reputation-diagnostic-save-k-20261202-readback-a: 6 June 2010, 1506 credits (501+503+502), all old1290 unchanged; same-process reload and all three award histories were confirmed by user. Latest H/J/K evidence supersedes the older Cold-G top card below. This task did not infer new live-game state or repeat holidays.

'''
    paths = [wb.ROOT/'AGENTS.md',wb.ROOT/'wznowienie.md',
             wb.ROOT/'FmLauncher/documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md',
             wb.ROOT/'documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md']
    assert paths[2].read_bytes()==paths[3].read_bytes()
    before = out/'before'
    before.mkdir()
    changes=[]
    for i,path in enumerate(paths):
        old=path.read_bytes()
        (before/(str(i)+'-'+path.name)).write_bytes(old)
        text=old.decode('utf-8-sig')
        updated=(card+text) if i<2 else (text+'\n\n'+card)
        path.write_text(updated,encoding='utf-8',newline='')
        changes.append(dict(Path=str(path),Before=wb.digest(before/(str(i)+'-'+path.name)),After=wb.digest(path)))
    assert paths[2].read_bytes()==paths[3].read_bytes()
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_PROGRESS_RECORDED_NOT_RUNTIME_DELIVERY',
                                     Evidence={str(p):wb.digest(p) for p in evidence},Documents=changes,
                                     Installed=False,GameStarted=False,PackageChanges=0))
    print(json.dumps(dict(Status='PASS_PROGRESS_RECORDED_NOT_RUNTIME_DELIVERY',Documents=len(changes))))


if __name__=='__main__':prepare()
