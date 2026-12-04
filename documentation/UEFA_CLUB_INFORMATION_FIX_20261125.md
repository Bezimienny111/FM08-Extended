# Missing club continental participation: 25 November 2026

User interrupted all four secondary analyses after a new career displayed no
continental competition on club Information screens. All secondary agents stopped.
No newgen/sponsor/AI/permit code was installed in the running FM.

## Observed failure

Read-only snapshots of PID20112, original FM08 executable SHA256
157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d,
UEFA module adf65bbdd246f12c60173a4217d32d966a4310a3caca454fbbfd7b2eca0fd864:

- Current date 7 July2007; actual annual plan2007 contains233 initial entrants.
- All233 TEAM current competition pointers at+DC are null.
-96 also have null future pointers;68 future pointers match the current modern
  assignment, while other old future assignments differ. They are not a reliable
  replacement for the modern plan.
- Display publication has both2006/2007 seasons,106 federation rows,467 entrants.
- Qualifying stages exist in all three modern competitions. This is not evidence
  that the missing native pointers are harmless to every other game subsystem.

Evidence: `data/research/UEFA_LAUNCHER_INTEGRATION_20261124/`
`missing-allocation-20261125_111714180027/{RESULT.json,TEAM_ASSIGNMENTS.json,QUAL_METADATA_CAPTURE.json}`;
passive full snapshot `UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-111547-850460`.

## Pinned static boundary and narrow correction

R5 team-information renderer9D2A20 uses widget ID545F6363 (`T_cc`). Its exact
calls9D59DD and9D5A03 invoke779CF0 with properties object inECX/EBP, no stack
arguments, COMP returned inEAX.779CF0 reads property43636F6E (`Ccon`), then resolves
the COMP.77AF10 obtains the corresponding request-local TEAM through770120 and
C1D550. This is a scoped display boundary, not a license to patch a general
TEAM getter or update sporting records from the UI.

New `native/UefaModern/Fm08UefaClubInfo*.c/.h` supplies the current cup from the
frozen allocation and actually resolved lower-cup qualifying fields. Unresolved
forecast tokens never imply a move. An eliminated club retains its last entered
cup as participation; this does not give it another qualifying place. National,
reserve, other-continent and CLASSIC contexts delegate to the original getter.
Invalid/stale modern data refuses the display request rather than inventing a
place or exposing an old CLASSIC assignment. Only two club-information calls
are replaced. No TEAM fields, selection, RNG, fixtures, results, receipts or DB
files are changed by this implementation.

Important lifecycle distinction: internal phase_season may still be2006 during
active2007 qualifiers. The reader therefore requires all three canonical COMP
years to match the qualifying plan, instead of comparing phase_season to it.
Prepared future plans must not be presented as current participation.

## Verification and private package

Owned x86 checks:5457 assertions over the actual233-entrant capture, all19
qualifying rounds on an owned graph, downward routes, source immutability,
nonentrants, wrong country/year, stale epoch/token, CLASSIC delegation and
fastcall transport. This is not native FM UI acceptance.

Native build `UEFA_MODERN_PORT_20261117/native-draw-20261125-113341263` passed;
exact DLL stage83/scope1150 controls passed separately. New module SHA256:
04ac3c2f20c193fef5af59cc186783e975f486da5b0ab22b2d9f0a097b878fa5.
Managed controller935b and financial/companion policies remain unchanged.

Private package:
`J:\FM08dev\Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653\ClubInfo_20261125_113543\FmLauncher.exe`.
It shares unchanged parent runtime assets and has its own new native DLL. Keep
the enclosing package together. INI/JSON copied byte-identically;21 typed input
pins checked, including historical inventory and actual database members.

`UEFA_CLUBINFO_A.fm` independently authenticated against the passive capture:
SHA2565637d018883e1c207bfff21fc248e553a16a9fdbb26695c0d23b2d9336534bed;
V2 companion744999 bytes, full results/cards/qualifiers and504 earlier credits
preserved. Auth evidence `CLUBINFO_A_AUTH_20261125_1138/RESULT.json`.

Pending: user closes FM, fresh launcher starts, load this existing A, inspect
club Information for entrants/nonentrant and a lower-cup participant, then
check save/load without altered fixtures or repeated payouts. No restart or
hotpatch has yet occurred. Existing A and both source DBs remain protected.

## Open integration issue, explicitly not hidden by this display fix

Standard TEAM+DC/+E4 synchronization for non-UI native consumers remains open.
C9C2D0 writes TEAM+DC, C9C2E0 writes byte+E0, C9C2F0 writes+E4/+E8; CA0340
archives these fields and CA1A00 resolves their COMP references. E1C3A0 also has
seeding counters/rule-group side effects and must not be called as a harmless
setter. Correct current/future lifecycle and round-code semantics must be proved
before a separate native-field repair. The present change must not be described
as fixing AI expectations, player valuation or every use of continental status.


