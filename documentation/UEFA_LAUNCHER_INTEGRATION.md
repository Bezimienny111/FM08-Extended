# One whole-module launcher switch ? integration findings,24November2026

## 24 November 2026: successful ESI receiver accepted in FM; shared Process exit bug reproduced and fixed

Old GUI59ec/FM8928 exit produced the user's exact message: Unexpected error: No process is associated with this object. Diagnosis: GameLauncher.process and OwnedSession.owner.Process refer to the SAME managed Process wrapper. Release disposed OwnedSession first (which disposes that wrapper) and then evaluated process.HasExited for LeagueChanges.End. This was a managed lifetime ordering error after FM exit, not evidence of a damaged .fm/.uefa or new sporting allocation failure. Old private GUI13340 and FM8928 are independently confirmed exited; no kill/close-game command was issued.

SOURCE correction: stop ordinary TeamTalk/LeagueChanges/LeagueDiagnostics consumers BEFORE OwnedSession.Dispose, then clear fields and dispose the already closed local wrapper idempotently. Existing live-game/worker guard remains. SharedProcessExitChecks20261124 uses a naturally exiting dotnet child and the REAL GameLauncher -> OwnedSession -> ProcessOwner disposal chain, with only unused native-handle slots represented by owned streams. It reproduces the exact old59ec exception and passes4checks under the correction, including cleared ownership and repeat Dispose/CheckExited. No FM launch/attach/termination or file deletion. Evidence exit-disposal-fix-20261124_213649_135447/RESULT.json. New full assembly7226a7f7d99b8cc29ea7c0f818b67998e356f4946ad069386de4e306758a47a1;14managed persistence checks executed against this exact assembly. Unchanged ESI/shared/classic payload17x86 and UI/package38 evidence remain explicitly reused, not relabeled as new runtime.

CURRENT GUI Launcher_UEFA_GUI_DEV_20261124_214053_953581, PID19104; user PLAY created exactly one FM17940. Native07c/policy/rules/data source identities unchanged. User loaded existing UEFA_LAUNCHER_A. ACTUAL_ESI_A_LOAD_ACCEPTED.json and annual-progress-retry-20261124-214342-593874 prove actual native filename, completed phase7/active0, exact original finance/qualifier/cards, both29code getter tables5/12, and corrected observer machine code8B442404894714. LoadBegin and LoadReturn both record01911140 for mode1 metadata and mode0 full load, matching thread/generation/result1, no dropped events or active loads. The ordinary LoadedCareer predicate is now TRUE. This accepts the ESI receiver correction in FM and supersedes earlier live-ECX and SEH/C4C guesses. It does not retroactively accept old59ec.

User saved NEW UEFA_LAUNCHER_B.fm. Independent LAUNCHER_B_AUTH_20261124_2146/RESULT.json authenticates SHA89ae1735f62d94b8f087afdfa669c139bb0ee2ed70a2ed00307ca4945e5f84ff and matching .uefa to explicit passive capture annual-progress-retry-20261124-214528-211115. Date7July2007, native2007, all qualifiers/cards/finance retained; no first participation payouts yet is expected at this date. A stays protected. Current pending action: reload B in SAME game, pause/no save/holiday. After matching actual load, test hiding ONLY launcher window while keeping FM open and a fresh hidden-window save; then shared-feature seasonal test and whole-module OFF/native CLASSIC dispatch. Actual clean FM/GUI exit remains required; the owned managed exit regression is not a runtime substitute.

No originalR23/settings/skins/CLASSIC or EXT database changed. Private GUI uses its copied INI/JSON and own logs; snapshots/pins preserved. Current goal ACTIVE; not a release/merge or completed portability claim.


## 24 November 2026: C4C receiver hypothesis rejected; successful ESI receiver verified statically, new GUI ready

CURRENT RUNTIME: user launched PLAY in GUI13340/59ec and loaded existing UEFA_LAUNCHER_A; FM8928, native07c. Live filename/phase7/active0 and annual-progress-retry-20261124-212446-199538 prove complete finance/qualifier/card native sections exactly equal authenticated A. However, ACTUAL59EC_SEH_REJECTED.json/raw diagnostic proves Context still differs: begin01911140 versus return019FD7C. Therefore the preceding claim that originalESP+C4C is a restored receiver was WRONG and is explicitly superseded here. No successful shared league-load acceptance was recorded. A remains untouched and authenticated; no new save or holiday requested.

STATIC CORRECTION from original EXE157f plus preserved GHIDRA_ENGINE_20261107_R5/decompiled/functions/ram_465210.c: full function465210..466993 disassembles1637instructions. At465230 ECX is saved in nonvolatile ESI; shared return hook466978 runs BEFORE POP ESI466980. MOV ECX,[ESP+C4C] restores the prior SEH chain, followed by MOV FS:[0],ECX; it is NOT the manager receiver. Two other ESI writes466671/46669A are confined to cleanup/failure paths. Bounded CFG exploration from each reaches the normal end ONLY with AL=0 (18/17visited states, no indirect-jump gaps). Successful AL=1 returns therefore retain this in ESI. Normal native callees' nonvolatile x86 ABI is an explicit assumption; exceptional nonlocal exits are not successful normal callbacks. Static proof path CURRENT_ESI_STATIC.txt / load-receiver-esi-static-20261124_212805_354577/RESULT.json, full function.asm retained. No Java/Ghidra launch or frozen-export edit.

SOURCE GameLeagueDiagnosticsPatch now reads saved PUSHAD ESI+4 for LoadReturn, the same offset in standalone and called-observer frames. Existing Result==1, matching context/thread/mode/generation and zero-drop guards remain; failed loads do not assert valid receiver. Tests deliberately set incoming ECX, saved-SEH word and ESI to different values, so both previous wrong readers fail the new case. Added standalone CLASSIC begin/return x86 cases as well as shared UEFA cases. Latest build whole-module-esi-20261124_213028_841823:17 executable x86 cases,14managed persistence checks,38whole-module GUI/package checks PASS. Full assembly f71d3d43ebbe460fb0b00a73d300fb2a16ba26fcaea110136c3116301265e04b. These are static/owned proofs; the new successful ESI reader still needs actual FM confirmation.

Additional source-only reliability fix now in this build: UefaPrivateController atomically publishes actual monitor Problem and a caught stopped-Tick error through OwnedSession. GameLauncher surfaces it once in its error UI instead of depending only on an exception escaping Run (Run intentionally holds a failed game alive). No retries, automatic FM shutdown or dropped session ownership. Compile-only earlier artifact monitor-ui-error-source-20261124_212215_251426/RESULT.json is not claimed as a deployed runtime test.

NEXT READY GUI: Launcher_UEFA_GUI_DEV_20261124_213203_315078, assembly/helperf71d, unchanged native07c and policy/rules/source identity, pinned original game resources and copied current PRIVATE settings. SOURCE_SNAPSHOT and matching runtime proof preserved. preflight/RESULT.log verifies actual package/catalog/panel readiness and existing-FM refusal before child creation. The new GUI has NOT been started; old GUI13340 and FM8928 remain live. Pending user closes FM WITHOUT saving this negative trial. Then verify no live FM, gracefully close ONLY our old dev launcher (CloseMainWindow, no kill), sync any final old-private INI/JSON into the NEW package with backups/pins, verify READY, start new GUI. User PLAY then existing A, pause/no save/holiday. Read actual ESI-context equality and LoadedCareer gate before next save. No new career/editor needed.

Both classic/EXT one-compatible filters remain observed55to1; zero-compatible pre-start guard is owned38checked, not a native dialog proof. Public stableR23, its original settings/skins and both DB variants remain untouched. Current own-GUI/package/lifetime closure/next-year behavior is not yet fully accepted; portability still pending. Goal ACTIVE.


