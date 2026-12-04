"""Record source/runtime evidence and the managed-only fix without source edits."""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import shutil
import pefile

ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
EVIDENCE=BASE/'autosave-name-20261126T145156688988Z'
BUILD=BASE/'autosave-fix-20261126T145745933422Z'
PACKAGE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/AutosaveFix_X50_20261126_145904_429385'
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def load(p):return json.loads(p.read_text(encoding='utf-8-sig'))
actual=load(EVIDENCE/'RESULT.json');checks=load(BUILD/'name-checks/RESULT.json');ready=load(PACKAGE/'READY_AUTOSAVE_FIX.json')
game=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/runtime/game/fm.exe'
assert sha(game)==actual['EXESHA256']
image=pefile.PE(str(game),fast_load=True)
assert image.get_data(0x0125B300-image.OPTIONAL_HEADER.ImageBase,10)==b'auto save\0'
assert checks['NativeReceipt']['RuntimeEpoch']==checks['Request']['RuntimeEpoch']
assert checks['Count']==26 and ready['ManagedSaveLoadBarrierChecks']==14
assert checks['SnapshotSectionsIdentical'] and checks['FinancialYears']==[{'Season':2007,'Credits':504}]
result=dict(UTC=datetime.now(timezone.utc).isoformat(),Status='MANAGED_FIX_AND_EXACT_SEPARATE_RECOVERY_READY_USER_FM_LOAD_PENDING',
    Cause='Pinned ASCII autosave literal at0x0125B300 misread as UTF16 in prepared name and kind1/2/4 copied observations; native wfopen supplied correct wide absolute path',
    EXESHA256=actual['EXESHA256'],ActualTrace=str(EVIDENCE/'RESULT.json'),
    OriginalPendingSHA256=actual['PreparedJournalSHA256'],NativeSaveSHA256=actual['OriginalSaveSHA256'],
    ActualNativeCloseObserved=True,TraceSequence=[1,5,2,4,6,7],
    OriginalSnapshotNotReinvented=True,EveryFrozenSectionMatches=True,
    RecoveredSave=checks['RecoveredSave'],RecoveredDate=ready['RecoveryDate'],Credits=504,
    Recovery='Explicit isolated replay with exact pinned-literal decoding, actual epoch/world/date/thread and unchanged native bytes; not automatic replay based only on path',
    ControllerSHA256=ready['LauncherAssemblySHA256'],NativeModuleSHA256=ready['NativeModuleSHA256'],
    NameAndRecoveryChecks=26,ManagedSaveLoadBarrierChecks=14,All16RuntimeInputsPinned=True,
    GUIPackage=str(PACKAGE),GUIProcessId=3928,GameRuntime='PENDING user recovered-B load then real save/autosave',
    NoHotPatch=True,NoDatabaseWrites=True,NoOriginalSaveRewrite=True,NoFileDeletion=True)