## 25 November2026: Juventus allocation exposed a separate summer-entry error

ACTUAL FM1124 loaded CLUBINFO_A under native04ac3c2f successfully. The two club
Information hooks handled6 requests/6 modern projections/0 refusals; Juventus
was shown inCL because BOTH the2006 and2007 frozen plans really assign itCL.
This is not a wrong text label. The2007 Italian domestic source is enum2,
FrozenReputationFallback, whereas the reviewed initial2007 dataset has Juventus
sixth and eligible forEL. The displayed cup correctly exposed a sporting-source
error that remained hidden while TEAM+DC was empty.

Observed native chosen-entry object01B1EE1C has day180/year2007 (30June), visible
date7July2007. Fresh-mode selection used day181 (July1), so it selected2006,
simulated a whole previous UEFA year, and ran annual2007 selection from reputation
before the user began holiday.504 prior receipts in A are preserved, not removed.

STATIC pinned157f: E1A680 calls D637C0(7,5); D637C0 uses common1999 to set the
European group's update day157 (7June in native2007). New fresh-only correction
uses this native boundary instead of July1. June24/June30 keep reviewed2007;
January/February remain2006. Existing frozen careers are NOT reclassified.
NativeAnnualBoundaryChecks adds June7/June24/June30 and retains June6/early-date,
wrong year, dirty world and idempotency guards. Earlier June30=previous-season
assertion was an incorrect expectation, now explicitly superseded.

Evidence: juventus-assignment-20261125_114700047300/{RESULT.json,
CAUSE_AND_CORRECTION.json,00E1A680.asm,00D637C0.asm}. New full native build
native-draw-20261125-115010662 PASS; exactstage83/scope1150 PASS.
Module76e1bc4a53a26a7c161c8f25d2e8972de6673298d0d17600f45a5777805af513;
controller935b unchanged. Full finance, draw and companion policies unchanged.

User closed FM1124. Own GUI12440 closed gracefully. New sibling
Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/SummerStart_20261125_115211
GUI7512 opened; no automatic FM start.21input pins/protected EXT members checked.
User NEXT: NEW TEST_X49EXT with same leagues/summer entry, pause without save or
holiday. Read actual selected year, reviewed initial country source, JuventusEL,
full Italian allocations, three qualifier plans and absence of the spurious
previous-season credits. No runtime acceptance of this correction yet.

This supersedes the earlier readiness implication that tested June24 startup
proved the intended initial cohort. The earlier tests proved execution and
self-consistent persistence, not the correct current-season domestic source.
The private package remains under testing; frozen source databases are unchanged.


## 25 November 2026: first summer allocation was not published before manager creation

RUNTIME READ-ONLY on original EXE157f484b, native76e1bc4a, FM20368:
30June2007 remained unchanged after manager confirmation. The annual boundary
had generation0; no qualifying plan or summary payload existed. Club-view
counters41requests/41refusals establish that the SAME shared Information
renderer is used on the manager club picker. The earlier suggestion of a
separate picker renderer was incorrect; no extra UI hook is needed.
Evidence: summer-manager-ready-*/RESULT.json and
summer-seed-timing-20261125_120106054820/RESULT.json in
UEFA_LAUNCHER_INTEGRATION_20261124. All reads were bounded, with zero remote
calls/writes. The rollover marker points to the canonical seed at epoch1;
initial_pump epoch/year both0. Native coefficient rotation has advanced its
next date to2008; the separate sort/access-update date remains30June2007.

STATIC original157f: E25F30 calls E20E20(0) on15June atE2610E, then E23440
atE26115 and E1D950 atE2611C. The later sort/access branch calls qsort
E261B8 and E1C4F0(0) atE261C4 on its separately scheduled30June date. Waiting
only for that second branch leaves earlier summer startup screens uninitialized.
Preserved ASM: UEFA_MODERN_PORT_20261117/annual-seeding-static-20261118-200744992624/00E25F30.asm.

SOURCE/OWNED correction d3886316a3684b42b9c86c4cc811338f1032c368a72653b93ae923746985fbbf:
the existing E23440 wrapper resumes ONLY the unpublished fresh2007 owner,
after the exact canonical preloaded rotation marker/epoch and all untouched
annual-state guards match. Native qsort/comparator sorts a PRIVATE shadow
of53 pointer slots; permutation/order and unchanged cached coefficients are
checked before committing the order. No second history rotation occurs.
The existing initial owner then publishes one reviewed allocation and runs
all three selectors. The stock quota repick is skipped only after ownership
is established. Ordinary loads, existing frozen seasons, classic mode, foreign
seeds and January2006 ownership retain their previous paths. No new patch sites,
companion schema, managed code, database records or financial policy changed.