## 24 November 2026: zero-compatible launch guards checked on the corrected GUI assembly

Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/zero-compatible-launch-guard-20261124_211930_910125/cases/RESULT.json. The corrected59ec full assembly now has38 owned package/WinForms checks: both explicitly empty CLASSIC and EXT catalogs throw ModernUefaNoCompatibleDatabase before any FM child or unfiltered native fallback. Prior36 checks still pass; no production source changed for these two extra cases. This is launch-guard evidence, not actual zero/multiple native-dialog UI proof. Current private GUI13340 remains responding with no FM started yet; user PLAY then existing UEFA_LAUNCHER_A load is pending. Latest full state: PROGRESS_20261124_211747.md. No game restart, DB/save/skin/source-binary change was performed. Goal remains ACTIVE.


## 24 November 2026: real shared launcher load exposed old receiver bug; corrected whole-module GUI running

Real shared GameLauncher path ran in private210001 with FM19300/controller14632, assembly/helper3dff, native07c. Source entry called GameLauncher.LaunchPreparedUefa and normal CheckExited polling; no duplicate ordinary installer. All saved R23 switches were active (29rule overrides5/12, display, PA, aging, player/hidden/highlight panels, LeagueChanges and TeamTalk). Source-byte/readback installation succeeded before entry. User loaded existing UEFA_LAUNCHER_A. Passive annual-progress-retry-20261124-210914-958402 and package UEFA_A_EXACT_REPUTATION_CONTEXT_MISMATCH.json prove finance/qualifiers/cards BYTE-IDENTICAL to the authenticated A, native filename/phase7/active0 and both installed rule tables5/12. This is NOT accepted as complete coexistence because the ordinary league LoadedCareer gate failed.

RUNTIME CORRECTION: League diagnostic records include metadata load mode1/generation1, then actual career mode0/generation2; UEFA correctly counts one full load. The earlier test assumption that both generations must equal1 was wrong. More importantly, LoadBegin receiver is01911140, but LoadReturn recorded temporary live ECX019FD40 instead. The displaced native instruction at466978 is MOV ECX,[originalESP+C4C]; THIS is the receiver to record, before replay. New GameLeagueDiagnosticsPatch uses saved-frame+C70 for standalone or+C74 for called observer (PUSHFD/PUSHAD36 plus CALL4). EAX return status remains preserved. This fixes the old diagnostic context reader without dropping its match/thread/mode/generation guards. No change to the paused game, source DB or save. Negative evidence/raw events and both contexts retained.

Corrected build whole-module-corrected-20261124_211228_479282, full assembly59ecf046ea2ea27be9be4bcd7654497e3bdfc1bf9b62a2625d7833419742a29e. Fifteen owned x86 shared-load cases now assert the return receiver from the restored stack (deliberately different from incoming ECX), plus register/flags/stack/ordering/queue guards;36 actual WinForms card/package tests and14 managed persistence checks PASS. Prior separate whole-module-ui-build-20261124_210719_331331 had36UI and32configuration checks; use its actual RESULT, not a guessed path. No runtime correction claim yet.

WHOLE-MODULE UI SOURCE: UefaLauncherPackage reads a versioned pinned release descriptor separate from INI. It validates relative contained catalog/deployment inputs and unchanged startup pins, primary game and original classic resources; at launch it dispatches the SAME whole-module setting to real prepared UEFA or CLASSIC GameLauncher paths. Both paths validate catalogs before child creation. Source-only fallback retains legacy behavior when no module package exists; delivered module trial includes the descriptor. MainForm has ONE ModernUEFA feature card/details, EN/PL text and INI-compatible capture. Program loads package metadata before showing the form; no automatic game launch. Mode selection is per new FM process. No skin installation or DB edits. CLASSIC fresh-process errors now release local handles only instead of calling the legacy unresumed Dispose termination. Full active modern UI/session continues polling when its window is closed/hidden until user exits FM; actual lifetime test remains PENDING.

User closed FM19300. Direct process enumeration confirmed no FM. Started the PRIVATE GUI from Launcher_UEFA_GUI_DEV_20261124_211428_108879/FmLauncher.exe, PID13340, GUI_START-20261124-211553919.json; window FM08 Extended responds, stdout/stderr empty and NO FM started automatically. Package includes corrected59ec assembly, R23 apphost/runtime/deps copied into a NEW directory, private copied INI withModernUefaEnabled=true, strict schema1 JSON mirror and pinned descriptor UefaLauncherPackage.json. Protected stableR23/settings/skins/CLASSIC/EXT databases unchanged. READY.json pins11physical inputs; SOURCE_SNAPSHOT binds exact compiled sources. preflight/RESULT.log verifies actual package/catalog/original resources/panel readiness and refuses an existing FM before child creation. Current user action: GRAJ/PLAY in THIS GUI, then load existing UEFA_LAUNCHER_A.fm, pause/no save/holiday. Read actual runtime and corrected diagnostic begin/return before asking further actions.

Portability/final resource bundling remains a delivery task: nested private deployment references frozen J: inputs. The prepared game tree is590files/about1.03GB; protected old save metadata is NOT a runtime input that should be copied into a release. Do not copy arbitrary protected saves or relabel current absolute-path trial as portable. No release/merge/push requested here. Goal ACTIVE. Current full-launcher runtime and GUI close lifetime, CLASSIC dispatch through this final UI and fresh save/load still require evidence.


## 24 November 2026: CLASSIC filter accepted; shared GameLauncher start ready, not yet run

RUNTIME CLASSIC: original J:/FM08dev/fm.exe (157f), original comps.efa d5aed6f0, no Fm08UefaDraw.dll in loaded module inventory. User selected New Game and reported automatic continuation (not an explicit database-name label). Exact scoped selector witness classic-trial-prep-20261124_204117_395637/live-selector/selector-read-20261124_204633132089/RESULT.json verifies enumeration1,55 input,1 retained,54 rejected, layout0/pathStage0, both CALL targets and immutable whitelist SHA8b3246a3. The sole allowed directory is CLASSIC TEST_X49. ACCEPTED_CLASSIC_FILTER.json preserves that scope; this is NOT a new CLASSIC career/save/season acceptance. Together with prior actual EXT55to1 proof, both one-compatible modes are now observed. Current classic FM14428/controller10068 remains open; user close is pending before any shared UEFA start.

NEW SOURCE CONFLICT FOUND AND REPORTED: ordinary GameLeagueDiagnosticsPatch.LoadAddress/ReturnAddress and UefaPrivateLoadPatch.Begin/End target the SAME EXE entries465210/466978 (7 original bytes each). Installing both independently would fail original-byte guards; bypassing those guards is not a solution. Both source install paths now support a SINGLE load owner with diagnostic observers. SuspendedGameProcess.ApplyLeagueDiagnostics(sharedUefaLoad:true) installs annual/save normally, allocates readback-verified RET-only load observers, and leaves both EXE load entries untouched for UEFA. UefaPrivateProgram.Start accepts the complete observer pair and passes it to the load owner. Begin observer runs before UEFA begin; return observer runs only after the complete UEFA end gate. Original EXE instructions are replayed exactly once. Called observer adds4stackbytes: load mode is saved-frame+48 instead of standalone+44. Standalone default paths keep their old behavior.

OWNED X86: shared-load-handoff-20261124_205426_958325/RESULT.json has15 passing executable cases: both begin/return, observers absent/present, DF0/1, modes0/1/165/255, full queue and busy lock. Checks cover stack balance, original SEH replay, all original GPR results/nonvolatiles, CF/DF preservation, CLD at UEFA callback, telemetry fields and observer ordering. No FM calls/writes. Earlier harness failures are preserved: missing Collections.Generic import; a fixture continuation ADD ESP changed carry and was replaced by LEA; original fixed-address allocation conflicts were retried only in fresh OWNED processes and all attempts are retained. Semantic failures were not retried. This is not an in-game coexistence claim.