with (BUILD/'DELIVERY.json').open('x',encoding='utf-8') as f:json.dump(result,f,indent=2)
addition='''

## 26 November 2026: pinned ASCII autosave name and isolated recovery

RUNTIME failure in X50 FM14112: the first observed save used native narrow
literal `auto save` at0x0125B300. Global save receiver0x01911208 +30 held that
pointer. Original EXE bytes independently confirm ASCII `auto save\\0` at that
address (EXE SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d).
The prior monitor and kind1/2/4 string observer interpreted it as UTF16, yielding
U+7561 U+6F74 U+7320 U+7661 U+0065. Actual wfopen supplied the correct wide path
J:/FM08dev/Dane/games/auto save.fm, so strict name correlation refused it.
This was a save-text decoder defect, not evidence of a reputation/database error.

MANAGED FIX: UefaNativeSaveText recognizes ONLY this exact pinned address AND
verifies its exact bytes, decodes it to `auto save`, and normalizes the matching
captured kind1/2/4 target. Count-prefixed/plain-wide paths are unchanged. No
general Unicode-to-ANSI guessing; identical Unicode at another pointer is not
converted. All filename, absolute-path, thread, world, date, FILE and successful
CRT-close guards remain. Only UefaNativeSaveTracker.cs and
UefaPrivateSaveMonitor.cs changed. Native DLL and its hooks remain a7b4d790...

ACTUAL complete native lifecycle1,5,2,4,6,7 was captured with drops0 and successful
fclose. Preserved native save SHA2561330affd19b02062051f4dbcbb5047487cecc1b1eb780acd16712d144834092f
matches the source/copies. A durable pre-save journal already held event975,
world token7986185 and date0x07D800B4 (29June2008). Isolated replay with the
original runtime epoch proves the normalized receipt and journal identify the
same complete save; the existing companion store bound the EXACT frozen
sections to a separately named UEFA_X50_RECOVERED_B.fm. All504 retained payments
match. Originals and old evidence remain unchanged. This is explicit recovery
with actual closed-file evidence, not automatic inference from a filename.
The earlier provisional recovery A is retained; B has the final actual-epoch
validation and is the intended user test file.

OWNED checks:26 actual-trace/name/Unicode/negative-guard/recovery assertions and
14 managed save/load barrier assertions PASS. Full26-section identity is NOT
claimed: the proof is equality of every section actually present. Real recovered
FM load and the next real autosave are still PENDING. No claim that an owned
mock/trace replay is already a new FM runtime result.

New managed assembly7b572a1fca6931d82cbb9dd3128a419a76abe089769a838f3ddceba9a1dcb5c5,
native unchangeda7b4d790f988f4ea82e5bed41f667c41d4f3427ea895c429ccd643997ea38b50.
All16 typed runtime inputs and strict CLASSIC/EXT catalogue checked. INI/schema
unchanged; no SI-saved database rewrite, source-save overwrite, hotpatch or file
deletion. New GUI AutosaveFix_X50_20261126_145904_429385 is open (PID3928) after
the user closed the old FM/launcher; user load of RECOVERED_B is requested.

Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/autosave-name-20261126T145156688988Z,
autosave-fix-20261126T145745933422Z/{RESULT,DELIVERY}.json and name-checks,
barrier-checks; package READY_AUTOSAVE_FIX.json and GUI_START.json.
'''
for name in ['ENGINE_MAP.md','UEFA_LAUNCHER_INTEGRATION.md','09_FINANCES_REPUTATION_SPONSORS.md']:
    canonical=ROOT/'FmLauncher/documentation'/name
    with canonical.open('a',encoding='utf-8') as f:f.write(addition)
    mirror=ROOT/'documentation'/name
    shutil.copy2(canonical,mirror)
    assert sha(canonical)==sha(mirror)
with (ROOT/'FmLauncher/data/research/PLAYER_MARKET_AND_RENEWALS_20261116/CHECKPOINT.md').open('a',encoding='utf-8') as f:f.write(addition)
resume=ROOT/'wznowienie.md';old=resume.read_text(encoding='utf-8-sig')
resume.write_text('LATEST 26NOV_ASCII_AUTO_SAVE_LITERAL125B300_BUG_CAPTURED_AND_MANAGED_FIX26PLUS14_PASS; EXACT_RECOVERED_B29JUN2008_EVENT975_504PAYMENTS_BOUND; GUI3928_AUTOSAVEFIX_X50_145904_OPEN_USER_RECOVERED_B_LOAD_PENDING; NO_DB_SOURCE_SAVE_WRITE_OR_HOTPATCH; UEFA_LAUNCHER_INTEGRATION_20261124/autosave-fix-20261126T145745933422Z/DELIVERY.json\n\n'+old,encoding='utf-8')
print(json.dumps({'RecoveryDate':ready['RecoveryDate'],'Payments':504,'Checks':[26,14],'GUI':str(PACKAGE/'FmLauncher.exe'),'DocumentationMirrors':'PASS'}))