Full native build native-draw-20261125-120429528 PASS. Owned coefficient
rollover/machine/sort392 checks PASS, including invalid callback permutations
and no partial commit. Exact native stage83/scope1150 checks PASS under
UEFA_MODERN_FINANCE_20261120/stage-dispatch-owned-20261125-1205322127849.
These are NOT runtime acceptance of the corrected fresh career.

NEW private package READY, not opened:
J:/FM08dev/Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/InitialPublication_20261125_120724/FmLauncher.exe
Managed controller935b unchanged. Typed input pins and25 protected EXT database
members verified. The database inventory evidence is the explicitly bound
historical DATABASE_INPUT.json, not a nonexistent file inside the database folder.
READY_INITIAL_PUBLICATION.json records verification. The incomplete first
packaging attempt is preserved; no files were deleted.

Current user request: close existing FM without saving, then graceful restart
of our GUI and NEW same-summer TEST_X49EXT career. No editor or long holiday
required. Earlier optional1July diagnostic is superseded by the prepared trial.
Expected acceptance: annual2007 initial domestic source, JuventusEL and all
Italian places correct BEFORE first continue; all three qualifying plans
created, no fictitious prior-season simulation/payments. Existing CLUBINFO_A
remains protected and is not rewritten as a corrected cohort. If the early
publish fails, retain the actual error and do not label it a display-only issue.
Four secondary analyses remain stopped at the user's request.


## Corrected initial-publication GUI opened after confirmed FM close

User confirmed FM closed. Neither fm.exe nor the previous FmLauncher remained.
Prepared InitialPublication_20261125_120724 opened as GUI11484, native d3886316,
managed935b unchanged.19typed runtime pins and25protected EXT database members
verified immediately before launch. INI/JSON match the closed previous GUI; no
configuration migration or overwrite required. No FM process automatically
started. GUI_START.json records the launch. USER NEXT: PLAY, NEW same-summer
TEST_X49EXT career (Italy, small database, previous chosen30June2007 start),
finish manager creation, pause without save/holiday. Read real initial2007
allocation and JuventusEL before claiming runtime acceptance.


## EPS transition failure: corrected publication boundary (25 November 2026)

ACTUAL FM7200/native d388 failed fresh career creation. The existing935b
controller rejected "Preloaded first2007 EPS requires the native pre-rollover
bootstrap window". Bounded read-only evidence RESULT.json/annual.bin/seed.bin
and annual-input-read-20261125-123419528278/SNAPSHOT.json are preserved in
UEFA_LAUNCHER_INTEGRATION_20261124/eps-transition-failure-20261125_123058679983.
Observed date15June2007; next rollover STILL15June2007; history already shifted.
The E23440 publication point introduced by d388 was BETWEEN history mutation
and the caller's next-date assignment. Prior source/owned checks did not cover
this intermediate native deadline. This supersedes d388 readiness as a working
initialization fix; the managed rejection was correct, not a reason to weaken EPS.

SOURCE correction56a9360fdf8bf7251208a1665188a1050243793a8db4e2f9c5aded4638b70e96:
restore the original E23440 wrapper path; add one exact guarded seven-byte
continuation atE26157 AFTER native402740 date assignment atE2614C and hour copy
atE26154. Save flags/GPRs, pass ESI to the fresh-initial observer, restore state,
replay original MOV DX,[01B1EE14], resumeE2615E. The observer additionally requires
canonical seed, verified preloaded marker/epoch, empty untouched initial2007
owner, actual15June2007 and actual NEXT deadline year2008. Other initial selectors
continue deferring while deadline is still2007. Sort the checked53 pointer shadow
then run the SAME first owner. No synthetic runtime dates, second history rotation,
new sporting policy, managed EPS change or companion format change.
Patch inventory56 (previous55); scratch code768..793 lies within existing4096
owned page. Installation still verifies pinned EXE and ALL exact original bytes.
POST_DATE_SITE.json records original157f bytes668b1514eeb101 and resumeE2615E.

Full native build native-draw-20261125-123401007 PASS; coefficient/machine/sort413
owned checks include ESI, stack, flags/DF, every GPR and native DX load, invalid
prefix/buffer refusal. Exact stage83/scope1150 PASS, evidence
UEFA_MODERN_FINANCE_20261120/stage-dispatch-owned-20261125-1237181273568.
EpsDateWindowCheck.cs executes the UNCHANGED935b managed snapshot/EPS reader:
actual transitional snapshot refuses, OFFLINE next-date-only replay produces
53 exact observed slot4 FLOAT receipts, wrong-year deadline still refuses.
OWNED_NEXT_DATE_ONLY_NOT_RUNTIME.json is explicitly synthetic, never a live edit.
These results do NOT prove runtime acceptance of new native initialization.