PREPARED BACKEND SOURCE: GameLauncher.LaunchPreparedUefa validates catalog/panel settings and uses UefaPrivateProgram.Start's one fresh suspended child for ordinary feature preparation, scoped EXT filter and complete UEFA controller. It starts one dedicated monitor worker; ordinary polling remains on the launcher's UI thread. Modern-session disposal refuses resource abandonment while FM or worker remains live. MainForm close can hide the window and keep its existing polling active until FM exits; that GUI lifetime path is SOURCE ONLY, not a tested visible integration. Ordinary display/diagnostic exceptions in this modern path are reported without killing FM or dropping its persistence monitor. Public Launch(config) still refuses ModernUefaEnabled=true until final package/card wiring is delivered. There is no new public toggle yet.

Prepared package UEFA_Launcher_Private_20261124_210001_498699: full assembly/helper3dff28e3126ebcdb0d95f62181d6c242f62ae8294643489292aae0a37ed89ceb, unchanged native07c, exact inputs/rules/catalog/source binding retained. It contains a byte-copy of R23 INI and calls the REAL GameLauncher prepared API plus normal polling, rather than duplicating feature installers in a trial entry. Display command-line options now respect the selected settings; no automatic --windowed is inherited when display override is absent. Skin readiness/language and actual CLASSIC/EXT file catalog passed before deliberate live-FM refusal in preflight; no process was created by this refusal. Stable R23/settings/skins/databases are unchanged. Latest full assembly has14 managed save/load barrier checks; prior32 INI/JSON/UI-carry checks are in prepared-host-compile-20261124_205559_302667/config-cases/RESULT.json. New barrier proof/build: prepared-host-compile-20261124_205902_509847/RESULT.json. Sources archived and pinned in package runtime-binding-proof.json; inherited unchanged native evidence remains explicitly inherited, never relabeled as new FM proof.

NEXT: after user closes classic FM, verify no live FM, verify READY/config/assembly/manifest pins and start the prepared shared entry with7arguments. Read SHARED_LAUNCH_STARTED.json/stdout/stderr before asking the user to load existing UEFA_LAUNCHER_A.fm. No new career/holiday initially. Verify actual A load archive and ordinary hooks/diagnostic load begin-return before continuing. Public GUI switch/resource delivery, actual window-close lifetime behavior, zero/many actual selection and portability remain pending. Goal ACTIVE.


## 24 November 2026: EXT full-session save/load accepted; original CLASSIC picker trial started

RUNTIME: the full controller/helper assembly6f864ee8 (private201917, FM18304/controller7324, native07c) created a new TEST_X49EXT England/Small career dated7July2007. Passive initial observations annual-progress-retry-20261124-202845-541270 and native-history-gap-20261124-203008074315 prove all three qualifier structures and correct initial Super Cup603/868. User saved UEFA_LAUNCHER_A.fm, SHA95210e3d617d14dc3d6e4f125d6488b00c565996b5595f6bdb8eb40fa6282e42. LAUNCHER_A_AUTH_20261124_2038/RESULT.json authenticates matching companion and exact finance/qualifiers/cards against passive capture203734. User actually reloaded A; ACTUAL_LOAD_ACCEPTED.json verifies native filename, completed phase7/active0, date7July2007 and byte-identical annual/finance/cards/qualifiers in capture204004. This supersedes the previous pending fresh full-assembly save/load check. No long holiday or ordinary-feature coexistence was tested here.

User closed FM18304; direct process enumeration verified no FM before starting the original-resource CLASSIC trial. Current FM14428/controller10068, prep classic-trial-prep-20261124_204117_395637. Full assemblyf6b4d5461c348243af42b45ab9f37788e2cc6d3663f6a5042391231a875d5b16; entrydc668dcba10c7f15f4537f86c4394c94db75653a06efb915572adaa7b22c7d66. Original J:/FM08dev/fm.exe SHA157f and original comps.efa SHAd5aed6f0058c10a1c4688474e1b2c9c819c052ccdf785d54e368409259473d78; no modern module loaded by the trial. Catalog111502 contains explicit CLASSIC TEST_X49. Installation record live-selector/installation.json confirms two scoped CALLs armed before first Resume, state001D0000/code001E0000. This is installation only: user New Game/CLASSIC-only UI reply and passive count/hash/module-absence check are PENDING. No new CLASSIC career/save/holiday requested. Original game resources, R23, skins, DBs and prior saves unchanged.

SOURCE: SuspendedGameProcess.DatabaseSelection.cs now exposes ReleaseHandlesOnly for this owned trial, deliberately bypassing the legacy unresumed Dispose termination. It only disposes local handles, does not close/kill/resume the game or free its allocations. Existing legacy caller behavior is not changed or newly approved by this narrow addition. New explicit ClassicDatabaseSelectionTrial20261124 entry validates exact original resource hash and real catalog before creating ONE fresh child; already-running FM is refused before creation (PREFLIGHT.json). The passive database-filter reader accepts an explicit CLASSIC record and validates original executable path/hash, resources, module enumeration, both CALLs and immutable whitelist. This is source/read-only tooling, not the missing public OFF checkbox integration.

Remaining public delivery: whole-module UI switch/backend wiring, prepared-resource selection/portable packaging, GUI/controller session lifetime and ordinary-feature coexistence. Zero/multiple-catalog actual UI and portable non-ASCII/network catalog roots remain unproved. Keep native source ABI/owned x86 tests/actual FM acceptance separate. Goal ACTIVE.


Status: CONFIGURATION / SHARED-START SOURCE IMPLEMENTED AND COMPILED; full GUI/backend/filter integration remains pending, not implemented in public R23. Current live proof uses the separate private owner/package. One switch must select the entire CL/EL/Conference implementation, including admission, qualifiers, draws, matches, coefficients, money, history, native UI and save/load. No individual subfeature switches are proposed.

## Configuration compatibility

Reserve optional INI-only `Features.ModernUefaEnabled`, defaultfalse. Keep `[JsonIgnore]` for old strict schema1 JSON readers, no schema bump or changed meanings of29match-rule codes. Existing INI writer reflects boolean properties, but the reader is explicit: adding the property alone would write a value it cannot read. UI Load/ReadConfiguration and dirty fingerprint must also carry it; current fingerprint explicitly adds only TeamTalkReactionsEnabled beyond JSON. Preserve unknown sections/keys/comments and newer-schema refusal. Do not expose an active switch before its launch backend exists.

## Exactly one process owner

Current `GameLauncher.Launch` creates `SuspendedGameProcess`, installs ordinary selected features, then resumes. Current `UefaPrivateProcessOwner.Start` also creates its own suspended child through the R23 helper and waits at an entry bootstrap. Calling both paths would start two games. Extract/compose a single owned start, with ordinary feature patches and complete UEFA save/load/annual/money monitors armed before releasing entry. No attachment to an existing user game. The UEFA controller must live for the game session, not only button click. Closing a launcher/controller must not terminate FM or silently discard pending companion capture. Validate hook overlaps and test other enabled features together; a private standalone success is not coexistence proof.

## Game resources and mode isolation

Current private UEFA package has its own prepared game-resource tree and hash-bound comps.efa. Selecting ON must use a prepared compatible resource bundle; launch itself should validate inputs, not overwrite original FM resources. OFF uses the original game path/resources with no modern competition module. Never derive CLASSIC from EXT or restore by deleting files. Do not copy the development absolute J: paths into a distributable manifest without a separate portable packaging step. One mode is chosen before process creation; an already loaded EXT career cannot be converted to CLASSIC by toggling the box.

## New-career database list

User requested only compatible EXT databases when ON. Existing static finding `WHOLE_MODULE_SWITCH_AND_DATABASE_FILTER_DESIGN.json` / `database-filter-static-20261124-131832-805929` identifies new-career CALL5073D4->C5A420, before automatic selection/count/dialog. Do not globally hook C5A420 (also used for installation/default resolution), filter labels after counting, rename directories or remove databases. Zero results can trigger C5B1E0 re-enumeration: this must not silently bypass the filter. Use explicit compatible database metadata, not suffix alone. Current save identity4c2d2dae is a preserved world/source binding, not the physical directory inventory61cdd9c6; do not substitute one for the other. User approved24November2026: OFF shows only explicitly compatible CLASSIC databases, hiding EXT; ON shows only explicitly compatible EXT. Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/CLASSIC_EXT_FILTER_APPROVED_20261124.json. This policy is not yet a working native filter.

