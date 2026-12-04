"""Preserve the user-requested session stop and exact continuation point."""
import json
from pathlib import Path
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-session-stop-20261203-a';out.mkdir(exist_ok=False)
    evidence=[wb.HERE/'runs'/n/'RESULT.json' for n in ('reputation-rankinfo-native-adapter-20261203-b','reputation-rankinfo-plan-20261203-a')]
    for path in evidence:
        value=json.loads(path.read_text(encoding='utf-8-sig'))
        assert all(wb.digest(Path(p))==h for p,h in value['InputPins'].items())
    compiled=wb.HERE/'runs/reputation-rankinfo-hookup-native-20261203-b/BUILD.json';b=json.loads(compiled.read_text(encoding='utf-8-sig'))
    assert wb.digest(compiled.parent/'Fm08UefaDraw.dll')==b['CandidateNativeSha256']=='f19af061e09f2bbb083ffe3e40ba3b2f7c18ddde8eb9de9fe6accab6938584d4'
    j=json.loads((wb.HERE/'runs/reputation-diagnostic-save-j-20261202-readback-a/PRESERVED.json').read_text(encoding='utf-8-sig'))
    assert wb.digest(Path(j['PreservedSave']))==j['SaveSha256'] and wb.digest(Path(j['PreservedCompanion']))==j['CompanionSha256']
    old=json.loads((wb.HERE/'runs/reputation-rankinfo-dispatch-delivery-20261203-a/RESULT.json').read_text(encoding='utf-8-sig'))['UnchangedQueryTraceNative']
    assert wb.digest(Path(old['Path']))==old['Sha256']
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    current={str(p):wb.digest(p) for p in source.iterdir() if p.is_file() and p.suffix in ('.c','.h')}
    for p in [wb.ROOT/'FmLauncher/native/UefaModern/Fm08UefaPrivateInstall.c',wb.ROOT/'FmLauncher/native/UefaModern/Fm08UefaPrivateLoad4.c',
        *[wb.ROOT/'FmLauncher/src/FmLauncher'/n for n in ('UefaPrivateController.cs','UefaPrivateAnnualMonitor.cs','UefaPrivateRankInfoLoad.cs')]]:current[str(p)]=wb.digest(p)
    card='''## USER REQUESTED SESSION STOP / native hookup + initial annual bridge - 3 December 2026

USER explicitly requested: "zapisz sesje, konczymy na ten moment". Stop implementation after saving this checkpoint; pause the continuing goal, do not mark complete. Previous goal turn PROGRESS (dispatch/startup candidate); this turn PROGRESS (production frame/resolver, real PrivateInstall hookup and initial/annual native publication bridge). No FM or launcher launched, no live-memory read/write, no active package replacement, no release/main merge. Protected J and original c398 QueryTrace native reverified unchanged by session-save script. No user in-game step pending until a concrete coherent package is ready and fresh-process test is agreed.

Production ReputationRankInfoNative.c/h now binds actual current lookup C21500 at DATABASE1B1ECD0, already-loaded archive via root slot1B1FAB8+3514, token1911160, CountControl and actual ModernLoad4. Resolver runs ONLY under Binding's owner lease, performs no D80AA0 materialization, catches only its own resolver faults, and validates before/after frame. Ordinary queries are denied during held WORLD/ANNUAL scopes and root teardown; exact native warmer remains separately scoped. Stable published metadata is readable at load phase7 before release. Completed classic load is stock only when matching closed count/load receipts agree. No Runtime.state_lock across FM callbacks.

Owned production-adapter tests: runs/reputation-rankinfo-native-adapter-20261203-b/RESULT.json,68 checks PASS. Actual adapter/dispatch uses owned token/root/current lookup fixtures:2008UELQ1=8,2009UELQ1=5, closed/writing/foreign-token refusal before invalid receiver/root, resolver-own fault releases lease, real WORLD/ANNUAL owner-kind/thread/generation checks, published phase7, matching classic retirement and rejection of false companion. Fixed FM addresses compile but were NOT executed. Original C21500 body not replayed. First adapter-a was before phase0 plan-scope support; authenticated before-image recovered with exact SHA including correct LF bytes, not a weakened old pin guard.

Actual Fm08UefaPrivateInstall.c is conditionally integrated with FM08_PRIVATE_RANKINFO: six-site original preflight before parent patches; native_prepare configures same Runtime/Calls/Dispatch and five trampolines; existing D648F0 annual guard original target now routes through Calls.year using existing code+336 trampoline; commit adds only five new getter/lifecycle branches. Existing awards and reputation observers remain chained by the retained wrapper, passive getter QueryTrace is not double-installed. Original base source f7af1377 preserved under hookup-before. A separate native DLL compiled successfully BEFORE the later plan-bridge edits: runs/reputation-rankinfo-hookup-native-20261203-b/BUILD.json, SHA f19af061e09f2bbb083ffe3e40ba3b2f7c18ddde8eb9de9fe6accab6938584d4;58 parent COFFs byte-exact,2 recompiled (PrivateInstall/Load4),11 new count objects. Native module is NOT packaged, installed, or a ready FM trial.

Baseline Load4 source09654972 before-image reproduces ALL34 parent COFF sections' runtime bytes/relocations and113 symbols, except explicitly nonruntime timestamp/layout, discardable CodeView S_OBJNAME object OUTPUT path/length and its removed .chks64 debug entry. Exact first comparison refused, retained under hookup-native-a. Corrected comparison validates CodeView object-name record and compiler record, all other section bytes/relocations/symbols, and rejects4 mutations (code/data/relocation/symbol). BASELINE_COFF.json retained in final-b. This is runtime-object ancestry agreement, NOT byte-exact complete COFF identity. Original award receipt pins PrivateInstall f7af; it did NOT pin unchanged Load4, hence this explicit reproducibility proof. Never overwrite the old parent object.

NEW after that DLL build: Count Runtime plan_begin/prepare/complete/cancel and Owner.resume_annual implemented. Native initial wrapper closes before actual annual helper; exposes book request after native preparation; requires complete book ACK/publication before selectors. Native annual wrapper closes before helper, handles ALREADY_PREPARED by same-thread zero-reader resume of UNCHANGED book/64-byte header/image (no request serial exposed), otherwise prepares request and requires publication before returning to old reset. Count kind2=initial WORLD,kind3=ANNUAL; phase0/1 held frame support added. Missing ACK or attempted historical count rewrite stays closed. Source and before-images preserved under hookup-native-b/*.before-plan and PrivateInstall.before-plans.c.

Native plan checks: runs/reputation-rankinfo-plan-20261203-a/RESULT.json, cases27/18/20 checks PASS. Uses authentic protected-J graphs: initial publication2007+2008, append2009 preserving2008Q1=8 while2009Q1=5; missing ACK refuses; independently valid altered2008 graph/counts refuses historical rewrite; already-prepared cancellation restores entire64-byte header and staged image and read readiness. These are actual count runtime/owner tests, NOT full sporting annual/reset executions. No finances/results/awards/source database edited.

IMPORTANT CURRENT BUILD LIMIT: f19 DLL predates plan_begin/prepare/complete/cancel source edits. Current native sources have only the focused plan and adapter-b checks, NOT a rebuilt combined DLL. hookup_build.py still references adapter-a and will intentionally refuse current source pins. Next update its evidence to current adapter-b/plan-a after validating current inputs; preserve old producer before edits. Old adapter/installer evidence source pins require their authenticated before-images (Owner/Runtime under hookup-native-b/*.before-plan, Native.c.before-plan verified exact). Do not weaken historical guards or claim f19 contains new plan hooks.

NEXT ON EXPLICIT RESUME: (1) implement managed annual/initial book staging in UefaPrivateAnnualMonitor via current count control, after atomic PublishNextWorld4Annual and BEFORE native decision3; use the complete published domain, exact annual generation/epoch/token/thread, stage/readback/ACK-last. Native plan_prepare executes immediately after annual helper phase2; account for this narrow pending-control window without redoing RNG/publication. No managed annual staging exists yet. UefaPrivateController currently arms rank-info for loads ONLY. UefaPrivateInitialMonitor.cs does not exist: the same AnnualMonitor handles request.Initial. (2) finish/prove fresh-constructor admission: unpublished initial native D77BA0 can run before count book exists; do NOT add generic passthrough/guess canonical context. Original D805B0 calls D77BA0 atD80944; single direct D6C930 warmer caller isD70CD5. Full warmer ignores outputs; normal getters do not. (3) rebuild paired native/controller, check existing load/current/archive/annual/exception invariants and all packaging manifests; create separate GUI package. (4) agree fresh-process FM protected-J test, retain1290 credits, compare current2009 vs archive2008, then save/load/rollover/new-career tests. No release/main merge; objective incomplete.

'''
    paths=[wb.ROOT/'AGENTS.md',wb.ROOT/'wznowienie.md',wb.ROOT/'FmLauncher/documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md',wb.ROOT/'documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md']
    assert paths[2].read_bytes()==paths[3].read_bytes();(out/'before').mkdir();changes=[]
    for i,p in enumerate(paths):
        raw=p.read_bytes();saved=out/'before'/(str(i)+'-'+p.name);saved.write_bytes(raw);text=raw.decode('utf-8-sig')
        p.write_text(card+text if i<2 else text+'\n\n'+card,encoding='utf-8',newline='')
        changes.append(dict(Path=str(p),Before=wb.digest(saved),After=wb.digest(p)))
    assert paths[2].read_bytes()==paths[3].read_bytes()
    wb.dump_new(out/'RESULT.json',dict(Status='SESSION_SAVED_USER_STOP_GOAL_TO_PAUSE_INCOMPLETE',Evidence={str(p):wb.digest(p) for p in evidence},
        NativeBuild=dict(Path=str(compiled),Sha256=b['CandidateNativeSha256'],ContainsLatestPlanEdits=False),CurrentSources=current,
        Documents=changes,ProtectedJ=j,UnchangedQueryTraceNative=old,FMStarted=False,PackageChanges=0))
    print(json.dumps(dict(Status='SESSION_SAVED_INCOMPLETE',Documents=4,ProtectedJ=True,OldNativeUnchanged=True)))

if __name__=='__main__':prepare()