NEW private package READY, NOT OPENED:
J:/FM08dev/Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/InitialDateReady_20261125_123811/FmLauncher.exe
Module56a9360f, same935b managed controller.19 typed runtime pins and25 protected
EXT members checked. Source database, frozen saves and earlier failed packages
preserved. Live FM7200/GUI11484 left untouched. User asked to close failed FM
without saving; after confirmation gracefully restart only own GUI, then NEW
same-summer TEST_X49EXT career, no editor. Acceptance remains reviewed initial2007
source, JuventusEL and three qualifying plans BEFORE first continue/holiday.
Four secondary analyses remain stopped by the user's priority instruction.


## Post-native-date trial GUI opened

User confirmed failed FM closed. No fm.exe or old FmLauncher remained.
InitialDateReady_20261125_123811 opened as GUI9272, native56a9360f, same935b
controller.19typed runtime pins and25protected EXT members verified immediately
before launch. INI/JSON match the closed previous GUI byte-for-byte. No FM
automatic start. GUI_START.json records the launch and redirected logs.
USER NEXT: PLAY, NEW TEST_X49EXT same Italy/small/summer start; finish manager
creation and pause without save/holiday. Do not claim EPS/fresh-cohort runtime
acceptance until the actual new career is read. Databases/saves unchanged.


## Fresh summer runtime passed; disk-full interrupted its first save

ACTUAL original157f / native56a9360f / GUI9272 / FM9932,30June2007:
initial allocation published after BOTH preloaded-history rotation and native
next-date update. Zero EPS/controller errors during creation. All53 federations
use reviewed FrozenInitialSource enum3;234 unique initial entrants match the
complete native graph/summary. Italy: Inter1135/Napoli1150/Roma1100/Como1123 ->CL;
Milan1099/Juventus1139 ->EL; Atalanta1106 ->Conference. Exact4/2/1 verified.
Finance archive empty, with no fictitious2006 season/payments. Club Information
counters87requests/58modern/29nonparticipants/ZERO refusals. Actual user visual
label confirmation was requested but is not separately recorded yet.
Evidence: UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-125806-247763/
INITIAL_COHORT_REVIEW.json and full passive raw buffers. Zero remote calls/writes.

The subsequent SaveAs UEFA_CLUBINFO_B.fm FAILED native finalization while J:
had0free bytes. Journal shows snapshot acknowledged request1/event5, then
"Incomplete or cancelled native finalization". The32,342,016-byte B is NOT an
authenticated save; preserve it without overwriting/loading. No .uefa success
claim. The attempted documentation append also failed at ENOSPC; original
canonical ENGINE_MAP/mirror remained byte-identical with their prior tail.
New evidence and state were secured at
E:/FMKopie/FM08dev_session_checkpoint_20261125_130156 before further work.

USER has now freed space: approximately43GiB available. All19typed current
runtime pins and required absolute proof/build paths remain present/verified.
Four old import directories were moved BY USER to E:/FMKopie/research with
identical directory names; verified location map: FmLauncher\data\research\UEFA_LAUNCHER_INTEGRATION_20261124\ARCHIVE_PATH_MAP_20261125_131509.json.
This checks location existence, not a full pre/post move byte comparison. Use
that map for old documentation references; never edit frozen exports to hide moves.
No agent file/folder deletion or move occurred.

SOURCE existing SaveMonitor: Fail sets sticky Problem and rejects observations
unless CanRetryCompletedSave; HandleSaveRequest rejects Problem and CanBeginLoad
is false. RetryCompletedSave is ONLY for a completed native save awaiting the
companion, which B is not. Therefore simply retrying SaveAs in this live session
would fail again. Do not reset remote state or weaken lifecycle checks.
No new code/build needed. User asked to close FM without another save; restart
same56a9360f/935b package and create a NEW same-summer TEST_X49EXT career, then
SaveAs NEW UEFA_CLUBINFO_C.fm after initial readback. No editor/long holiday.
Pending: fresh save/companion authentication, one reload, subsequent season test.
Four secondary analyses remain paused during this priority fix verification.
Space recovery report: FmLauncher\data\research\UEFA_LAUNCHER_INTEGRATION_20261124\space-recovery-20261125_131509\RESULT.json.


## Same-version restart after disk space restored