## Remaining proof

Configuration roundtrip/old JSON/unknown-key retention; single-process start and actual ordinary-feature coexistence; compatible EXT selection including zero/one/many databases; mode/resource separation; completed native save plus companion restore under the integrated launcher. Keep current private runtime evidence separate from these pending delivery checks. No new UI/INI/configuration change has been deployed by writing this design.

## Source implementation checkpoint,24November2026

The optional `Features.ModernUefaEnabled` boolean is implemented, default OFF, INI-only with `[JsonIgnore]`. The explicit INI reader, reflected writer, UI load/capture and dirty fingerprint carry it. Schema1 JSON remains strict and excludes both INI-only options. No visible active toggle or deployed R23 change: `GameLauncher.Launch` currently refuses a saved true request explicitly before process creation, rather than silently starting classic FM while the backend/filter is incomplete. EN/PL refusal text exists.

`GameLauncher.InstallStandardFeatures` now contains the unchanged ordinary-feature patch sequence, extracted from the classic launch path. It does not create/resume/attach/close/terminate a process. `UefaPrivateProcessOwner.Start` accepts an optional callback on its own newly created suspended helper before the first Resume, plus an explicit DPI option; default private callers retain the old ordering. This is a composition point, not actual installed coexistence proof.

`UefaPrivateProgram.Start` now returns an `OwnedSession` containing the validated complete controller, owner and log. Its CLI delegates to the same session. Input hash/policy/runtime-proof checks remain before child creation; no second launcher start is called. Session disposal refuses silent release while FM remains alive. If the monitor stops, Run reports the failure and retains ownership until the user closes FM, without retrying held transactions or terminating the game. The GUI must still host the session worker and implement a lifetime policy; this source change alone does not wire it into GRAJ. A new controller build needs a new matching proof; old deployed proof must not be relabeled.

Validation: `UEFA_LAUNCHER_INTEGRATION_20261124/session-compile-20261124_192442/RESULT.json`: complete source compile plus32 checks for INI/JSON defaults, roundtrip, unknown preservation, schema refusal, UI carry/dirty save, interim backend refusal and incomplete deployment rejection before the callback. Native writes0, FM launches0. Assembly SHA256 `6b89c3888eb6f061981eb6fbe7b1cd8e2753eb8a52b607fbc52909b4234d6e76`. Earlier failed checks are preserved: wrong expected wrapper error corrected to ConfigReadError/ConfigSaveError; an invocation used a nonexistent language-file path and was rerun with the actual source resource. These were harness issues, not fixes to the production schema or language loader.

Still pending: native candidate/property/list ABI and both enumeration paths; explicit compatible DB catalog and zero/one/many behavior; integrated resource/manifest selection; GUI switch and full-session hosting; existing-career mode rejection; hook overlap and actual ordinary-feature coexistence; native save/load under the integrated build. Current live July trial and accepted JUL_B remain unchanged.

## Native list ABI refinement (static, not installed)

`database-list-abi-static-20261124_192931/RESULT.json` binds original EXE157f484b bytes and immutable decompilation copies. CALL5073D4->C5A420 is caller-cleanup8, AX count becomesSI before selection; CALL507410->C5B1E0 has the empty-list re-enumeration atC5B21B. Existing array shape: slots pointer+4, signed16 count+8/capacity+C; vtable1234390+2C targets913D30 and returns a slot VALUE. Vtable+34 targets43B970, releasing the referenced variant and zeroing its slot. Vtable+30 targetsB87180, which only locates that slot and tail-calls+34; it is NOT an erase/count/compaction operation. A future filter must preserve retained ownership, release rejected variants exactly once and compact/update count safely. No candidate-path values or actual filtering were observed in FM. The file-property route F5BF40/F4C250/F5BF60 is recorded but candidate type/path contract remains open.

##24November2026: scoped database filter implemented, owned x86 PASS; fresh FM pending

SOURCE `GameDatabaseFilterPatch.cs`: CALL5073D4 replaces only new-career enumeration; original C5A420 called once with both original cdecl arguments. Stable pointer compaction retains original order, native slot-release virtual+34 is called once per rejected item, stale tail slots zeroed, signed16 count updated. Unsupported list layout returns0 to the scoped caller without mutating/freeing an unknown object. CALL507410 gets a preferred-choice wrapper returningFFFF for filtered count0, preventing C5B1E0 unfiltered rescan. General enumeration/default-install lookup is untouched. Readback and original-byte guards precede bootstrap release.

IMPORTANT REFINEMENT to earlier static base-vtable note: F7FC60 constructs the ACTIVE list with VT01670248, not destructor/base VT01234390. Their+2C/+30/+34 slots are identical (913D30/B87180/43B970); derived deleting destructor+1C differs. Data layout remains slots+4,count16+8,capacity16+C. Production checks the active constructor vtable. Do not claim base-vtable observation was a live candidate read.

Source `GameDatabaseCatalog.cs` checks a hash-pinned schema1 catalog, explicit CLASSIC/EXT identity, unique contained directories, all10core DATs, XML and variant manifest, all relevant actual .dat/.xml/.edt/.ddt/.lnc inputs, and EXT rule hash. It never infers identity from an EXT suffix. Zero compatible results remain zero. Current native path comparison is GUARDED ASCII/slash/case-only; non-ASCII catalog roots are refused before startup and remain a portability obligation, not silently treated as compatible. Candidate native file-property/path/type values still await FM observation.

Evidence: filter-integration-build-20261124_194518/RESULT.json: full source build,32config/refusal checks,11catalog checks,12actual owned x86 cases,14companion load/save barrier checks using protected JUL_B with288credits. No game accesses/writes/starts. picker-trial-build-20261124_194743/RESULT.json repeats current12native cases and verifies REAL paired49/49EXT catalog/all pinned files. Earlier failed generator compile was a missing explicit Collections.Generic using and is retained in database-filter-owned-20261124_193655; no production exception was suppressed.

Private prelaunch then caught a real managed binding conflict: a full assembly named FmLauncher cannot load the different R23 FmLauncher0.1.3 into its same default context (helper-binding-preflight-20261124_195055/preflight-old-helper.log). Corrected before creating ANY FM: new private package uses its OWN exact pinned full assembly as helper. UefaPrivateProcessOwner now compares declared and actually loaded helper file hashes before creating the child. This changes no stable R23 file.

READY private package `J:/FM08dev/UEFA_Private_20261124_195210749256`: controller/helper70e1a8b6b9e3c29d99c8cfeff8b80c100ebde8e26860374e46af818ed61847c1; separate trial entrydd8d74d8316db328a219f3aa73fe034ae3f9cdb35ec4f1017c6d25725d803a59; unchanged native07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59. Catalog111502c75432026f7f26badc550203b3a460235f1091d15901ed26d7dc559a47. PRELAUNCH.json proves the actual loaded helper hash/ABI and real EXT catalog BEFORE process creation; it is not native selector runtime proof. Source build picker-bound-helper-build-20261124_195207. Financial production sources are unchanged; same legacy source binding4c2d retained. Current actual FM2620/old controller6696 still active and unchanged; user has pending request to close manually. Do not start another process or hotpatch it.

Next trial: after verified user closure, run dotnet FmLauncher.Tests.dll private-deployment.json database-catalog.json <catalogSHA> J:/FM08dev/Dane/db from the NEW package, hidden, with unique redirected logs. Recheck pinned inputs before start. It owns exactly one fresh game and complete UEFA session. After log confirms hooks armed/entry released, ask user ONLY New Game then stop at database/league selection, no career completion/save/holiday. Read installed-filter JSON/state and native candidate lastpath/types/counts before claiming actual EXT-only behavior. OFF CLASSIC-only is source/owned-proven but still needs its own actual start. GUI switch/resource selection/session lifetime and ordinary-feature coexistence remain pending; protected R23 is not modern-enabled.


