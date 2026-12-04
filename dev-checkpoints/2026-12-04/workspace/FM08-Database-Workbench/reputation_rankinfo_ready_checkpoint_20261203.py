"""Preserve the resumed candidate, prepare an exact J copy, update continuation docs."""
import json
import shutil
from pathlib import Path
import workbench as wb


def main():
    out = wb.HERE / 'runs/reputation-rankinfo-ready-checkpoint-20261203-a'
    assert not out.exists()
    package_report = wb.HERE / 'runs/reputation-rankinfo-package-20261203-a/PACKAGE.json'
    package = json.loads(package_report.read_text(encoding='utf-8-sig'))
    folder = Path(package['Launcher']).parent
    assert all(wb.digest(folder / name) == digest for name, digest in package['PackageFiles'].items())
    binding = wb.HERE / 'runs/reputation-rankinfo-candidate-binding-20261203-a/RESULT.json'
    assert json.loads(binding.read_text())['Status'] == 'PASS_EXACT_COMPLETE_COUNT_CANDIDATE_BINDING_NO_PROCESS_ACCESS'
    preserved = wb.HERE / 'runs/reputation-diagnostic-save-j-20261202-readback-a/PRESERVED.json'
    j = json.loads(preserved.read_text(encoding='utf-8-sig'))
    originals = [(Path(j['PreservedSave']), j['SaveSha256']), (Path(j['PreservedCompanion']), j['CompanionSha256'])]
    assert all(wb.digest(path) == digest for path, digest in originals)
    target = wb.ROOT / 'Dane/games/UEFA_ROUND_COUNTS_J_20261203.fm'
    companion = target.parent / '.fm08-uefa' / (j['SaveSha256'] + '.uefa')
    assert not target.exists()
    assert not companion.exists() or wb.digest(companion) == j['CompanionSha256'], 'Existing companion conflict; never replace'
    old_module = folder.with_name('FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace') / 'native/Fm08UefaDraw.dll'
    assert wb.digest(old_module) == 'c398c8a1c848e9714278759fd80369e631443d0cfe759b1828985160e08ed34f'
    docs = [wb.ROOT / 'AGENTS.md', wb.ROOT / 'wznowienie.md',
            wb.ROOT / 'FmLauncher/documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md',
            wb.ROOT / 'documentation/UEFA_REPUTATION_ANNUAL_RANKINFO_20261202.md']
    assert docs[2].read_bytes() == docs[3].read_bytes()
    out.mkdir()
    (out / 'before').mkdir()
    shutil.copyfile(originals[0][0], target)
    if not companion.exists():
        companion.parent.mkdir(exist_ok=True)
        shutil.copyfile(originals[1][0], companion)
    assert wb.digest(target) == j['SaveSha256'] and wb.digest(companion) == j['CompanionSha256']
    card = '''## RESUMED / complete annual-count candidate ready for agreed FM trial - 3 December 2026

User explicitly resumed: "dobrz ekontynuunuj co trtzeba". Earlier stop is superseded. Continuing objective remains incomplete. Tool goal was still paused on resume; only the user can resume automatic goal turns. Authorized current-turn work continued. No FM/launcher launched, no live-process memory access, no active package replacement, no release/main merge. Process-name poll found no fm/FmLauncher. Do not start FM until the fresh-process test is agreed.

Actual managed AnnualMonitor now stages the complete book after atomic PublishNextWorld4Annual and before decision3. It retains the committed checkpoint across the narrow native phase2/count-plan pending window, without recapturing source, rerolling RNG or republishing. Stage/readback/length validation precede ACK-last. Same observer handles load and initial/annual plans. Managed sources: Controller, AnnualMonitor, LoadMonitor, Program plus two new book/load classes; complete131-source helper d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df.

Fresh-constructor admission is implemented with bounded TLS and an unpublished owner pin. Actual constructor D805B0 is RET12; only its own clear call D80949 and exact warmer calls D6C94F/D6C976 qualify. Initial YEAR has a one-shot permit from the existing verified initial predicate, bound to manager/receiver/all arguments; its own clear return D64998 and RET16 D64AEA are independently pinned. Domestic COMP clear/year calls retain stock behavior. Normal queries remain closed without canonical published metadata. No generic constructor/load passthrough. Installer checks seven sites, installs six new branches/trampolines, and reuses the existing YEAR hook through Calls.year. New native a11696743a96a9ecc5cbba55d3dacd3307561e941f40f001e94efbffaf67e4dd includes all current plan/constructor/initial-YEAR changes;58 parent COFFs byte-exact,2 recompiled,12 added count objects. Old f19 DLL is superseded evidence only, not current candidate.

Evidence under FM08-Database-Workbench/runs: reputation-rankinfo-managed-plan-20261203-b (managed stage53, load21, existing barriers14 with1290 credits,7 actual changed Load4 owned scenarios); reputation-rankinfo-annual-pending-20261203-a (13 actual AnnualMonitor post-publication fixture checks, not whole native annual execution); reputation-rankinfo-constructor-20261203-d (six cases31/51/31/24/28/28, owned ABI fixtures); reputation-rankinfo-install-20261203-d (393 checks,245 mutation refusals,six trampolines); reputation-rankinfo-native-adapter-20261203-d (68); reputation-rankinfo-plan-20261203-b (27/18/20); reputation-rankinfo-hookup-native-20261203-d (complete native BUILD); reputation-rankinfo-full-pair-20261203-b (83 stage,1150 scope,2115 finance plus managed policy/money/barriers); reputation-rankinfo-package-20261203-a (actual copied GUI package parser, seed/native JSON, season constructors, finance policy and catalog PASS); reputation-rankinfo-candidate-binding-20261203-a (actual compiled symbol/export/input binding PASS, no process access). Before-images preserved under managed-plan-before,constructor-before,initial-year-before. Historical pin guards remain strict. Initial failed/report-only producer runs retained; use final evidence above.

Separate coherent GUI: J:\\FM08dev\\Launcher_ReputationRankings_DEV_20261202_01\\FM08-Extended-Launcher-X54-AnnualRankInfo\\FmLauncher.exe. Native/helper paired, deployment/runtime proof/outer manifest/RC hashes updated, old metadata preserved under ANCESTRY. Passive getter QueryTrace is not double-installed; existing reputation/awards observers stay chained. Rules ac3b4127 and source DB83f62a99 unchanged. Original c398 QueryTrace sibling and shared runtime were reverified unchanged by package producer. This is a private candidate, NOT a release or actual FM proof.

Exact test copy: J:\\FM08dev\\Dane\\games\\UEFA_ROUND_COUNTS_J_20261203.fm, from PROTECTED J, date4September2009/token152224. Save SHA4eed0afee5c5fec927926ef63e8c4c2a7ce2a029d78583dc3d7b00f68f64a9e2; companion07b39e02392be9a6fe701014bd596c076c73f3f86172996241899f9ea1b40593 at .fm08-uefa/<saveSHA>.uefa, existing companion accepted ONLY if exact. No normal J overwritten. Three authentic books/99 rows;2008UELQ1=8,2009UELQ1=5,2009ConferenceQ1=23;1290 credits501+503+286. Never substitute current graph for all historical years.

NEXT: agree fresh-process FM trial, then open ONLY AnnualRankInfo launcher and load the exact test copy, pause/no save/no holiday. Passive reputation_rankinfo_live_read.py --package <AnnualRankInfo> --output <NEW run> --pid <FM> verifies exact installed branches, existing YEAR chain, load/count receipts, all99 actual owner rows, raw World4 and Finance2,1290 credits; it never calls exports or writes process memory. Its binding-only mode already passed; actual live path is NOT executed/proven yet. It does not claim per-getter execution tracing, UI navigation, or independent bank-ledger replay. Then inspect current2009 vs archive2008 in UI, save/load, annual rollover and new-career checks. Unpublished constructor/initial annual timing and actual native patch/rollback remain real-FM test requirements. Do not mark the goal complete, repair inflated old careers, clamp global reputation, or merge release/main.

'''
    changes = []
    for i, path in enumerate(docs):
        raw = path.read_bytes()
        before = out / 'before' / (str(i) + '-' + path.name)
        before.write_bytes(raw)
        text = raw.decode('utf-8-sig')
        path.write_text(card + text if i < 2 else text + '\n\n' + card, encoding='utf-8', newline='')
        changes.append(dict(Path=str(path), Before=wb.digest(before), After=wb.digest(path)))
    assert docs[2].read_bytes() == docs[3].read_bytes()
    assert all(wb.digest(path) == digest for path, digest in originals)
    wb.dump_new(out / 'RESULT.json', dict(Status='RESUMED_COHERENT_CANDIDATE_AND_J_COPY_READY_FM_AGREEMENT_PENDING',
        Launcher=package['Launcher'], Save=str(target), SaveSha256=wb.digest(target), Companion=str(companion),
        CompanionSha256=wb.digest(companion), Documents=changes,
        Evidence={str(path): wb.digest(path) for path in (package_report, binding, preserved)},
        ProtectedJUnchanged=True, QueryTraceNativeUnchanged=True, GameStarted=False, ProcessAccess=False, ReleaseMerged=False))
    print(json.dumps(dict(Status='READY_FOR_AGREED_FRESH_PROCESS_TRIAL', Save=str(target), Documents=4)))


if __name__ == '__main__':
    main()