User closed BOTH FM and launcher. No remaining processes before restart.
Same InitialDateReady_20261125_123811 GUI reopened as PID8720, native56a9360f,
managed935b; no rebuild, patches or settings changes.19runtime pins checked;
J has46,092,926,976free bytes, and SaveAs UEFA_CLUBINFO_C.fm is unused.
New timestamped GUI_RESTART_20261125_131618_5934.json preserves prior start record.
No FM auto-start. User NEXT combined short test: PLAY, NEW same-summer X49EXT
Italy/small career, confirm Juventus InformationEL, then SaveAs NEW C and pause
without reload/holiday. Same binary already passed initial234/all53 runtime
checks; combining creation/visual confirmation/save avoids another user roundtrip.
If creation/UI/save fails, leave FM open. Do not load failed B or old A.
Root then reads live state and authenticates C with matching .uefa before reload.


## Early SuperCup source request can precede canonical cup adoption

ACTUAL FM14632 / native56a9360f / GUI8720 held at SuperCup reason-141 during
new career creation. Not a slow advancing simulation: failure() intentionally
waits after source refusal. Native datepacked131465428 (construction2006 clock),
chosen entry30June2007. Runtime setup/config/world2 ready, phase_season0,
entry/result/completion/event counters0, initial_qualifying1, no annual graph or
proposal, annual generation0. No seeding-initialized message before this hold.
Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/startup-supercup-held-20261125_132046140335/
RESULT.json, raw buffers and UNBOUND_FACTORY_OBJECTS.json.

The canonical database objects CL/EL/CF all exist at year2007. Stored setup
factory objects are transient: their observed UID/year sequence is EL2007,
CF2007, Intertoto2007, foreign102418/year2008, not the expectedCL/EL/Intertoto/CF.
Do NOT infer corruption of those canonical records. Native game initialization
can replace/reuse the constructor objects; initial owner adopts canonical ones
only after EUR_SEEDING is ready. current_phase_season() cannot derive a common
year from these old references, so export_full correctly refuses and SuperCup
prepare incorrectly treated that unready source as invalid (-141).

SOURCE correction a7b4d790f988f4ea82e5bed41f667c41d4f3427ea895c429ccd643997ea38b50:
fm08_uefa_runtime_initial_source_pending checks only the exact untouched fresh
state under the existing runtime lock: modern configured/ready epoch, selected
initial mode, no load/restored state, no published season/graph/proposal/plans,
no errors/entries/results/completions/retired events/cards/brackets. It does NOT
dereference the transient factory handles. SuperCup.prepare returns WAIT0 before
attempting full-export in that narrow window, only with all save-load control
active/generation counters0. Original early native build remains intact; the
existing post-initial-plan synchronization supplies the reviewed participants.
Loaded, dirty, existing-plan and actual binding conflicts retain strict checks.
No new patch site/schema/payment/source data/managed change. EPS E26157 timing
and prior accepted initial53/234/JuventusEL logic are unchanged.

Full build native-draw-20261125-132710231 PASS. New isolated pristine initial
mode529 and legacy initial526 owned checks PASS, covering unpublished sources,
unset/replaced constructor references, no fabricated Full year and loaded-world
exclusion. These also execute the existing complete qualification/restore flow.
An earlier owned fixture failed because a pre-setup negative collector probe
had already dirtied its counters; it was separated into explicit initial-bootstrap
mode. A later first run lacked3 documented legacy fixture files; the complete
fixture run is recorded separately and the failed outputs remain preserved.
Exact new DLL stage83/scope1150 PASS:
UEFA_MODERN_FINANCE_20261120/stage-dispatch-owned-20261125-1328328936101.
These are owned checks, NOT corrected runtime acceptance.

Automatic review initially rejected the build because the no-delete script
review was not visible. The complete build_draw.ps1 and prepare_native_draw_cases.py
were read; no cleanup/deletion/move, new timestamped outputs only; owned sources
were scanned for destructive calls. The SAME reviewed build was then allowed.
No workaround, new deletion permission, or unresolved approval block.

NEW package READY, NOT OPENED:
J:/FM08dev/Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/SuperCupBootstrap_20261125_132924/FmLauncher.exe
Nativea7b4d790, unchanged managed935b;19typed pins/protected25EXT members verified.
Free disk remains above42GiB. User requested to close both fm.exe14632 and its
small native child19932; parent/creation metadata preserved, no agent termination.
Child origin beyond observed parent14632 is NOT established; do not guess another
launcher launch. Current GUI8720 stays until confirmed closure. Next: own GUI
restart into new package, NEW same-summer X49EXT career, JuventusEL, NEW C save.
No editor. Failed disk-full B stays preserved, not overwritten or loaded.
Four secondary analyses remain paused while this priority initialization/save
regression is being checked. Full correction status: CORRECTION_READY.json.