##24November2026: frozen selector trial after negative-capacity guard

This supersedes the earlier READY package195210 for the NEXT launch only; current FM2620/controller6696 remains unchanged. Final package: `J:/FM08dev/UEFA_Private_20261124_195745170387`; controller/helper SHA256 `faa9d0b6d45fcb71a3410615016fd2642074ce6dfbf7ca60da0195f7c86b6539`; trial-entry SHA256 `f89c5561d50712934df5a965b1212da9c2424262f38f4d2ea1f7cee6e6e441fc`. Native07c, rules, DBs, catalog111502 and source binding4c2d unchanged. PRELAUNCH.json verifies actual loaded helper and real catalog before child creation. Public UI/backend/coexistence are still pending.

Added13th OWNED x86 case exposed an unsigned comparison accepting negative signed16 capacity; before failure preserved in negative-capacity-before-20261124_195639/before.log. Fixed by explicitly rejecting negative capacity BEFORE comparison/mutation. All13current cases PASS against exact final full assembly, source-pinned in picker-final-owned-20261124_195741/RESULT.json. This does not prove native selector behavior in FM. Previous config32/catalog11/barrier14 evidence stays separately scoped; none is relabeled as live integration.

Passive reader prepared: `FmLauncher/native/UefaModern/read_database_filter_20261124.py --package J:/FM08dev/UEFA_Private_20261124_195745170387`. It opens only the exact recorded fresh PID with the pinned loaded module, checks both call destinations, stable bounded header and SHA of the immutable native whitelist after clearing only diagnostic bytes. It records last path/type/counts. No native calls/writes and no borrowed-pointer dereference. No native completion seal exists, so its status explicitly requires combining observation with returned selection UI, never automatically accepting a stable mid-call snapshot. AST syntax checked, not run against old FM.

User has pending async closure request. On reply, verify all FM processes have exited with Get-Process (CIM name query returned no rows despite actual PID2620, so a CIM-only absence is not sufficient). Recheck prepared file/source pins and launch only the final package with hidden dotnet, its4arguments and unique redirected logs. Do not launch earlier194856/195210 packages. User action after successful entry release: click New Game, stop at database/league selection. No full new career/save/holiday needed until selector readout. Preserve JUL_B.


##24November2026 20:02: selector fresh process started, UI action pending

User-owned FM2620 and controller6696 exited; direct .NET process enumeration confirmedFMcount0 and old log explicitly recorded exit. No kill/close command. Rechecked final package/source/policy/25DB/protectedJUL_B pins, then started hidden private `UEFA_Private_20261124_195745170387`: FM3008/controller16584, helper/controllerfaa9d0, native07c unchanged. Startup log startup-20261124-200011424-out.log confirms complete save/load/annual/money controller armed and entry released. Filter installed before entry, state01E20000/code01E30000, two scoped new-career CALLs. Error log empty.

Two passive reads (latest selector-read-20261124_200150957603/RESULT.json) verify both native call destinations and immutable compatible-list SHA, one EXT path TEST_X49EXT; enumerationCalls0. This is runtime INSTALLATION proof only, NOT actual filtering acceptance. User has pending async request: click New Game, stop at database/league selection, no loaded save/full career/save/holiday. After reply, rerun read_database_filter_20261124.py --package <samepackage>, inspect counts/layouterror/lastpath/types and user UI before classifying. No restart merely because enumeration is not exercised. OFFclassic and public GUI/session/ordinary-feature co-use are still pending. Goal ACTIVE.


##24November2026 20:22: EXT database selector accepted in native FM

Current private package UEFA_Private_20261124_201917128130, FM18304/controller7324, full controller/helper6f864ee8da5f5e1866f7b244bfa1dc342471e33080bb17a390f591cc4acec644, unchanged native07c. User confirms only TEST_X49EXT / auto-selected. Exact passive witness selector-read-20261124_202213358472/RESULT.json: enumeration1, original55, retained1,rejected54, layoutError0,pathStage0, original immutable-whitelist SHA and both scoped native CALLs verified. ACCEPTED_EXT_DATABASE_FILTER.json combines returned UI and memory proof. This proves one-compatible EXT selection, not OFFclassic/zero/many actual UI or whole GUI feature coexistence.

Corrected hypotheses are retained: first live file property produced DB identifier (e.g.ZukowUpdate1.1), NOT absolute XML path (195745/selector-read-20261124_200313779555). fold is a TYPED_LIST. Native path conversion F5BF50 -> F82AB0 file/1 -> F84C90(error,list,create0) -> F832F0(out,flag1), then SI_STRING cleanup and SI_FILE cleanup/base+24, works in real UI. Second live witness201251/selector-read-20261124_201654513946 showed actual DESKTOP-367BDC5/J:/FM08dev/Dane/db/... prefix. Environment.MachineName independently matched DESKTOP-367BDC5. Expected approved directory now uses that native local-machine root. No DB/club/save data edits.

Classification is now a full first pass into an owned512byte bitset, before any native list release/compaction. Catalog requires exactly its one top-level XML identity. Evidence folder-binding-owned-20261124_201134 (13 mocked native-folder ABI cases/12catalog assertions) and native-root-owned-20261124_201912 (14 cases incl different-machine-root rejection/12catalog). Real catalog111502 unchanged. Static helper byte/decomp proof folder-abi-static-20261124_201250. Keep static/owned/actual layers distinct. Network and non-ASCII catalog roots remain explicitly unsupported portability work; unselected Unicode candidates can still be inspected/rejected.

Exact current controller sources are archived under package SOURCE_SNAPSHOT with SOURCE_SNAPSHOT.json, preserving hashes before independent GUI edits. Do not rewrite active manifest/proof. User next pending: finish NEW TEST_X49EXT career, England, ordinaryJuly2007,SmallDB, pause/no save/holiday. Read actual initialization before asking save. SourceHost changed from standalone799d/R23 helper to full session assembly; companion native end-to-end still needs a new check under this owner. OFFclassic filter must use ORIGINAL game resources without UEFA, not the prepared modern-resource clone. Public ON/OFF switch, prepared resource selection, normal-feature co-use and controller/UI lifetime remain incomplete. Goal ACTIVE.


## 24 November 2026, session end: integrated hidden-window save and clean exit RUNTIME PASS

Private GUI assembly7226a7f7/native07c791a6: actual B reload retained finance/qualifiers/cards and valid ESI-based ordinary load context. Closing only the launcher window retained its monitor; NEW UEFA_LAUNCHER_C.fm and hash-bound .uefa were authenticated against the paused game. C SHA25680d88c892c1d20b6605e2727919e88c6523f5e1982240214e17482c20c8ffc1e. C has not yet been reloaded. The user then closed FM normally without error; FM17940 and hidden GUI19104 both exited, log confirms Owned FM process exited at20:53:29Z, stderr empty. This completes ACTUAL runtime proof of the Process-wrapper disposal-order correction, beyond its owned regression. Earlier B-reload/actual-exit pending statements are superseded by this dated acceptance, not erased.

Evidence: `FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124/SESSION_END_20261124_2156.json`, `LAUNCHER_C_HIDDEN_AUTH_20261124_2152/RESULT.json`, package `Launcher_UEFA_GUI_DEV_20261124_214053_953581/ACTUAL_B_LOAD.json`. Full restart instructions and remaining scope: `PROGRESS_20261124_2156_SESSION_END.md` in the same research directory. Next: final GUI OFF/CLASSIC dispatch, then one efficient integrated ordinary-features/UEFA season-rollover regression. Prior standalone multi-season tests are preserved; no new engine mapping or patch was introduced during this closeout. Both processes are now stopped at the user's request; no release/merge/full-goal completion claim.
## 25 November 2026: final GUI OFF dispatch RUNTIME PASS, deliberately one CLASSIC entry

