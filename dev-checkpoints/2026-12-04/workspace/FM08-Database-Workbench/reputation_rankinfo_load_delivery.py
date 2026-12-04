"""Record the verified Load4 and actual-controller integration milestone."""
import json
from pathlib import Path
import workbench as wb


def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-load-delivery-20261203-a'
    evidence=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/RESULT.json'
    result=json.loads(evidence.read_text(encoding='utf-8-sig'))
    assert result['Status']=='PASS_REAL_MANAGED_LOAD_STAGING_AND_NATIVE_LOAD4_COUNT_BOUNDARIES'
    assert all(wb.digest(Path(p))==digest for p,digest in result['InputPins'].items())
    build=wb.HERE/'runs/reputation-rankinfo-load-20261203-c/controller/build.json'
    receipt=json.loads(build.read_text(encoding='utf-8-sig'))
    assert wb.digest(build.parent/'FmLauncher.dll')==receipt['CandidateSha256']==result['ControllerSha256']
    assert all(wb.digest(build.parent/name)==digest for name,digest in receipt['Outputs'].items())
    card='''## Actual controller and Load4 count-book integration PASS - 3 December 2026

Goal ACTIVE/incomplete. Previous turn PROGRESS (guarded scopes and complete book); this turn PROGRESS (wired actual managed/native load boundary, full131-source controller build, classic interlude retirement). No FM or launcher launched, no active package/runtime files changed, no release/main merge. Current new sources alone must NOT be copied into an old package: the new controller requires the paired native export/feature, and the startup installer still must configure it.

Actual UefaPrivateLoadMonitor/Controller/Program sources were independently checked byte-exact against the actual95 frozen controller BEFORE changes; before-images saved in runs/reputation-rankinfo-load-before-20261203-a. New UefaPrivateRankInfoLoad and the proven UefaNativeRankInfoBookImage are now production source files. Schema3 Program explicitly arms annualRankInfo; Controller requires the native rank-info export and passes the load observer to LoadMonitor. Phase5 performs existing physical companion/domain/world/token/date validation while the native source stays write-locked, then stages all seasons, reads back the image, and writes stage ACK last. Reply to existing native finish is only AFTER staging. Phase7 requires the native publication receipt before coefficient readiness/session adoption. Legacy callers without the new explicit flag retain their old load behavior. No sidecar schema, saved awards/credits or source database changes.

Native ReputationRankInfoRuntime.c/h adds one bounded process-lifetime count owner and64-byte-header cold staging channel plus max301 full graphs. New functions do not call FM; runtime_configure must be called once by the FRESH installer before threads run (NOT wired yet). Actual Fm08UefaPrivateLoad4.c has FM08_PRIVATE_RANKINFO compile-time integration: close/drain count readers BEFORE FinancialWorld begin/Runtime reset; request book after actual native token/date exist; publish only after managed phase5 ACK and BEFORE native finish/coefficient callbacks/release. Missing configure returns load-230 before reset; missing ACK or invalid packet returns load-232 without restore completion/session retain. Same-thread reentrant guard aborts immediately; another reader drains through the provided bounded yield callback. No hot allocation/RNG/FM call in the query path.

Classic interlude issue addressed: leaving a count owner pending on a completed classic load would bind its writer forever to that load thread. New owner_finish_classic retires the pending world writer into closed/inactive phase3 (no counts admitted), clears pending thread/token/year membership, and permits the next strictly newer world on another thread. Native load_classic is invoked at actual Load4 classic completion before phase6. The book remains unavailable in classic mode; this does not project modern counts into classic competitions.

Full131-source controller compiled from exact129 frozen95 sources with ONLY three selected source changes plus two new files. Candidate helper SHA2560fa1cb40c35b3edb58546906bc5d4d35576057a3afb5321f6ada5a8bf8ea9428. Native-only expansion reused this build only after all131 current selected source hashes, every compiled output and all baseline compiler/reference inputs matched. It is an isolated build under runs/reputation-rankinfo-load-20261203-c/controller, NOT a packaged/accepted launcher. GUI/native pair/startup/getter projection are still pending.

Final load-c evidence:runs/reputation-rankinfo-load-20261203-c/{RESULT,PREFLIGHT}.json. Actual managed stage observer21 checks: image/readback/ACK-last, receipt confirmation, refusal for expired hold, foreign token/thread and missing receipt; all actual J graphs/payload preserved. Existing managed save/load barrier14 checks still pass with1290 native receipts and durable journal/coefficient hold. Actual changed Load4 and count runtime execute seven owned x86 cases with mock sporting/archive/runtime owner: success; missing stage ACK; foreign packet token; absent startup configure; self-held reader refusal BEFORE reset; worker read drained BEFORE reset; EXT->classic(worker thread)->EXT(main thread). Success checks count readiness four times before native load release; classic sequence checks eight times across two modern loads. All tests use SAME actual J token152224/date131662070(4September2009), not the legacy mock date. Finance buffer remains byte-exact to the protected J fixture. Case6 confirms three closures and a subsequent modern load on a different thread after classic retirement.

Initial-a compilation stopped at test-only potentially uninitialized pin; source/log preserved before explicit zero initialization. First-b passed six cases but retained the old mock date; before-expanded preserves that source and helper. Final-c uses actual shared date/token and the additional classic threaded sequence. Old source/hash guards are not weakened. Native sporting/archive deserialization remains an explicit mock in these checks; do NOT call this actual FM restoration or whole cash-ledger proof.

NEXT: native fresh-start installer must configure this runtime and install the real getter + lifecycle protections for D80AA0/DAE620 archive exchange and DB8650 teardown. Implement authenticated new-career/annual publication through the same complete-book format; no getter archive materialization. Bind exact held D6C930 cache-warming contexts without blanket load passthrough. Then compile/coherently preflight separate native/controller/GUI package, and agree fresh-process FM test using PROTECTED J; check2009current and2008archive before holiday. No user in-game step is required until that concrete package is ready.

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
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_LOAD_INTEGRATION_PROGRESS_RECORDED_NOT_DEPLOYED',EvidenceSha256=wb.digest(evidence),
                                     ControllerBuildSha256=wb.digest(build),Documents=changes,Installed=False,PackageChanges=0))
    print(json.dumps(dict(Status='PASS_LOAD_INTEGRATION_PROGRESS_RECORDED_NOT_DEPLOYED',Documents=4)))


if __name__=='__main__':prepare()