## SuperCup bootstrap correction GUI opened

User confirmed both FM processes closed; no FM or old GUI remained. New
SuperCupBootstrap_20261125_132924 opened as GUI6176, nativea7b4d790 and unchanged
managed935b.19typed runtime pins and25protected EXT members checked; current
INI/JSON match closed prior GUI, no migration. No automatic FM start.
GUI_START.json preserves launch evidence. SaveAs UEFA_CLUBINFO_C.fm is unused.
USER NEXT combined test: PLAY, NEW same-summer TEST_X49EXT Italy/small career,
finish manager, confirm Juventus InformationEL, SaveAs NEW C and pause without
reload/holiday. Read fresh ownership/SuperCup and authenticate C before restore.
Actual a7b4 runtime acceptance remains PENDING; failed B is preserved/unusable.


## Actual fresh summer career and save C authenticated - 25 November 2026

RUNTIME PASS for native a7b4d790 (build native-draw-20261125-132710231),
unchanged managed controller 935b0cc1, pinned original EXE 157f484b.
Fresh TEST_X49EXT career reached 30 June 2007. Saved initial season is2007;
all53 federation inputs are reviewed frozen initial sources (Source enum3),
234 entrants are unique. Italy is4CL/2EL/1Conference: Inter/Napoli/Roma/Como
in CL, Milan/Juventus in EL, Atalanta in Conference. Native SuperCup1301397
has one two-team stage with603 and868; binding-failure counter is0.
This confirms fresh bootstrap/source publication and saved allocation, not
completion of the subsequent season or visual acceptance of every consumer.

UEFA_CLUBINFO_C.fm:90897575 bytes, SHA256
 e624e70031076aaedbd989fdcf865c583bdf5d77e551988e7e10ebb36f2a6ff9.
Matched .uefa:13970123 bytes, valid envelopeV1 (below compression threshold).
The actual compiled store/domain/world validators accepted the file pair;
qualifiers/cards/financial archive exactly match passive live capture.
Season2007, epoch1, watermark5, zero financial years: no spurious previous
season or prior payments. Read-only evidence, no remote writes or calls.
Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/CLUBINFO_C_AUTH_20261125_1342/
RESULT.json and COHORT_AND_SUPERCUP_REVIEW.json; passive capture:
UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-133936-804182.

NEXT PENDING: user reloads C in the same process and opens Juventus Information;
verify exact restored state and Juventus EL before any holiday. FM1012/GUI6176
were last observed in SuperCupBootstrap_20261125_132924. Earlier A remains a
wrong-cohort frozen save; disk-full failed B remains preserved and unusable.
Four secondary analyses remain paused for this priority correction.


## C reload accepted in FM - 25 November 2026

User confirmed C reloaded and Juventus Information shows Europa League.
Passive capture annual-progress-retry-20261125-135951-813724 confirms load
phase7/inactive/success, runtime last_error0, date30June2007. Qualifying25964B,
cards21624B and full financial archive8163136B are byte-identical to authenticated
C; zero financial years remain, no extra payments. The money-source scratch is
cleared after loading and is not an authoritative full-state comparison.
Native/managed journal explicitly records authenticated world/date, restored
coefficient cache and gameplay release. No remote calls/writes or game changes.
Evidence: CLUBINFO_C_AUTH_20261125_1342/C_RELOAD_REVIEW.json.
Next user test: preserve C, holiday to4September2007, pause without saving;
inspect completed qualifiers, three league-phase fields and earned payments.


## Summer C holiday reached 4 September 2007 - runtime PASS

Nativea7b4/FM1012 completed all19 qualification nodes:210 native decided ties,
all winner/loser routes, original C direct entrants and previously drawn pairs
retained. Native statistic rows match exact participant unions. Three earned
phase fields each36,108globally unique; Juventus is in EL, not CL/Conference.
The captured396-pair phase plan has144CL/144EL/108Conference fixtures and exact
8/8/6games plus4/4/3home per club; resident calendar not independently scanned.
Modern archive has289returned credits:108participation at configured official
rates and181qualification; all due frozen qualification rows paid, no TV paid.
Frozen TV pools sum exactly853m/198m/57mEUR. No runtime error. Credit receipts
are not independent per-club bank balance delta evidence.
Evidence: UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-140834-559657/REVIEW.json
and qualifier-read-20261125-140932-555032/RESULT.json. Passive reads only.
Next: user SaveAs NEW UEFA_CLUBINFO_D.fm and pause; authenticate actual save
before controlled reload. Preserve C. New cohort season rollover still untested.


## Actual CLUBINFO_D save authenticated - 25 November 2026