Resumed the SAME private GUI7226a7f7 (PID15836), no rebuild. User switched Modern UEFA OFF and launched through PLAY. Child FM4736 uses original J:/FM08dev/fm.exe157f and original comps.efa d5aed6f0; module inventory contains no Fm08UefaDraw.dll. Passive scoped native selector observation confirms55 candidates ->1 retained/54 rejected, both guarded CALL targets, layout/path errors0 and exact independently reconstructed whitelist TEST_X49. User reports automatic continuation without a database dialog, consistent with one compatible entry; no explicit name-label or CLASSIC season/save acceptance is claimed. Current catalog has only one entry per mode; omitted other non-EXT databases are not classified incompatible merely by suffix. Broader release catalog coverage remains a packaging decision/validation, not a reason to expose unverified bases.

Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/gui-classic-observation-20261125_082713709824/ACCEPTED_FINAL_GUI_CLASSIC.json and selector-read-20261125_082726977547/RESULT.json. Filter addresses were discovered read-only from pinned source-shaped code and independently reconstructed Data payload; observation-record.json is explicitly NOT an installation receipt. No game code/data writes, remote calls, extra compilation, deletion or native resource edits. Next user closure of CLASSIC FM, then same GUI ON/PLAY and existing UEFA_LAUNCHER_C.fm restore, followed by one integrated season-rollover test. Source/policy/module unchanged.
## 25 November 2026: final GUI CLASSIC acceptance and late ACK2 race correction (FM proof pending)

Actual final GUI OFF dispatch passed55->1 TEST_X49 using original resources and no modern DLL. Fresh ON-load C then held -229 AFTER managed ACK2: native coefficient owner phase2/result1/no reason, all finance/qualifier/card bytes exact authenticated C. Native ModernLoad4 ordinary service can race ACK2 between the loop condition and its finish_decision0 attestation. Real compiled old load-end code deterministically reproduces -229 with explicit MOCK runtime/owner. New code permits ONLY ACK2 to advance a stale ordinary refusal to unchanged mandatory final service(1) and owner retain. Six interleaving cases and existing29 native protocol checks PASS; failed final/missing ACK/refusal still block. This is source/owned proof, not a trace of the exact FM instruction interleaving or new FM acceptance.

New DLL adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864, unchanged managed7226, stage83/scope1150 PASS for exact new DLL. Only ModernLoad4 production C changed;54 unchanged production objects reused after all old source pins checked. New private GUI Launcher_UEFA_GUI_DEV_20261125_083912_306914 PID15936 started after user closure; pending PLAY/existing C restore/native active0 proof. Managed 'gameplay released' ACK log does NOT prove final native release. Evidence and resumption: UEFA_LAUNCHER_INTEGRATION_20261124/PROGRESS_20261125_0840_ACK_FIX_READY.md; CURRENT_ACK_RACE_BEFORE.txt/CURRENT_ACK_RACE_FIXED.txt/CURRENT_ACK_NATIVE_BUILD.txt/CURRENT_ACK_GUI_PACKAGE.txt; runtime failure UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-083029-825185/C_LOAD_FAILURE_DETAILS.json. Prior save/data policy preserved; no hotpatch, file deletion, new career or DB edit.

## 25 November 2026: corrected C restore and integrated season rollover RUNTIME PASS

Fresh GUI15936/FM7908, unchanged managed7226/new nativeadf65: existing UEFA_LAUNCHER_C loaded to phase7/active0/result1, actual filename confirmed. Finance/qualifiers/cards EXACT authenticated C; ordinary full-load begin/end receiver01911140/thread/generation matched, no diagnostic drops/active loads; both29code getter tables5/12. Evidence UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-084105-363633/EXACT_C_ACK_FIXED_LOAD_ACCEPTED.json. This accepts actual load completion under the ACK-race correction, beyond its owned tests.

User holiday reached4July2008 with existing enabled settings. Native actual competition objects all year2008 (CL11stages/EL7/CF7), new qualifier plan2008, held annual owner phase2/result1. Completed2007 financial book has502 credit receipts and TV paid36/36/36 with exact EUR pools853m/198m/57m. Native trophy-history checks passed after all three finals; old FairPlay notices/draw skipped; England20club table retained. Evidence annual-progress-retry-20261125-090956-213685/RESULT.json and current GUI log. User NEW UEFA_LAUNCHER_D save is pending, then authenticate/restore before remaining qualifiers. This is enabled-feature coexistence/annual transition evidence, not a claim that every parameter/feature branch was exercised (e.g.PA chance0). No save/load payout-preservation acceptance for D until actual save/readback.


## 25 November 2026: integrated D restore and newgen observer collector

UEFA_LAUNCHER_D.fm and V2 companion authenticated, then ACTUAL native D reload
passed at4July2008, phase7/active0/result1, generation2/epoch3. Finance, qualifiers
and cards are byte-identical to the explicit pre-save capture; all502 credits
and36/36/36 TV receipts remain unchanged. Ordinary load receiver/thread/generation
also match without dropped events. Evidence: UEFA_MODERN_FINANCE_20261120/
annual-progress-retry-20261125-092854-889249/EXACT_D_LOAD_ACCEPTED.json;
UEFA_LAUNCHER_INTEGRATION_20261124/LAUNCHER_D_AUTH_20261125_0920/RESULT.json.
User holiday to4September2008 is pending. No new live module/DB/source changes.

Newgen observation-only collector source FactoryObserver.h/.c now exists under
native/NewgenRoleShaping, with4096 bounded entries, explicit busy/invalid/overwrite
counters, typed snapshot and13 static startup/seasonal caller tags. Owned x86
fixture passed42 checks including raw copying, PLAYER/attribute immutability,
invalid-pointer containment and bounded overflow. It is NOT installed: no live
factory/trampoline/ABI proof, donor eligibility or once-only mutation acceptance.
Actual callback x87 control is recorded when invoked, but no real FM callback
has run. Evidence NEWGEN_POSITIONAL_SHAPING_20261125/observer-checks-20261125_093124_3918/RESULT.json.
Current game remains GUI15936/FM7908, managed7226/nativeadf65. See checkpoint
UEFA_LAUNCHER_INTEGRATION_20261124/PROGRESS_20261125_0933_D_RELOAD_AND_NEWGEN.md.


## 25 November 2026: integrated second-season qualifiers and entry payments PASS

Existing GUI15936/FM7908, managed7226/nativeadf65, actual4September2008:
209 native qualifying two-leg winners and all transfer routes match the frozen
plan, three earned36-club phase fields and396 exact scheduled fixtures confirmed.
Prior2007 financial year27120bytes is identical to D, preserving502 credits.
New2008 has177 qualification and108 participation credits (285new/787total);
all entry EUR rates match approved pinned inputs. New TV pools853m/198m/57m are
frozen, unpaid until phase completion. This is receipt/quote evidence, not bank
isolation against unrelated domestic activity. Calendar UI sorting differs from
seed-slot order; membership sets match, so order differences are not field loss.
Evidence UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-100139-636642/EXACT_SECOND_SEASON_QUALIFIERS_ACCEPTED.json;
UEFA_LAUNCHER_INTEGRATION_20261124/qualifier-read-20261125-100245-422450/RESULT.json;
UEFA_MODERN_FINANCE_20261120/annual-calendar-hold-20261125-100245-701360/RESULT.json.
No live patch/code change. Only exact new DLL/MAP pins added to existing passive
qualifier/calendar readers. E save/auth/reload remains pending. Current checkpoint
UEFA_LAUNCHER_INTEGRATION_20261124/PROGRESS_20261125_1005_SECOND_SEASON_QUALIFIERS.md.


## Integrated E save authenticated; actual E restore pending

