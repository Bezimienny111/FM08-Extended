"""Persist typed mutation-gate evidence and the remaining native hookup scope."""
import json
from pathlib import Path
import workbench as wb


def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-gate-delivery-20261203-a'
    evidence=wb.HERE/'runs/reputation-rankinfo-gate-20261203-c/RESULT.json'
    result=json.loads(evidence.read_text(encoding='utf-8-sig'))
    assert result['Status']=='PASS_TYPED_NATIVE_MUTATION_WRAPPERS_AND_ORIGINAL_ARCHIVE_SETTER'
    assert len(result['Cases'])==9 and all(r['Failures']==0 for r in result['Cases'])
    assert all(wb.digest(Path(p))==digest for p,digest in result['InputPins'].items())
    card='''## Typed native mutation wrappers / nested getter admission PASS - 3 December 2026

Goal ACTIVE/incomplete. Previous turn PROGRESS (actual controller/Load4 integration); this turn PROGRESS (native ABI-typed lookup/replace/cache/year/teardown wrappers, real archive setter execution, nested write-owner query support). No processes launched/accessed, no active package/runtime replacement and no actual hook installation. Count projection is not yet usable in a real FM trial; do not ask the user to test an unprepared candidate.

ReputationRankInfoGate.c/h is a bounded64-depth TLS writer scope, separate from Runtime.state_lock. Stable modern mutation closes/drains owner readers then explicitly enters writer phase4. Nested operations on the same immutable API/frame borrow that scope; only the outer successful exit reopens the unchanged book. WORLD/ANNUAL scopes can borrow an already closed, same-thread, zero-reader native boundary, proven through owner_mutation_ready. Their exits do NOT reopen the external boundary. World token may change during deserialization; epoch/thread/held-kind still must match. A real native adapter must attest these frames; owned callbacks are not that production attestation.

New owner_start_archive explicitly distinguishes draining from actively executing writer phase4. Only that writer thread may obtain owner_enter_writer, including through the production Binding adapter BEFORE any receiver access. It can select immutable old/current-year counts while synchronous native mutation callbacks reenter the getter; other readers and writers remain excluded. Year-specific/native outputs still use the original cached D73AE0 and two-byte count projection. This avoids both a global worker disable and holding any owner/Runtime lock across FM callbacks.

Successful root teardown retires the count book to inactive phase3 without inventing a new Runtime epoch. A later actual new world can advance normally. Native mutation exception/context change poisons owned archive scope to phase5: no ordinary OR writer reads and no in-place begin_world, so a partially destroyed object cannot become readable again after an outer finally. Existing cookie release remains possible. Production must use its hold/abort transport and fresh process after such native failure; no automatic recovery or fallback to stale metadata.

ReputationRankInfoCalls.c/h provides ABI-typed native wrapper entry functions for D80AA0 lookup(RET4), DAE620 replace(RET4), D77BA0 cache clear(RET0), DB8650 teardown(RET0), and D648F0 original year/reset path(RET16). Calls preserve complete original EAX return and Win32 LastError across bookkeeping. Original exceptions propagate through finally with count admission closed. A returning hold callback cannot produce false success (the adapter waits permanently); owned tests use a raising callback. Configure is single-shot before startup patching. These wrappers are not installed yet. D648F0 is already intercepted by the existing annual guard; the new YEAR wrapper must replace that guard's ORIGINAL trampoline target, not add a competing hook at the same address.

Warming exception is limited to exact D6C94F/D6C976 call sites, and only on an active same-thread mutation scope or attested held WORLD/ANNUAL frame. D6B978 and arbitrary callers are not admitted. No generic phase4 passthrough or archive materialization. Normal nonwarm getter reads during writer phase4 still require canonical current/already-loaded archive binding; unpublished constructor receivers only qualify for the proven stock warmer path. Actual startup/new-career constructor attestation remains pending.

Final evidence:runs/reputation-rankinfo-gate-20261203-c/{RESULT,PREFLIGHT,ORIGINAL}.json. Full ORIGINAL DAE620 bytes execute in owned x86 (indirect native destructor callback before root+3514 pointer publication), together with original cached D73AE0 and DA5BA0 for real owner-bound nested year reads. Nine scenarios PASS: normal nested YEAR->LOOKUP->CLEAR/REPLACE and teardown; worker reader drained before mutation; original exception after pointer replacement; same-thread reader reentrancy refuses before any original; borrowed world; borrowed annual; changed frame refuses/poisons; classic untouched originals; nesting limit64 unwinds without reopening. EAX/LastError, 2009UELQ1=5 nested reads, same-thread phase4 access, reader exclusion, root retirement, destructor ordering and failure closure checked. Other original lookup/year/clear/teardown functions are owned fixtures, NOT full FM function executions. No actual archive loader/reset/body or live lifetime exclusion claim.

Initial-a compiler failure was a macro local-name collision; preserved Calls source before rename to native_result. Initial-b warnings were test-only potentially uninitialized locals; preserved before zero-init/bounded file read. Final-c passes all cases. Parent load-c inputs authenticate against the preserved gate-before source for changed Owner.c/h; historical guards stay intact. Current candidate controller hash remains0fa1cb40..., but native owner/gate sources advanced and must be rebuilt into the eventual paired module.

NEXT PRIORITY remains actual hookup: implement native frame/canonical resolver and getter dispatch, fresh-start preflight/install for the five mutation boundaries plus D73AE0 getter, reuse the existing annual reset hook, configure count runtime/calls before any patch, and retain native hold/abort. Then wire authenticated new-career/annual book publication through existing held monitor boundaries, compile/preflight a separate coherent native/controller/GUI package, and agree the protected-J test. Current c398 QueryTrace package must not be modified or hotpatched. No release/main merge.

'''
    paths=[wb.ROOT/'AGENTS.md',wb.ROOT/'wznowienie.md',
           wb.ROOT/'FmLauncher/documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md',
           wb.ROOT/'documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md']
    assert paths[2].read_bytes()==paths[3].read_bytes();out.mkdir(exist_ok=False);before=out/'before';before.mkdir();changes=[]
    for i,path in enumerate(paths):
        raw=path.read_bytes();saved=before/(str(i)+'-'+path.name);saved.write_bytes(raw);text=raw.decode('utf-8-sig')
        path.write_text(card+text if i<2 else text+'\n\n'+card,encoding='utf-8',newline='')
        changes.append(dict(Path=str(path),Before=wb.digest(saved),After=wb.digest(path)))
    assert paths[2].read_bytes()==paths[3].read_bytes()
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_TYPED_NATIVE_GATE_PROGRESS_RECORDED_NOT_DEPLOYED',EvidenceSha256=wb.digest(evidence),
                                     Documents=changes,Installed=False,PackageChanges=0))
    print(json.dumps(dict(Status='PASS_TYPED_NATIVE_GATE_PROGRESS_RECORDED_NOT_DEPLOYED',Documents=4)))


if __name__=='__main__':prepare()
