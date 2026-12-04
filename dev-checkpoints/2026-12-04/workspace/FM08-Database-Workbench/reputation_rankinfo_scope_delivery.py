"""Record guarded scope and managed/native book progress; no runtime deployment."""
import json
from pathlib import Path
import workbench as wb


def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-scope-delivery-20261203-a'
    load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
    evidence=[wb.HERE/('runs/'+name+'/RESULT.json') for name in (
        'reputation-rankinfo-scope-20261203-c','reputation-rankinfo-book-20261203-a')]
    for path in evidence:
        result=load(path)
        assert result['Status'].startswith('PASS')
        assert all(wb.digest(Path(p))==digest for p,digest in result['InputPins'].items())
    card='''## Guarded receiver admission, archive drain and complete year-book transport - 3 December 2026

Goal remains ACTIVE/incomplete. Previous goal turn was PROGRESS (BYTE index/J three-year reconstruction); this turn is PROGRESS (real pre-receiver read lease, canonical binding adapter, archive drain and actual-controller/native publication format). No FM/FmLauncher process was found at the start; no game, launcher or package was started, changed, rebuilt or installed. Do not claim production hook/lifecycle integration or ask the user to test an unprepared candidate.

Query API is now ABI2: acquire(context,receiver,scope) runs inside its finally BEFORE Query reads ANY COMP UID/year/vtable. ABI1 refuses rather than calling an incompatible callback. New Binding.c/h obtains owner_enter BEFORE the first receiver byte, converts the same lease via owner_select to a specific immutable year, then asks the canonical snapshot callback (same current/already-loaded archive layout as PickerNative). Unsupported UID releases before stock passthrough. The query still preserves signed BYTE indexing/raw original argument, AL/RET12/nullability and count-only two-byte projection. Production must supply the actual native snapshot under the same lease; owned snapshots are NOT actual archive admission proof.

Owner now supports year-independent read leases and same-world begin_archive/finish_archive. Archive close drains existing readers and rejects new ones; it cannot publish/rewrite the count book. Already admitted readers can select their year and finish during drain. Pending mutation is bound to the initiating thread; a foreign writer cannot replace, publish or reopen it. begin_world cannot supersede a pending archive mutation. No owner/Runtime lock is held across the original getter. Native boundaries MUST honor READY before mutating; REENTRANT must abort/unwind, not wait on itself. External native boundary wrappers and nested native writer handling remain pending, so these APIs do not yet protect any actual FM free/reset.

Final scope-c checks: original query966; BYTE27,648 cases/123,113 checks; owner671 plus48,004 worker checks/16,000 leases/8 threads; passive trace4,373 checks/12 CPU comparisons. New scoped real-owner adapter773 checks includes99 rows from protected J's 2007/08/09 books, PAGE_NOACCESS receiver while uninitialized/closed/classic/invalid/ABI1, exception release, same-thread reentrancy, another thread blocked until a reader drains, foreign writer refusal, annual append and epoch replacement. Open-owner invalid receiver AV propagates to the owned caller and still releases the guard. This is not a blanket invalid-pointer safety promise. Evidence:runs/reputation-rankinfo-scope-20261203-c/{RESULT,PREFLIGHT}.json. Initial-a failed compilation on a test-only name conflict; preserved source before rename. First-b passed768 checks and is preserved under before-expanded; final-c adds five guard/AV checks. Frozen pre-ABI2 sources are under reputation-rankinfo-scope-before-20261203-a. Older source-pin guards correctly refuse changed current sources; final scope producer explicitly authenticates old hashes against those before-images instead of weakening the historical guards.

NEW cold publication format:32-byte RKBK/ABI1 header (magic,ABI,bytes,epoch,token,years,first,last), followed by complete consecutive 25,964-byte qualifying graphs. Native ReputationRankInfoBook.c/h verifies framing/world/year bounds and delegates all graph/count validation/publication to the existing owner/builder. Missing, duplicate, reordered or malformed seasons must refuse; no current-year graph substituted for history. Managed candidate UefaNativeRankInfoBookImage.cs lives in Workbench/runtime/Reputation and uses actual UefaDomainCodec.Validate plus existing qualifying Encode/Read, with token binding. It is an ephemeral transport image, NOT a new companion schema. Neither source has yet been wired into an active launcher/controller/load monitor.

Actual95 controller cross-language test PASS: protected J, real token152224, owned transport epoch7, three years/77,924 bytes. Managed11 checks including six invalid domain/world variants; native70 checks/21 malformed packet refusals; all99 rows exactly equal the independent prior J reconstruction. Graph payload EXACT previous qualifying-book.bin, full transport SHA256255d57e83e628f900602494e2ee537ca627e59196c22b3bdab8595455c180a5f. Old years unchanged: UEL2008Q1=8, UEL2009Q1=5, Conference2009Q1=23. Evidence:runs/reputation-rankinfo-book-20261203-a/RESULT.json. No save/database/award/reputation/credit writes.

NEXT PRIORITY: wire the candidate book channel into authenticated managed new/load/annual holds, and native entry/real lifecycle boundaries (load reset, annual changes, D80AA0/DAE620 archive exchange and DB8650 teardown). Reuse canonical native roots, never materialize archives from the getter. Proven D6C930 cache warming needs only the exact admitted held load/constructor context, not blanket phase4 passthrough. Keep native hold/abort on unsupported modern state. Build a separate coherent native/controller/GUI package, preflight it fully, then agree a fresh-process trial with protected J and verify current2009 + archived2008 before holiday. No release/main merge. Full objective remains unchanged; do not broaden into global reputation clamps or suppress normal annual changes.

'''
    paths=[wb.ROOT/'AGENTS.md',wb.ROOT/'wznowienie.md',
           wb.ROOT/'FmLauncher/documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md',
           wb.ROOT/'documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md']
    assert paths[2].read_bytes()==paths[3].read_bytes()
    out.mkdir(exist_ok=False);before=out/'before';before.mkdir();changes=[]
    for i,path in enumerate(paths):
        old=path.read_bytes();saved=before/(str(i)+'-'+path.name);saved.write_bytes(old)
        text=old.decode('utf-8-sig');path.write_text(card+text if i<2 else text+'\n\n'+card,encoding='utf-8',newline='')
        changes.append(dict(Path=str(path),Before=wb.digest(saved),After=wb.digest(path)))
    assert paths[2].read_bytes()==paths[3].read_bytes()
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_SCOPE_AND_BOOK_PROGRESS_RECORDED_NOT_DEPLOYED',
        Evidence={str(p):wb.digest(p) for p in evidence},Documents=changes,Installed=False,PackageChanges=0))
    print(json.dumps(dict(Status='PASS_SCOPE_AND_BOOK_PROGRESS_RECORDED_NOT_DEPLOYED',Documents=4)))


if __name__=='__main__':prepare()