UEFA_LAUNCHER_E.fm SHA25614613abb640e47636ddb239d11f11406500a2622e53090e164d034ed88361e1d
is saved at4September2008. V2 companion751064stored/17114317logical bytes
matches explicit capture100139 for finance/qualifiers/cards; full64372-byte plan
is byte-identical to verified native396-fixture source from calendar100245.
All502 prior plus285 new credits (787total), earned phase fields and retained
English table are preserved. Evidence
UEFA_LAUNCHER_INTEGRATION_20261124/LAUNCHER_E_AUTH_20261125_1020/RESULT.json and
FULL_PLAN_EXACT.json. User requested next: same-process E load, pause without
save/holiday. Actual E reload remains PENDING. GUI15936/FM7908 unchanged; no new
module or player mutation. Prior D retained; newgen observer remains uninstalled.


## 25 November 2026: actual E replay PASS; contained-runtime GUI prepared

E actual load preserves787 credits and exact qualifier/card/financial sections.
Full plan differs only in the required process epoch at104 (saved3/current5),
which existing logical-state code excludes; strict first comparison and exact
correction retained. After user opened January2009, ALL396 native scheduled
fixtures/dates/rounds are confirmed, no missing/issues. Evidence annual-progress-
retry-20261125-102218-219767/EXACT_E_LOAD_ACCEPTED.json and annual-calendar-hold-
20261125-102918-608521/RESULT.json in UEFA_MODERN_FINANCE_20261120.

Separate private package Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653 has
all16 typed runtime inputs relative/contained, same GUI7226/nativeadf65 and
byte-identical INI/JSON.590 prepared user-owned game files/612total copied,
~1.067GB. Not a public distributable game/installer; database pair/saves separate,
local original-game/user-data settings still chosen per computer. Actual copied
GUI read-only package/seed/two-season/finance parsers PASS; no FM started by them.
Source/CLI stage script and failed first rsp compile retained. No live patch.

User closed FM7908; own GUI15936 closed normally. New GUI11368 opened, user
PLAY/existing E load PENDING. Fresh relocated FM bootstrap/restore must still be
observed, not inferred from parser/copy hashes. Details and remaining scope:
UEFA_LAUNCHER_INTEGRATION_20261124/PROGRESS_20261125_1033_RELOCATED_GUI_READY.md.


## Fresh relocated FM bootstrap accepted; E not yet loaded

After user PLAY, GUI11368 created actual FM14088 from the NEW package's
runtime/game/fm.exe. Pinned module read confirms NEW runtime/native/Fm08UefaDraw.dll
adf65 loaded there; all controllers armed and FM entry released, stderr empty.
Source/old FM not reused. ACTUAL_RELOCATED_BOOTSTRAP.json records this concrete
progress. Passive load control is phase0/generation0/pathnull (no E yet), not a
failed load. Process14088 and GUI11368 are live/responding; this is a verified
wait for the already requested existing E load, not evidence of a hang or reason
to restart. No duplicate question or new trial. After actual E completes, use
its unchanged authenticated source14613abb and require native phase7/active0.


## Relocated fresh-process E restore accepted, F save pending

User reported E loaded. Fresh FM14088/GUI11368 actually run from the contained
package. Native load phase7/active0/result1, correct E filename, localepoch2.
All finance/qualifier/card bytes equal authenticated E; full64372-byte plan equals
E except required local process epoch (archive3 -> fresh2). Epoch is local to a
process, NOT monotonically increasing across saved files/new processes. No global
new>archived comparison is appropriate. All787 credits preserved, no repeated
TV/entry credit. Ordinary load begin/end match receiver01911140/thread18700/
generation2/result1; diagnostics no drops. Both29code tables remain5/12.
Evidence current package ACTUAL_RELOCATED_E_LOAD.json and
../UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-103719-970023/ACTUAL_RELOCATED_E_LOAD.json.

Both accepted DB variants were independently hashed against every original
catalog pin: CLASSIC TEST_X49 26files/EXT TEST_X49EXT25files unchanged. StableR23
DLL cd3878e9 matches its original R23_BUILD_RECEIPT; original FM157f and classic
compsd5ae also match. New package DATABASE_SOURCE_PRESERVATION.json and
STABLE_SOURCE_PRESERVATION.json hold these results. No protected source writes.

Pending user action: SaveAs NEW UEFA_LAUNCHER_F.fm, retain E, pause/no load/holiday.
F does not exist at last check. This is the remaining short new-location SAVE
commit test, not another career/season matrix. On completion authenticate F with
new package uefa-deployment.json against capture103719 (same current paused date)
and inspect new relative journals/companion commit. Goal remains ACTIVE; no
public release/merge or newgen hook delivery. Portable copy is PRIVATE user-owned
prepared game assets; user-local original EXE/data paths still selected in Settings.


## 25 November 2026: private three-cup readiness accepted

The relocated monitor committed UEFA_LAUNCHER_F.fm and its V2 companion,
SHA786fbf4652e3e18628f592e0e9d459b443b1c65ac4602cbeaf7e2816ae26153e,
all787 receipts/qualifiers/cards authenticated to capture103719. Full native
checkpoint equals accepted E byte-for-byte; no additional identical-data live
reload cycle was invented. Both DB catalog inventories and R23/original-game
pins remain exact. Actual relocated E restore and save F close the private
relocation gate. Current GUI11368/FM14088 remain open at4September2008.

Eight objective requirements were reviewed against actual source/proof files;
each evidence hash is pinned in PRIVATE_TEST_READINESS_AUDIT_20261125.json.
Concrete acceptance: Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/
ACCEPTANCE_PRIVATE.json. Full current handoff: UEFA_PRIVATE_TEST_READY_20261125.md.
Scope is the requested ready PRIVATE three-cup test package, not public game
redistribution, every possible seed/country/date, untested PA chance branches,
or independent newgen/sponsorship tasks. No publication or merge. The original
X44EXT goal artifact has progressed through approved user-tested successors to
X49EXT; CLASSIC X49 stays separate and protected. Goal completion will now be
recorded for this readiness objective; future broader release work remains separate.


## 25 November: corrected OFF picker policy and new private revision

# Database picker correction - 25 November 2026

The user's latest decision supersedes the24November OFF allow-list:

- Modern UEFA ON: ONLY explicitly compatible EXT databases, retaining full hash,
  manifest, rules and zero-selection guards.
- Modern UEFA OFF: hide modern-only databases; preserve every other entry from
  native FM enumeration. No CLASSIC catalog registration/hash gate is required.

## Implementation and evidence

GameDatabaseCatalog reads schemas1/2. Schema2 adds optional ModernOnlyDirectories
(identity exclusions, NOT compatibility endorsements). OFF combines explicit EXT
catalog identities, this registry and root-level manifests declaring Variant EXT,
UEFA_EXT or RequiresModernUefaModule true. Folder/name suffix is not a heuristic.
Unknown ordinary folders and ordinary names containing EXT remain available.
Old prototypes X40-X43 are explicitly registered as modern-only based on their
preserved UEFA construction reports. No database file or metadata is rewritten.

Native selector locations/ABI/ownership are unchanged. ON generated allow-list
semantics remain strict. OFF compiles the opposite membership decision: matched
modern folder rejected, unmatched or unresolved folder retained. Null native slots
and invalid list layout retain their existing guards. Both policies run before
count/dialog/automatic selection; filtered empty still skips the old unfiltered
preferred rescan. Empty OFF deny-list is valid and retains native choices.
Mode is compiled into read/execute-only code; +0x900 is diagnostic only, not a
mutable policy toggle. Shared monitor/INI schema/29rule meanings unchanged.

Actual current input readback:10 modern-only folders excluded OFF;1 compatible
X49EXT allowed ON. These are input-policy counts, NOT yet observed FM output.
Build935b0cc1706f6d0f3c6fb3af3b947918d085feca8a5baa5bc99085917c7b7b97:
17 catalog assertions,37 whole-module UI/package assertions,19 real OWNED x86
selector/ownership/zero-rescan cases and14 managed save/load checks on787-credit
F all PASS. Native UEFA DLL adf65 unchanged. First catalog fixture incorrectly
expected no exclusion despite its explicit EXT manifest; corrected expectation
and an additional truly empty-root case pass. Failed first output preserved.
No test result is labeled native FM selector acceptance before the user checks it.

