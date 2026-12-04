"""Record verified dispatch/startup work without changing a runnable package."""
import json
from pathlib import Path
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-dispatch-delivery-20261203-a'
    evidence=[wb.HERE/'runs'/n/'RESULT.json' for n in ('reputation-rankinfo-dispatch-20261203-c','reputation-rankinfo-install-20261203-b')]
    for path in evidence:
        value=json.loads(path.read_text(encoding='utf-8-sig'))
        assert all(wb.digest(Path(p))==h for p,h in value['InputPins'].items())
    preserved=wb.HERE/'runs/reputation-diagnostic-save-j-20261202-readback-a/PRESERVED.json'
    j=json.loads(preserved.read_text(encoding='utf-8-sig'))
    assert wb.digest(Path(j['PreservedSave']))==j['SaveSha256']=='4eed0afee5c5fec927926ef63e8c4c2a7ce2a029d78583dc3d7b00f68f64a9e2'
    assert wb.digest(Path(j['PreservedCompanion']))==j['CompanionSha256']=='07b39e02392be9a6fe701014bd596c076c73f3f86172996241899f9ea1b40593'
    parent=wb.HERE/'runs/reputation-rankinfo-trace-native-20261202-a'
    old=json.loads((parent/'BUILD.json').read_text(encoding='utf-8-sig'))
    package=wb.ROOT/'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace'
    actual=[p for p in package.rglob('Fm08UefaDraw.dll') if wb.digest(p)==old['CandidateNativeSha256']]
    assert len(actual)==1 and old['CandidateNativeSha256']=='c398c8a1c848e9714278759fd80369e631443d0cfe759b1828985160e08ed34f'
    card='''## Typed getter dispatch and startup installer candidate PASS - 3 December 2026

Goal ACTIVE/incomplete. Previous turn PROGRESS (typed lifecycle wrappers); this turn PROGRESS (actual getter dispatch candidate, root-teardown refusal, LastError preservation and pinned startup installer). No FM/launcher launched, no live memory access/write, no active package replacement, no release/main merge. Process-name poll found no fm/FmLauncher. Protected J pair and existing c398 QueryTrace native remain byte-exact. Count projection is STILL NOT installed or ready for a user FM trial.

ReputationRankInfoDispatch.c/h configures the SAME owner as Calls; actual fastcall entry captures its own return address. Only exact D6C94F/D6C976 warmer calls inside the existing attested mutation scope bypass projection. Normal requests use Query ABI2, Binding and canonical snapshot callback; a closed world/teardown frame refuses BEFORE an unsupported-index stock fallback too. Root teardown reader admission is now explicitly false, preventing our resolver from touching partially destroyed DATABASE state. Full original native exception propagation and original LastError across post-validation/lease release are retained. The explicit-caller core is an unexported owned-test seam, not a remote/hotattach interface. The actual canonical native callback/held-frame adapter is still required; test callbacks are not production attestation.

Final dispatch evidence:runs/reputation-rankinfo-dispatch-20261203-c/RESULT.json. Nine updated mutation-gate scenarios pass, including root destructor callbacks refusing ordinary queries on an invalid pointer before snapshot/original access. Dispatch has525 checks/66 current+archive rows across all3 cups: original cached D73AE0/DA5BA0, BYTE index aliases, unchanged14 noncount bytes, actual protected-J UEL2008Q1=8 versus2009Q1=5, native exceptions releasing lease, classic stock fallback, closed-frame refusal including invalid row11, and ONLY exact warmer bypass. These are owned x86 checks, not a live FM lifetime or full simulator proof. Initial dispatch-a macro collision in nested test mains was preserved and fixed via a test-only RANKINFO_GATE_MAIN name; b passed523 checks, c adds closed-frame invalid-index regression. Do not weaken the old historical pin guards.

New ReputationRankInfoInstall.c/h + pinned RankInfoSites.h implement a fresh-start-only installer candidate. Six original32-byte sites are authenticated: getter D73AE0; lookup D80AA0; archive replacement DAE620; cache clear D77BA0; root destructor DB8650; YEAR D648F0. Five whole-instruction non-relative trampolines use lengths5,8,9,5,7 and RX memory. YEAR is NOT patched a second time: caller must supply existing code+336 trampoline and route the existing annual guard's original target through Calls.year. Prepare binds runtime/Calls/Dispatch before publication; commit rechecks all five new sites, refuses a passive getter trace already installed, writes only those five branches and attempts original-byte/protection rollback on failure. Suspended-launch failure must abort, never resume a partially installed process. This installer has NOT yet been invoked by PrivateInstall or an FM process.

Final installer evidence:runs/reputation-rankinfo-install-20261203-b/RESULT.json. MSVC x86 /W4 /WX compile/link passes.321 owned checks verify mapped pinned PE headers,196 original-byte/vtable mutation refusals, exact whole-prefix trampoline bytes/continuations and untouched output on invalid builder arguments. Non-FM EXE preparation/commit refuse before runtime owner configuration. Actual FM VirtualProtect/patch/rollback and parent installer YEAR chaining remain untested. Initial producer comparison stopped before build on Windows CRLF versus LF; corrected text comparison retains exact ASCII content and instruction checks. First installer-a compiled dispatch-b; FINAL-b compiles current dispatch-c. Parent package/native sources were not rebuilt or replaced.

NEXT concrete integration: implement native canonical current C21500/already-loaded root+3514 resolver UNDER the owner lease and trusted frame from count-control/load thread. No D80AA0 materialization in getter, no Runtime.state_lock across native callbacks, no arbitrary constructor passthrough. Wire prepare/preflight/commit into a derived PrivateInstall using the existing YEAR hook; compile actual Load4 with FM08_PRIVATE_RANKINFO. Complete authenticated initial-career and annual book publication before asking for user tests. Then build/preflight ONE coherent separate native/controller/GUI package, agree a fresh-process trial on protected J, inspect2009 current versus2008 archive and preserve1290 credits. Current source-only installer/dispatch must never be copied into the old GUI package alone.

'''
    paths=[wb.ROOT/'AGENTS.md',wb.ROOT/'wznowienie.md',wb.ROOT/'FmLauncher/documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md',wb.ROOT/'documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md']
    assert paths[2].read_bytes()==paths[3].read_bytes();out.mkdir(exist_ok=False);(out/'before').mkdir();changes=[]
    for i,path in enumerate(paths):
        raw=path.read_bytes();saved=out/'before'/(str(i)+'-'+path.name);saved.write_bytes(raw);text=raw.decode('utf-8-sig')
        path.write_text(card+text if i<2 else text+'\n\n'+card,encoding='utf-8',newline='')
        changes.append(dict(Path=str(path),Before=wb.digest(saved),After=wb.digest(path)))
    assert paths[2].read_bytes()==paths[3].read_bytes()
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_DISPATCH_AND_STARTUP_CANDIDATE_PROGRESS_RECORDED_NOT_DEPLOYED',
        Evidence={str(p):wb.digest(p) for p in evidence},Documents=changes,ProtectedJ=j,
        UnchangedQueryTraceNative=dict(Path=str(actual[0]),Sha256=wb.digest(actual[0])),PackageChanges=0,Installed=False))
    print(json.dumps(dict(Status='PASS_PROGRESS_RECORDED_NOT_DEPLOYED',Documents=4,ProtectedJ=True,OldNativeUnchanged=True)))

if __name__=='__main__':prepare()