UEFA_CLUBINFO_D.fm,120020749B, SHA256
 af8dfee3a7c5d5d4b0644f036c9efef4298ea0fbc003a72f7de10b1a8711f278.
Matched companion14303704B, validV1; actual unchanged compiled935b store,
domain and native-world validators PASS. Exact live finance/qualifiers/cards;
108unique league-phase slots and Juventus in EL retained. All289returned
credits unchanged from reviewed4September capture. Epoch2/watermark338.
This verifies the actual saved pair, NOT yet its reload in FM. Two completed
native save requests were journaled; authenticated the current D hash above.
No bank delta claim, no runtime mutation. Evidence:
UEFA_LAUNCHER_INTEGRATION_20261124/CLUBINFO_D_AUTH_20261125_141420/RESULT.json.
Next user action: load D in same process, remain paused without save/holiday;
verify restored fields/finances before advancing the season. Preserve C.


## CLUBINFO_D actual reload PASS - 25 November 2026

User loaded D; passive capture annual-progress-retry-20261125-142006-006571
confirms date4September2007, completed inactive loadgeneration3, gameplay released,
runtime last_error0. All financial8163136B, qualifier25964B and card21624B data
are byte-identical to authenticated D. All289returned credits and frozen TV
quotes retained; TV remains unpaid. No calls/writes to FM. Evidence:
UEFA_LAUNCHER_INTEGRATION_20261124/CLUBINFO_D_AUTH_20261125_141420/D_RELOAD_REVIEW.json.
Next user test: preserve D, holiday to26May2008, pause without saving; inspect
completed UEFA season, final awards/TV and finished domestic table before rollover.
Four secondary topics remain paused until priority sporting regression resolved.


## Summer cohort reached 26 May 2008 - runtime season review PASS

Actual a7b4/FM1012 date26May2008, last_error0, completed-stage masks63/63/63.
All69native knockout winners match owned brackets (23each). CL final winner1135,
runner915; EL winner1139Juventus, runner1099Milan; Conference winner1800400003,
runner1885. All108native league rows completed8/8/6games;396card fixtures retained.
A rooted current/history calendar scan found all396phase fixtures exactly,
no missing/duplicate/foreign fixtures, without implicit calendar loading.
All19qualification node results remain byte-identical to authenticated D.

Finance2 now has505returned credits: previous289unchanged,108new rank awards
and108TV receipts. TV quotes/amounts frozen in D are unchanged and now all paid;
pools exactly853m/198m/57mEUR. Rank awards match native final order, configured
rates and draw redistribution. This does not independently reconstruct every
match-to-table tiebreak nor assert full XML premium coverage from Finance2.
Controller log confirms native trophy histories and retention of completed
SerieA COMP32 season2007/20clubs. Passive table read independently matched20
unique clubs and qualification keys0..19; top4Inter/Milan/Roma/Juventus.

Evidence: UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-145238-212382/SEASON_REVIEW.json;
annual-calendar-hold-20261125-145338-264833/RESULT.json.
No remote calls/writes or game/save changes. Next pending: user SaveAs NEW
UEFA_CLUBINFO_E.fm, pause; authenticate, reload and then test2008/09 rollover.
Preserve D. Four secondary analyses still paused for this priority regression.


## Actual CLUBINFO_E authenticated after finals - 25 November 2026

UEFA_CLUBINFO_E.fm205557068B, SHA256
19fb80dfab04a089bfabe4127e2eaa98d80d3064f5fe9b9dbc8d9549aaaa852b.
Matched .uefa14486317B validV1, actual compiled935b store/domain/world validation
PASS. All505 financial receipts, qualifiers and cards match live capture exactly.
All2964native knockout bytes match reviewed69winner/final readback. Saved seeding
contains6completed domestic tables; SerieA COMP32 season2007 has20rows exactly
matching independently read final qualification order. Epoch4/watermark971.
Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/CLUBINFO_E_AUTH_20261125_150439/
RESULT.json and TABLE_AND_FINALS_REVIEW.json. Next pending: user reloads E,
pauses without save/holiday; then verify no repeat TV and test annual rollover.
No game/source/save changes, no remote calls or writes. Preserve D.


## CLUBINFO_E actual reload PASS - 25 November 2026

Actual same-process E reload completed on26May2008, loadgeneration4 released,
no runtime error. Finance/qualifiers/cards byte-identical to authenticated E:
505returned receipts retained,108TV receipts unchanged, no repeated payment.
All2964native knockout bytes match saved E; completed native SerieA20rows match
the saved domestic archive exactly. Evidence: CLUBINFO_E_AUTH_20261125_150439/
E_RELOAD_REVIEW.json and annual-progress-retry-20261125-152004-034429.
Next user action: preserve E; holiday to4July2008, pause without saving. Verify
new allocation from finished tables/cup winners/titleholders and old505receipts.
Four secondary analyses remain paused. No game mutation or new build.