## Delivered private revision

J:\FM08dev\Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653\ClassicFilter_20261125_110426

Launch its FmLauncher.exe (new GUI PID5508). It shares the
unchanged runtime folder of its enclosing private package, using relative paths.
Keep that enclosing package intact when moving it. Old accepted launcher and
stableR23 remain preserved. Existing INI/JSON copied unchanged, EN/PL feature
notice updated. No native-module rebuild, DB change, deletion, release or merge.

Current async user test: OFF -> PLAY -> New Game, stop at database/league choice;
ordinary databases should be present and the modern-only prototypes/EXT hidden.
No new career/editor/save/holiday needed. Actual FM selection remains PENDING.
After the reply, inspect current process/selector counts without assuming an
input-policy count already proves its native output. ON can then be checked in
a fresh process if necessary; existing strict ON owned cases still pass.


## 26 November 2026: pinned ASCII autosave name and isolated recovery

RUNTIME failure in X50 FM14112: the first observed save used native narrow
literal `auto save` at0x0125B300. Global save receiver0x01911208 +30 held that
pointer. Original EXE bytes independently confirm ASCII `auto save\0` at that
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


## 26 November 2026: recovered B loaded in real FM; autosave test pending

User loaded UEFA_X50_RECOVERED_B.fm under managed assembly7b572a1f/nativea7b4,
FM5252. Controller authenticated the companion, confirmed native world/date,
restored coefficients and released gameplay. Independent passive capture on
29June2008 matches the authenticated companion EXACTLY for the entire8,163,136
byte Finance2 archive,25,964 byte qualifying image and21,624 byte card ledger.
All504 payments/515 financial events and card-row counts144/144/108 are preserved;
no extra financial credits appeared on load. V2 companion752,443 bytes retains
17,133,134 logical section bytes. This is now REAL recovered-load proof, unlike
the preceding isolated replay. Individual club bank accounts and a new autosave
are separate tests, not proved merely by matching the payment archive.

User has been asked to enable weekly autosaves and holiday only to20July2008,
keeping B as the point of return. Actual ASCII-autosave completion under the
new decoder is still PENDING. No need to repeat a new career, SI or a full year.
Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/autosave-recovery-load-20261126T150409787164Z/
authenticated/RESULT.json and autosave-fix-20261126T145745933422Z/RECOVERED_B_RUNTIME_PASS.json.
The first readback CLI invocation had the wrong argument count and performed no
save/companion operation; the corrected four-argument call passed on the SAME
captured native bytes. Failed evidence remains preserved. Source databases,
original saves and live game memory were not written by these readback tools.


## 26 November 2026: three real weekly saves verified after managed fix

The user enabled weekly saves and continued to20July2008. Under managed7b572a1f,
three saves completed on6,13,20July; journals show durable prepare followed by
same-epoch/world/date native close and physical companion commit. All three
bound .uefa headers, full SHA256 checksums and envelope bytes match their exact
prepared/close journals. Earlier native B bytes were subsequently overwritten
by FM; do not claim fresh independent hashing of those historical native files.
Their exact fingerprints and completed-close witnesses remain retained.

The current B file independently hashes to
ccc1afa2c86785d5559bd487c46e2f06b9a1c0621de0d3a797cba2e1e1fb6088,
222,949,850 bytes. Its authenticated .uefa is753,906 bytes. Passive FM5252
capture matches the latest saved Finance2, qualifying and card images exactly.
Whole8,163,136-byte finance archive also matches the recovered29June baseline:
504 credits/515 financial events, no repeated retained payment. Event watermark
is982 after qualifying matches. Latest weekly save reload is not newly claimed;
the initial recovered B load was separately confirmed earlier.

These weekly saves use the loaded career's wide name UEFA_X50_RECOVERED_B.
They prove real weekly-save regression success, not a fresh runtime occurrence
of the specific ASCII `auto save` literal in a first unnamed career. That exact
failure has actual original trace reproduction and26 owned corrected/negative
checks; keep the scopes distinct. No broader filename-validation bypass.

FM overwrote B during weekly autosaves; the original29June point remains
byte-identical as UEFA_X50_RECOVERED_A.fm (1330affd...). This is user/game save
behaviour, not an agent overwrite. All tools here are read-only toward saves,
databases and live process memory. Further long holiday to1August2010 remains
available for valuation/renewal testing. Those long-term results are not proved
by these three successful weekly saves.

Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/autosave-recovery-load-20261126T151306630200Z/
WEEKLY_SAVES_VERIFIED.json and authenticated/RESULT.json; package journals/loads.


## 26 November 2026: native autosave crash and safe retry

RUNTIME, pinned FM EXE SHA256 157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d: PID5252 crashed during save request20 on 16 November 2008. Read-only preserved exception/context shows C0000005 at FFFFFFFF, return010B6927 from indirect call010B6924 in buffer writer010B68A0. ESI12BA7BF0; [ESI]12BA6C70; callback +14 equals FFFFFFFF. Invalid object/callback is observed; lifetime/corruption cause and attribution remain UNPROVEN. No evidence establishes out-of-memory. Do not bypass this call or save validation.

Request19 backup (9 November 2008) is preserved as Dane/games/UEFA_X50_CRASH_SAFE_A.fm, 254854963 bytes, SHA256 755cc1e912cee6f69a61df5ddd24f4894032b9c820b08c2f60092757895110cb, with portable and hash-bound UEFA companion. Managed checks14 PASS, 792 receipts. This is not a successful new runtime restore or a crash fix.

The first fresh retry PID18556 selected UEFA_X50_RECOVERED_B.fm, which is zero bytes after the native crash. VM_READ of the actual native load path confirms this selection. Managed refusal 'Empty or unstable save file' produced native -215. The intact SAFE_A copy was not attempted. User closed FM; PLAY posted through existing GUI3928 for a new retry loading precisely SAFE_A. No files deleted, source database changes, weakened guards or hotpatch.

Evidence: FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124/native-save-crash-20261126T155206286814Z/{PRESERVED.json,EXCEPTION_STACK_READ.json,FAULT_REG_OBJECTS.json,safe-save-barriers/RESULT.json,LOAD_REFUSAL_215_REVIEW.json}. Earlier ASCII first-unnamed-save fix and wide-name weekly save tests remain separate evidence. Long-term valuation and renewal conclusions remain pending.


### 26 November: SAFE_A fresh runtime restore confirmed

PID16272 restored UEFA_X50_CRASH_SAFE_A.fm at 9 November 2008. Independent authenticated readback: full finance, qualifiers and cards byte-exact, 504+288=792 receipts; coefficient readiness and native/managed restore completed. Original RECOVERED_B (Backup).fm hash remains755cc1e912cee6f69a61df5ddd24f4894032b9c820b08c2f60092757895110cb as a separate recovery source. Short retry through weekly autosaves16/23November pending. This proves restore only, not a fix for native C0000005. Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/autosave-recovery-load-20261126T161359677646Z/authenticated/RESULT.json and RETRY_PLAN.json.


### 26 November: native crash retry16/23November passed

RUNTIME PID16272 reached23November2008. Two weekly saves completed16/23November: native close, matching durable prepared envelope and checksum-bound physical .uefa verified for each. Latest native file SHA c735a44807bab88f2556160ad9ea69e8fa5b2f3c482c3c8fc1fc763225c1f62c,256994963 bytes; independent live readback fully matches finances, qualifiers and cards,792 receipts. Whole captured core unchanged since9November. Original9November backup755cc1e9 remains intact.

No native crash reproduced; do not claim fixed. Fresh process, save request1 rather than20 and a different destination filename distinguish the retry. Root cause of invalid callback remains unknown. Preserve original crash evidence; broader holiday/long-session observation remains needed. Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/autosave-recovery-load-20261126T162950024215Z/{authenticated/RESULT.json,RETRY_RESULT.json}.