## Summer career annual rollover to 4 July 2008 PASS

Actual a7b4/FM1012 reached4July2008 without runtime error. New qualifier book
is season2008, initial nodes0/4/7/12 drawn (mask4241); annual plan acknowledged.
All505prior financial receipts and full8163136B archive are byte-identical to
saved E. Display publication has frozen seasons2007 and2008,53federations.
Domestic sources:7CompletedCareer,46approved FrozenReputationFallback; do not
present fallback tables as observed career results. Native observer reported
Nonunique completed domestic ranking during reset, but frozen Italy source is
proven CompletedCareer and saved order is preserved; no global fallback claim.

Italy nation776: domestic cup winner1099Milan, actual final order reused exactly.
CL1135Inter/1099Milan/1100Roma/1139Juventus/1150Napoli; EL1129/1123;
Conference1111. Italy EPS is previous-season rank1, five-year access rank3,
previous-season coefficient26535milli: extra fifthCL. InterCLholder and Juventus
ELholder overlap domesticCL seats (ViaDomestic1), no duplicate entrants.
Native SuperCup2008 seats are exactly Inter1135 and Juventus1139.
Evidence: UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261125-153510-617589/
ROLLOVER_REVIEW.json and summary-display.bin. Passive reads, no remote calls/writes.
Next user combined test: SaveAs NEW UEFA_CLUBINFO_F.fm, preserve E, then holiday
4September2008 and pause without another save. Authenticate F against this
July checkpoint and inspect completed2008qualifiers after the holiday.


## 25 November 2026: completed non-UEFA table blocked G reload

Actual reopened GUI2132/FM14144, original EXE157f484b, nativea7b4d790,
managed935b0cc1. Native load path is UEFA_CLUBINFO_G.fm,20July2010.
Envelope/world/date authentication succeeded; matched-load coefficient restoration
then failed with "Unproven completed full domestic table" and native hold-227.
Passive evidence found one completed kind0 table, COMP102421/season2009/20rows,
NATION1649 outside the53ranked UEFA associations. The collector exported it as a
European completed table; the strict decoder correctly rejected the missing UEFA
association identity. This is a collector scope bug, not proof of save corruption.
Raw evidence: UEFA_LAUNCHER_INTEGRATION_20261124/LOAD_DOMESTIC_FAILURE_20261125_222914/.

Correction only in UefaAnnualNativeInputReader.Capture: read the actual existing
53-association seeder first, scope completed-table extraction to those canonical
NATION pointers before touching foreign COMP_STATS, and report excluded UIDs.
All COMP/TEAM/CLUB inventories, native roles, rankings and retained histories stay
identical. European completion, canonical owner/pointer/rows checks remain strict;
UefaAnnualInputSnapshot decoder was not weakened. Native COMP fields remain
+D8season,+E4completed,+E9kind,+E0stats; no new address discovery, ABI or save schema.
No club, database, salary, sporting-plan, native patch or payout policy change.

Unchanged source baseline rebuilt exactly935b0cc1. New managed SHA256:
7c88528384f7b93c33a7301617a34adfa015896287a97e9975371f0459c99e4a.
Actual passive comparison20checks PASS: old reader/decoder reproduces rejection,
fixed reader/decoder accepts same held world without reading the foreign table;
inventories/histories unchanged. Detached owned European table remains accepted;
wrong pointer, missing completion and duplicate teams still refuse. One initial
test fixture expected identical foreign TableStatus despite intentionally omitted
foreign table reads; corrected that expectation only, retained failed evidence.
Existing managed save/load barrier14checks PASS with actual G companion1511credits.
These are collector/decoder and owned barrier proofs, NOT a complete corrected FM
reload or future2011holiday acceptance. Evidence: domestic-scope-fix-20261125_223129/
checks2/actual/RESULT.json and save-load-checks/run.stdout.log.

New private package DomesticScope_20261125_223650 prepared under the existing
portable parent. Nativea7b4 unchanged;16typed runtime pins and25EXTdatabase members
verified. Existing INI/JSON copied byte-identically; no schema change. Proof/helper
hashes updated in NEW manifests; previous package retained. Full live load PENDING.
User close requested for FM14144 without saving; then gracefully close only own
old GUI, recheck current settings, open new GUI and load existing G. No fresh
career/editor or repetition of earlier seasons required. Do not reset the held
live process or hotpatch it. Long-holiday target4September2011 remains unproven.
