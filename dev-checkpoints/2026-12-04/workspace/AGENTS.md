## 3D R3 and Git source backup in progress - 4 December 2026

User requested visible bench facing, warming substitutes, medical team, and actual animation capture/review. Current R3 standalone viewer is under FM08-Database-Workbench/runs/viewer-sideline-20261204-a/MatchViewer, PID5928 against existingFM9548. Edge window1903200/PID17840 title FM08 3D R3 authenticated to port12222; R2 window592902 normally closed and previous owned companion13452 stopped after exact path validation. Old launcher package/button remains unchanged. No native engine writes/calls or FM restart.

Actual R2 capture: live-baseline samples.json plus separate viewer/fm AVI and80sampled packets/243native-tick span26712..26955,16PNG snapshots. Visible-screen recording can include window overlap; real sample elapsed timestamps are retained (AVI8fps is an encoding rate, not a measured capture FPS). Motion analysis has1445moving-actor observations; native facing vs travel median difference60.66degrees. This supports separating forward gait heading from retained native facing; it does not prove all players should always face travel or ball. Current presentation aligns off-ball run with measured displacement, idle with ball, and uses bounded neck/upper-body look toward ball. Holders/GK/contacts retain their contextual direction. Existing distance-driven gait and special-action paths retained; no full foot-plant IK claimed.

Flags now attach to weighted right-hand skin centroid via right_elbow bone, update after posed world matrices, rotate with movement heading and tilt at low hand heights to keep tip above ground. Assistants use travel heading when running and bounded neck look into play, avoiding sideways forward-run animation. No native offside flag signal is invented.

Unused state8 reserves are divided between up to3per-side visual warmups and remaining seated figures; no duplicate identity and no admission of unknown off-pitch states. Warmup paths are deterministic outside the touchline and driven by native animation ticks (pause/rewind stable); low-poly merged dynamic mesh adds one draw without six extra skeletons. Medical staff2, empty stretcher and first-aid bag are cached pitch geometry. Warming and medical placement are PRESENTATION ONLY; no validated native warmup instruction, staff position or injury dispatch exists. Bench geometry already faced inward +X; added noses/eyes and individual backs to make front/back readable rather than flip a correct direction.

CHECKS.json PASS for prior geometry/net/real-goal fixture, gait/slide/cycle/hold cases plus reserve conservation/substitution, camera-cache retention, deterministic warmup bounds, actual posed player-root forward matching synthetic+X travel, hand==flag grip and nonnegative tip, medical counts and no labels; zero page/WebGL errors.132draws/956466triangles. Headless VIEWER.png inspected. Live R3 frames are available, but visual naturalness acceptance remains pending; do not call this fully natural animation or a completed release. Browser REA scenario request was rejected for mismatched schema before execution; actual capture used existing local read-only HTTP plus Windows screen capture, no REA success claim.

Git backup explicitly authorized by user: new launcher branch backup/2026-12-04-uefa-3d-workbench and database-tools branch backup/2026-12-04-source-checkpoint created, commits/push still pending at this checkpoint. Include source/docs/tests and selected ignored/outside-Git viewer/Workbench/acceptedColdStart source in a dated source snapshot; exclude game executables, databases, saves, raw video/browser profiles and build outputs. Do not equate root native source with accepted ColdStart variant.

Fresh independent reference clone reference/OpenFM2007_20261204 downloaded from https://github.com/paokkerkir/OpenFM2007.git, HEAD12485a13e56f84581673240e1706921603855fa7 (upstream commit23November2026), shallow default-master snapshot obtained4December. Both earlier reference copies remain untouched, including older copy's pre-existing staged deletions. No upstream code merged into our runtime.

## 3D R2: seated reserves and distance-driven gait - 4 December 2026

User requested bench figures without names and more natural movement/speed-dependent running/slides. New standalone viewer: FM08-Database-Workbench/runs/viewer-bench-gait-20261204-a/MatchViewer, derived from prior surroundings viewer; immutable ColdStart launcher package/native/helper/game/database/saves unchanged. Shared source match_webgl.js/match_skeletal.js/replay_3d.html updated with scoped before-images and final CHANGES.json. No release/main merge/new goal.

Bench figures use ONLY verified unused-reserve lineup state8, never all non-on-pitch states (3/5 remain unmapped here). Source frame data/identities/labels unchanged. Static seated low-detail figures share team colours, no names/labels/extra skeletons; one cached geometry draw for all benches, rebuilt only on dimensions/counts/colours and disposed on rebuild. Base benches now12 seats with extra rows when needed; low backs/open frames make seated figures visible. Substitution state8->1 removes the bench figure; unknown off-pitch states are excluded. This is placement of reserve visuals, not native seating coordinates or a model of dismissed/substituted players.

Root cause of skating: old gait advanced at tick/30 regardless displacement. Library movement clips also represent a single alternating step (0.24s) with unequal endpoint knee poses. New walking/running clips add a reflected left/right step, closed quaternion seams and continuous distance-driven gait phase using root XY stride from the asset and existing10native-units/model-unit scale. Smoothed speed mixes idle/walk/run with shortest-angle facing smoothing. Clock-based special poses use existing320match-ticks/minute; do not claim new SI calibration. Native action900 drives non-looping slide idle/walk/sprint clips, lowered root height and short recovery blending; it is a visual action signal, not proof of executed contact/success/foul or recovered native bones. Existing pass/header/cross/GK/contact/held-ball and net guards retained. Full planted-foot IK/turn/acceleration motion library is not implemented.

CHECKS.json PASS: prior eight geometry/net cases and real42-frame goal capture retained; real1391-frame offline contact/keeper/broadcast regression also PASS. New checks cover reserve exclusion, substitution count, no labels, stable cache on camera moves, finite meshes, gait pause/rewind/teleport, differing slow/fast mix, full mirrored-cycle zero quaternion endpoint seams, slide progression with actual lowered skeletal neck and recovery. Headless WebGL2 page/errors PASS;131draws vs130before (bench=one draw),956064triangles. VIEWER.png inspected; not a claim of unchanged FPS or perfect foot planting.

Opened viewer13452 attached read-only to existingFM9548; R2 Edge window592902 (PID17840) authenticated to its new port6506 via UI Automation. Actual native live frame recorded LIVE_FRAME.json, unused reserves5home/10away. Prior old viewer window854448 normally closed and owned previous standalone bridge11644 stopped after exact path/PID validation, preventing duplicate polling; FM/launcher untouched. Live R2 window/title and current match visible; movement quality still awaits user confirmation. Current launcher button remains the immutable old viewer; use openR2window for this trial. Prior surroundings companion11644 is no longer running, so its URL is obsolete. Do not silently restore/rewrite accepted launcher manifests to distribute these viewer edits.

## 3D surroundings, assistant visuals and goal-net containment - 4 December 2026

User requested two assistant referees, surroundings and a fix for balls passing behind the net. Implemented in shared match_webgl.js and both geometry/skeletal consumers; staged viewer uses the current ColdStart viewer as its base. Existing canonical source-only locomotion changes were preserved separately, not silently inserted into the active package. Source/stage before-images and hashes: FM08-Database-Workbench/runs/viewer-surroundings-20261204-a/CHANGES.json. Current immutable ColdStart package remains unchanged (68 files reverified; legitimate user settings excluded). No native module/helper/game/database/save change.

Net depth changes from 20 to 35 native display XY units; mouth +/-40 and bar 27 remain calibrated as before. Real retained WEBGL_NATIVE_SHOT_1254_532388973.json has a confirmed goal with ball Y=-30, beyond the previous rear net Y=-20. New presentation containment requires an observed consecutive mouth crossing below the bar, constrains only the rendered ball, clears on rewind/discontinuity/return to pitch or blank screen, and leaves native samples unchanged. This is a visual constraint, not new FM physics or a goal adjudicator. Loading a single already-behind-net sample without an observed crossing deliberately does not fabricate collision history.

Two assistants have reserved negative visual IDs and checkered flags, stand outside opposite touchlines, and follow a half-pitch ball/defensive-line guide. Their position/animation is PRESENTATION, not a validated native assistant-slot read or a real offside decision. Main referee remains native. Added runoff grass, surrounding walkway, technical-area outlines, benches and corner flags in the cached single pitch mesh. Two extra skeletons plus flag meshes; no additional process-memory reads. Flag geometry/materials are released with their actor and rebuilt on pitch-length change. Camera-only rendering retains pose-cache behavior.

Validation: existing offline replay regression PASS (1391 real frames and contact/keeper/broadcast checks); separate CHECKS.json PASS for eight pitch-length/end combinations with wide/high misses, teleport/rewind, input immutability, both officials, bounds and finite geometry. Real goal capture:42 frames/26 contained observations, samples unmodified. Actual headless Chromium/Three WebGL2 rendered 22 players+native-style main referee+2 visual assistants with zero page/WebGL errors, 130 draw calls, 954112 triangles; screenshot VIEWER.png inspected. This is functional rendering evidence, not an FPS comparison or live-goal acceptance.

Opened the staged read-only companion PID11644 against the user's existing windowed FM9548, then opened its Edge app window; old 3D app window was normally closed to avoid duplicate polling. Initial LIVE_INITIAL.json says waiting/Active match or pitch view unavailable: new feature live-match acceptance is still pending. User should open Boisko/2D and resume a match/replay. Existing launcher button still points to immutable old package; this private updated viewer runs from the above run's MatchViewer directory until separately packaged. No FM/launcher restart performed, no game-memory writes, engine calls or hooks changed. Round-count goal remains complete; no new goal or release/main merge.

## Count-goal tool status COMPLETE - 4 December 2026

update_goal returned COMPLETE after final UI and scoped acceptance. Record: runs/reputation-rankinfo-acceptance-20261204-a/GOAL_CLOSURE.json. No count-goal work or user test pending. This does not authorize release/main merge or modify the broader launcher release checklist. FM/launcher left untouched.

## FINAL current/archive UI PASS / round-count goal acceptance complete - 4 December 2026

User explicitly confirmed "jest tak jak wypisales" for CURRENT ColdStart9130 D UI:LEQ1current2010/11 FOUR played ties vsarchive2009/10 FIVE. This closes final current9130UI confirmation. No further user in-game step pending,no holiday/restart/save requested. FM13676/launcher15324 remain as user left them;last verifiedD4September2010. No new live read or production/source database/active package change for acceptance. No release/main merge.

FINAL ACCEPTANCE: runs/reputation-rankinfo-acceptance-20261204-a/ACCEPTANCE.json. Ten authenticated evidence reports cover original actual annual2010/count-book append and renewed qualifiers(a116),final9130owned regression/pair,actual NEWcareer initial publication33counts/matchedNEW_A save/repeated load/Q1progress43ties+5Q2cohorts/matchedNEW_B file,and actual final9130D4year132counts/1792credits/108phase clubs restore+usercurrent/archiveUI. Source review confirms69retained parentCOFFs EXACT and21published owner function bodies EXACT;all prior published/load/annual resolver logic prefix/remainder unchanged. Plan/runtime/book/count/query/binding/gate/calls/constructor/annual/helper code retained. Final9130difference is explicit pristine first-world stock query lifetime scope;existing loaded/published paths do not enter COLD branch. Therefore no additional final9130annual holiday was performed or claimed;real a116annual evidence plus source/COFF continuity and final9130owned protocol/financial checks are the acceptance basis for that unchanged path. Do not rewrite evidence provenance as if actual annual holiday ran under9130.

All agreed count-goal coverage is accepted;goal tool completion requested after this documentation save. Entire launcher release acceptance remains separate. Current private test launcher: J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo-ColdStart\FmLauncher.exe. Native913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1/helperd8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df. Code remains isolated candidate source under runs/reputation-rankinfo-cold-start-fix-20261203-a/source;do not accidentally rebuild old root source and call it accepted9130. No source promotion/main merge/release publication authorized.

Playable protected checkpoints: NEW_B21July2007 f4fd581a73ba48718dfa1d2415701a4e4ace07c2cce00febe19fc2f3000bb486 +companion242ee1628259e8f5b325a2d601b98797002292431f39f410bd4213c0bc642bfb under runs/reputation-rankinfo-save-new-b-20261204-a/preserved;NEW_A7July2007 bc01e264.../10acd297...;historicalD4September2010 f0fbe891.../c282f921... in its preserved run. Ordinary A/B/C changed previously;original protected versions remain authoritative;never silently overwrite/restore by filename. Preserve all failed cases,original strict readers and data pins. Current acceptance proves count metadata/result-route/saved state and returned-credit continuity,not independent whole-club cash-ledger replay,repeat all player-award histories or rematerialization of each native calendar-year object.

## ACTUAL historical D reload under CURRENT ColdStart9130 PASS / UI pending - 4 December 2026

User confirmed D loaded. Actual FM13676/launcher15324,correct ColdStart9130/helperd8c. runs/reputation-rankinfo-cold-d-reload-20261204-a/COLDSTART_RESULT.json PASS. New retained producer runs/reputation-rankinfo-cold-d-producer-20261204-a/check_current_cold_d.py authenticates original D algorithm against its historical source receipt,then uses binding(CURRENT ColdStart) to authenticate9130 current build/map/source/module/helper BEFORE reusing exact strict historical D restore algorithm. Original D/C readers unchanged. Actual fresh PRE_D_CONTEXT(no prior load,epoch1) and current probe bound PID13676;not blindly applying a116 pins. Native result InputPins explicitly verifies current module9130. This supersedes previous9130historical-reload gap;old D source execution remains a116 provenance,actual NEW reload execution is9130.

Exact actual physical path UEFA_ROUND_COUNTS_D.fm,SHAf0fbe891.../companionc282f921...,date4September2010/131727606/watermark3239. Load ABI5/phase7/inactive/result1/companion1,generation1/epoch2/token152224. Count ABI1/published phase2/result1/ACK1,serial1/kind1/gen1/epoch2/thread22936,4years2007..2010. Owner open,publication1/4years/zero pending. All132actual owner rows match authenticated four-season matrices. Full8227540restoredWorld4 exact protectedD except ONLY DWORD8/136 rebind SourceEpoch3->live2;entire103888transportbook exactD except epoch DWORD12. LiveFinance2 RAW EXACT all1792original returned-credit receipts/prices/frozenfacts,no new payouts. Original D/C guards intact;new raw native evidence SHA9b7f8306edfec3b0eaeba04a5b10a2e02c0c49db9fd7884e34120848031316ac.

Supplemental ACTUAL runtime-object read:modern2/epoch2/error0,phaseyear2010/annual phasesACTIVE1. Actual current2010qualifying graph drawn/completed0x7FFFF RAW EXACT protectedD208tie graph. Canonical CL/EL/Conference COMP UID/basevtable/year2010 correct;their native stage0 rows contain36unique SENIOR TEAMs each,all108unique matching saved phase slots.251additional reads/96448bytes,stable before/after,zero diagnostic writes/calls. Not an independent whole-club cash ledger or rematerialization of each calendar-year object;those limits remain explicit. No source database/active package code mutation,no hotpatch.

USER STEP PENDING: in current paused D,LE -> Fazy -> Q1,verify2010/11 FOUR played ties vs2009/10 FIVE;leave lastscreen/pause,no save/holiday. Prior user current/archive UI PASS wasa116;do not claim current9130UI confirmation yet. After that review exact count-goal acceptance/remaining scope before completion. New-career initial publication,matched NEW_A save/repeated load,Q1 progression43ties/fiveQ2fields,matched NEW_B file and current9130historical D restore are now ACTUAL proven. No further holiday required for this UI check. Goal still incomplete pending final scope/UI review;no release/main merge. Automatic tool status lastPAUSED/user-controlled;current work explicitly resumed by user.

## Pre-D actual fresh-process readiness confirmed - 4 December 2026

User has already started FM13676 through ColdStart launcher15324. Bounded PRE_D_CONTEXT.json under runs/reputation-rankinfo-resume-20261204-a confirms exact9130 module,pristine Load5/Count1/owner headers,no loaded path,Runtime configured1/setup0/worldmode0/epoch1. Zero writes/calls. Thus do NOT ask user to start another FM or click PLAY again:in the ALREADY OPEN FM load UEFA_ROUND_COUNTS_D.fm,pause/no save/holiday. Expected first D load gen1/epoch2/serial1/publication1 derives from this actual baseline. Protected NEW_B21July is now matched and secured;no NEW_B reload is claimed or needed before the agreed historical D scope check. D sourceepoch3 is legitimate and may rebind ONLY exact two World4 words and bookepoch. Goal incomplete,no release/main merge.

## EXPLICIT RESUME / ColdStart opened / matched NEW_B PASS - 4 December 2026

User explicitly requested "dobrze odpal launcher,testujmy dalej";this supersedes session-stop prohibition for authorized current work. Process poll found no fm/FmLauncher. Reverified ColdStart immutable PackageFiles(exclude legitimate user ini/config),opened ONLY ColdStart launcher15324. Native913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1/helperd8c pair unchanged. User settings retained,no source database/package code change,no release/main merge. Automatic goal lastPAUSED/user-controlled;do not claim tool resumption.

NEW_B now EXISTS (saved after previous stop) and is actual file-only matched PASS: runs/reputation-rankinfo-save-new-b-20261204-a/SUMMARY.json plus preserved/PRESERVED.json. Original J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_NEW_B.fm SHAf4fd581a73ba48718dfa1d2415701a4e4ace07c2cce00febe19fc2f3000bb486;companion242ee1628259e8f5b325a2d601b98797002292431f39f410bd4213c0bc642bfb.21July2007/date131530953,SourceEpoch3,sequence4/revision1f32afea-4522-4845-8759-a849bf29c80a/watermark12,same new careerf5c5ab1a... and worldtoken7463244. Reused authenticated actual d8c generic domain/World4/financial facts and native-book readers. Saved one-year25996book graph RAW EXACT actual Q1native snapshot;finance RAW EXACT zero-year/zero-payment snapshot. All33counts exact;3completed domain rounds/43results;all outcomes and8drawn resolved fields(including5Q2cohorts) EXACT previous independently validated native Q1evidence. Source/protected pair hashes reverified. NO process access in NEW_B readback. This supersedes older stop status NEW_Babsent;it does not fabricate earlier receipt or mean NEW_B was actually reloaded in FM.

Protected/original ordinary D and original hashed companion reverified exactf0fbe891.../c282f921... . Correct safe historical continuation remains UEFA_ROUND_COUNTS_D.fm(4September2010),four years132counts/1792credits. Current ColdStart has not yet actually loaded D;prior D execution PASS wasa116. NEXT USER STEP: GRAJ in already open ColdStart,load EXACT UEFA_ROUND_COUNTS_D.fm,ordinary paused screen,no save/holiday/new career. Read current process/lifecycle first;in a truly fresh process first load should gen1/epoch2/serial1/publication1,while saved D SourceEpoch3 stays legitimate. Exact LoadMonitor rebind LOCALexpectedWorld4 DWORD8/136 and count-book DWORD12 only. Validate9130binding,physical matched D pair,all4year132counts/1792rawcredit archive/frozen quotes and active2010state;do not apply old a116/C/J hardcoded helper blindly. No goal-completion claim before remaining scope checks.

## USER REQUESTED SESSION STOP / initial ColdStart and Q1 PASS - 3 December 2026

USER explicitly requested "dokoncz analize tego co robisz i konczymy sesje na dzis". Finished ONLY file/evidence/package/protected-pair audit,then saved this checkpoint. No new live-memory operation,test,holiday,gameplay,restart/closure or code change after stop. get_goal confirmed PAUSED;objective INCOMPLETE. Last verified FM21400/launcher1800 state21July2007;leave as user left them. Pending NEW_B save request is SUPERSEDED by session stop;no in-game step currently pending. Late save reply alone does not resume implementation/live diagnostics. No release/main merge.

SESSION RESULTS: old D fresh reload under a116 and user current2010/11LEQ1four/archive2009/10five UI PASS. New-career initially exposed3real pre-book -241 holds,each preserved. First two caller-specific isolated fixes were insufficient;final ColdStart models explicit pristine first-world stock query state under real fresh-owner lease.913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1 native/d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df helper,69original parentCOFFs exact,3changed objects. Owned511cold checks/48refusals +68nativeframe +6constructor cases,83stage/1150scope/2115finance and actual GUI parser/catalog PASS. All previous packages/root production sources/database untouched;new source isolated under runs/reputation-rankinfo-cold-start-fix-20261203-a/source. No live patch or native engine calls by diagnostics.

ACTUAL ColdStart NEW CAREER PASS:7July2007/initial kind2 publication/one2007book/all33counts,matched detached native builders for staged/livegraphs;zero prior load/credit history. NEW_A matched save/domain/World4/financial facts and one-year actual d8c book API PASS. NEW_A savedbc01e2643c771ce539118fb3378f21ed486bc039391862ce28acba19b3613c1b,companion10acd297d33f861f0fdc4caa8bd64f2536ceb1d65a818329e86bc6794a01762e,protected under runs/reputation-rankinfo-save-new-a-20261203-a/preserved.7July2007,sequence3/watermark5,careerf5c5ab1a-6c13-43e0-92a1-10aa6da83de7. Actual second same-process reload gen2/epoch3/serial3/publication3 PASS:33counts,all8227540restoredbytes exact except ONLY SourceEpoch1->live3 DWORD8/136;transportbook only DWORD12 rebound. First cycle has complete journal evidence,full passive proof explicitly second cycle;do not invent gen1 snapshot.

ACTUAL early progression PASS21July2007:43Q1ties(13CL+6EL+24Conference),all3roundscomplete,drawn78227/completed4225/revision11. All8drawn native field/pair tables validated via actual production graph field/token resolvers,including5Q2cohorts nodes1/4/8/13/16. Original frozen cohorts/pairs and33count entries exact. Modern finance remains zero-year/zero-payment,no pending;not yet a test of entry/TV payouts in this new career. Evidence runs/reputation-rankinfo-initial-q1-live-20261203-a/RESULT.json;all its current inputpins and initial/save/reload report pins reverified at stop. No independent bank-ledger or player-award-history claim.

CURRENT PACKAGE: J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo-ColdStart\FmLauncher.exe. All immutable PackageFiles reverified;ini/config changes are legitimate user settings recorded separately. Original c398 QueryTrace native unchanged. All original PROTECTED A/B/C/D and NEW_A pairs EXACT. Ordinary filenames and original hashed companions recorded separately in runs/reputation-rankinfo-session-stop-20261203-d/ORDINARY_VS_PROTECTED.json;do not assume original A/B/C identity by current filename,do not silently restore/overwrite. D remains original f0fbe891.../companionc282f921... in its protected run.

NEW_B FILE PRESENT AT STOP AUDIT: False. No NEW_B completion confirmation was received. Therefore NEW_B matched readback has NOT been performed and is NOT PASS. If user closes without separately saving21July,protected NEW_A7July is the latest proven checkpoint of this new career;Q1native results are preserved as diagnostic evidence but do not replace a playable .fm save.

NEXT EXPLICIT RESUME: (1)recheck actual file/process readiness;obtain NEW_B21July checkpoint if still needed,then preserve/hash/matched generic d8c domain +43results/Q2fields/33counts against Q1snapshot,WITHOUT new diagnostics after this stop unless resumed. (2)With NEW_B safely secured,agree historical protectedD reload under CURRENT9130,validate4years/132counts/1792credits/active2010image. Prior D execution PASS wasa116;do NOT claim9130historical execution without real check. Expected lifecycle derives from actual last gen2/epoch3/serial3/pub3 if same unchanged process;fresh process differs. D sourceepoch3 may require exact2wordrebind;never reuse a116/C/J-only readers blindly or weaken old pins. (3)review remaining scope before marking goal achieved;no release/main merge authorized. No further full-season new-career holiday was requested now.

## Actual fresh-career Q1 progression PASS /43 ties/5Q2fields / Save NEW_B - 3 December 2026

User confirmed21July. Passive reputation_rankinfo_initial_q1_read.py PASS runs/reputation-rankinfo-initial-q1-live-20261203-a/RESULT.json under ColdStart9130/helperd8c,FM21400/launcher1800. Date21July2007/131530953. Runtime modern2/epoch3/error0/initialqualifying1,phaseyear2007,league phases notactive. CountHeader unchanged from actual second NEW_A reload(kind1/serial3/gen2/epoch3),owner publication3/open/one year,all33count rows EXACT initial;entire staged25996book unchanged from savedNEW_A except already proven load epoch3. Actual graph drawn78227/completed4225/revision11;completed nodes0/7/12=Q1CL/EL/Conference. Frozen initialshape/extras/directcohorts RAW exact and ALL previously drawn pairtables(including CLleagueQ2) RAW exact initial.

Authenticated retained native Readback e52efc43... validates actual completed graph and43resolved ties:13CL,6EL,24Conference;each winner belongs to actual resolved pair. New detached file-only ReadQualifyingFields.c compiled against byte-exact existing production Qualifying.obj;receipt runs/reputation-rankinfo-q1-fields-reader-20261203-a/BUILD.json. Validates ALL8drawn native fields/pairtables as positive,unique TEAM UIDs and EXACT native computed membership,including FIVE uncompleted Q2fields nodes1/4/8/13/16. This validates transfers/routes(including losers and byes) via actual production graph field/token resolvers,not by comparing negative route tokens to TEAM UIDs. It executes only in an owned offline checker,NOT in FM. Live financial owner active/epoch3/enabled/no pending;entire Finance2 RAW exact initial zero-year/zero-payment image. No qualification/entry/TV payout claim at this early date.43remote reads/16463980bytes,zero diagnostic writes/engine calls;state stable before/after.

NEXT USER STEP: Save As NEW UEFA_ROUND_COUNTS_NEW_B.fm(name checked absent),preserve NEW_A and protected D;pause/no load/holiday after save. Preserve/hash pair,validate generic d8c domain/World4/financial facts,current43results/fiveQ2fields/33counts against actual Q1snapshot. Then historical D4year/1792credit reload under current9130 is remaining scope check before whole goal conclusion;do not borrow priora116 execution evidence as if run on9130. NEW_B does not require full-season holiday now. New-career initial/constructor/publication/save/repeated-load/first qualifying progression are now ACTUAL proven;new matched progressed save and historical reload remain pending. Goal incomplete,no release/main merge. Automatic goal lastPAUSED/user-controlled;current work explicitly authorized.

## Actual NEW_A repeated same-process reload PASS / early qualifying next - 3 December 2026

User confirmed loaded. Actual ColdStart9130/helperd8c remainsFM21400/launcher1800. Strict first-only reputation_rankinfo_first_reload_read.py initially REFUSED because actual Load generation was2,not assumed1;source retained unchanged and refusal/header snapshot under runs/reputation-rankinfo-reload-new-a-20261203-a with reader-before.py/FAILURE.json. No production failure:exact journal records two complete load cycles(1then2),each authenticated archive/world/date and released gameplay,without HELD/BLOCKED. runs/reputation-rankinfo-reload-new-a-20261203-b/CONTEXT.json/owner.log authenticate ownedPID21400 and both cycles. Derived owned read_second_reload.py changes ONLY the four expected generation/epoch/serial/publication increments from1to2 plus result label/input evidence;all old data/hash/receipt guards retained. Original first-only reader/C/D helpers unchanged. First completed load has journal execution evidence;complete passive state proof is explicitly for SECOND current load,not a fabricated gen1 capture.

Actual second reload PASS runs/reputation-rankinfo-reload-new-a-20261203-b/native/RESULT.json. Exact NEW_A physical path/hashbc01e264.../companion10acd297... and preserved before-images reverified. Load ABI5/phase7/inactive/result1/companion1,generation2/epoch3/token7463244/date7July2007/watermark5. Count ABI1/published phase2/result1/ACK1,serial3/kind1/generation2/epoch3/thread17988/ONEyear2007. Owner open,publication3/one year/zero pending;all33immutable count rows EXACT initial owner book. Whole8227540 restoredWorld4 EXACT savedNEW_A except ONLY DWORD8/136 rebind SourceEpoch1->live3,source-proven by exact d8c LoadMonitor. Transport25996byte book EXACT savedNEW_A except epoch DWORD12 rebound1->3;all graph bytes unchanged. LiveFinance2 RAW EXACT saved zero-year/zero-payment image,0extra credits. Sixinstalled branches/result1/source/native/helper/map identities verified.34reads/16476492bytes,no diagnostic writes/engine calls. Lossless restored snapshot retained. No fresh-game/source database/active package changes.

NEXT USER STEP: preserve UEFA_ROUND_COUNTS_NEW_A.fm and holiday to21July2007,pause/no save/no reload at arrival. Test initial Q1results/routes in actual9130 career under restored single-year count book. Derive expected resolved ties from actual graph/cohorts (CLQ1=13,ELQ1=6,ConferenceQ1=24 =>43 initial Q1ties);inspect actual native dates if more time required,do not guess. All33count rows must persist. Payments normally await qualifying/phase financial activation;read actual state rather than assume new entry/TV due now. Secure NEW_B after successful campaign before historical D replay scope test under9130. Early qualifying progression and historical multi-year replay remain unproven under current9130;goal incomplete,no release/main merge. Automatic goal lastPAUSED/user-controlled;current work explicitly authorized.

## Matched first-career NEW_A save PASS / first same-process reload next - 3 December 2026

User confirmed NEW_A saved. Actual ColdStart9130/helperd8c stillFM21400/launcher1800. New reputation_rankinfo_initial_save_read.py PASS runs/reputation-rankinfo-save-new-a-20261203-a/SUMMARY.json. Ordinary save J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_NEW_A.fm SHA bc01e2643c771ce539118fb3378f21ed486bc039391862ce28acba19b3613c1b;hashed companion SHA10acd297d33f861f0fdc4caa8bd64f2536ceb1d65a818329e86bc6794a01762e. Matched pair protected under that run/preserved with PRESERVED.json. Source and preserved save+companion reverified exact before/after. Date7July2007/131530939,season2007,SourceEpoch1,careerf5c5ab1a-6c13-43e0-92a1-10aa6da83de7,sequence3/revisionbbf94f28-d2a4-4e0e-b591-408fad10ccbf/watermark5.

Reused exact authenticated d8c ReadSavedAwards and ReadSavedRankInfoBook binaries with original build/source/output pins;no historical multi-year fixtures applied or recompiled production. Actual matched native-save/companion domain and financial-facts validation PASS. Actual d8c UefaNativeRankInfoBookImage.Encode exports25996byte ONEyear2007 book;graph payload RAW EXACT native current qualifying graph AND authenticated7July initial-live snapshot. Native count validator yields all33same owner count entries. Full saved8227540World4 RAW EXACT actual post-save native capture;no diagnostic normalization needed. Saved Finance2 RAW EXACT initial zero-year/zero-payment live image. Source current graph and zero results unchanged. Native first-save capture watermark5 includes the four already-observed draw bits4241 (initial captured transport had been before those draws);do not demand initial stale capture watermark1 or graphRAWidentity with initial pre-draw count transport. Actual count owner/header remain published kind2/serial1/epoch1/publication1,owner book72bytes EXACT initial. All16remote reads/8227936bytes,zero diagnostic writes/calls. Current native capture header5/8235508/writing0/serial3/epoch1/watermark5/calendarflag0,reserved0;no calendar396fixture claim at this early point.

NEXT USER STEP: load EXACT UEFA_ROUND_COUNTS_NEW_A.fm in SAMEFM21400,pause/no save/no holiday. FIRST actual load should use generation1 and advance live epoch1->2;Count kind1/serial2,owner publication2,ONE year2007/33counts and0credits. Authenticate matched protectedNEW_A pair and actual9130 mapping. Rebind LOCAL expected World4 ONLY DWORD8/136 SourceEpoch1->live2 and bookepoch DWORD12;all otherbytes must remain exact,following actual d8c LoadMonitor. Saved SourceEpoch1 is legitimate. Preserve all old C/D/a116 reader guards;do not apply historical first-load3year/J constants. Then first qualifying progression to21July2007,check actual rounds/routes/cohorts under9130;secure a NEW checkpoint before historicalD reload scope test. Actual NEW_A reload and early progression remain UNPROVEN;goal incomplete,no release/main merge. Automatic goal lastPAUSED/user-controlled;current work explicitly authorized.

## ACTUAL NEW-career initial count publication PASS / save NEW_A next - 3 December 2026

User confirmed career created under ColdStart9130/helperd8c,FM21400/launcher1800. Passive initial probe plus strict reputation_rankinfo_initial_read.py PASS runs/reputation-rankinfo-initial-live-20261203-b/RESULT.json. Exact installed6branches/result1/build/map/source/helper pins authenticated.7July2007/date131530939/token7463244. Actual Count ABI1/published phase2/result1/serial1/ACK1/epoch1/generation1/kind2/25996bytes/thread17988/ONEyear2007. Load5 control remains exact pristine zero lifecycle:NOT a loaded save. Owner open epoch1/token,publication1/highest1/one year,zero pending/live leases. Annual ABI2/phase2/inactive/gen1/epoch1/source2007,target2007/decision3/result1/initialholder868:actual INITIAL publication,not annual rollover. Native first53-federation/preloaded-history/sort/date bootstrap completed in retained journal;no extra RNG/engine calls by diagnostics.

Complete25996-byte staged book and72-byte owner book captured. Both ACTUAL initial-staged and current-live qualifying graphs validated by authenticated native ReadHistoricalRankCounts.exe(db7de5...) and same retained production Counts/Qualifying sources. All33actual owner entries EXACT both independently built count matrices.2007Q4/Q3/Q2/Q1:CL7/10/14/13;EL12/13/9/6;Conference24/30/48/24. First7fixedrows1/1/2/4/8/8/12 each. Current drawn mask4241,completed0;staged graph is initial plan and current graph contains first real draws,do not demand graph payloadRAWexact after draws. Runtime modern2/epoch1,last_error0,initial mode selected/qualifying1,phaseyear2007,league phases notactive. Correct canonical selected COMP basevtable/UID/year2007 and11/7/7native stages verified from proper Factory objects offsets3/4/6. Modern financial owner enabled/currentepoch1,zero pending;Financial2 has0activated financial years/0paid receipts,as expected before completed qualifiers/entry. No TV/financial completion claim.

58reads/16465840bytes,paused state/book/graph/status/finance stable,double financial image exact and lossless zlib snapshot. No game-memory writes,engine calls or hooks changed during read. Initial diagnostic-a refused in PREFLIGHT before process access because historical source receipt lacks output-executable pin;retained reader-before/FAILURE.json. Corrected ONLY receipt selection to authenticated J-history executable pin plus original native-source pins (as prior annual reader);final-b PASS,all historical source guards remain exact. No production/source database/active package changes.

Ordinary D reverified exactf0fbe891... and remains protected4-year1792-credit continuation. This initial33-count actual proof closes prior fresh-constructor/initial-YEAR/initial-book test gap but does NOT complete the goal. NEW save/load and early qualifying progression still required;9130 also needs appropriate actual historical reload scope check before whole delivery completion rather than borrowing a116 D execution proof without qualification.

NEXT USER STEP: Save As NEW UEFA_ROUND_COUNTS_NEW_A.fm (name checked absent),preserve D;leave pause,no load/holiday. Then preserve matched .fm/.uefa hashes and validate actual d8c generic domain/World4/financial facts plus actual one-year book before asking same-process NEW_A reload (expected first load gen1,epoch2;current initial owner epoch1). Do not apply old J/A/C/D exact-date/world/hash readers unchanged to this new career. Preserve current9130 binding and exact current receipts. No completion/release/main merge. Automatic goal lastPAUSED/user-controlled;current work explicitly authorized.

## ColdStart launcher opened / fresh new-career test pending - 3 December 2026

User confirmed closed. Two process polls found NO fm/FmLauncher before launch;no closure/kill was necessary. Verified ALL64 ColdStart package files and ordinary D+companion exact hashes before first launch;receipt runs/reputation-rankinfo-cold-start-launch-20261203-a/PREFLIGHT.json. Opened ONLY AnnualRankInfo-ColdStart/FmLauncher.exe PID1800,native913097d3.../helperd8c pair. No FM start by agent,no source/database/package code edits,game-memory writes or engine calls. Settings ini/config may legitimately change after GUI startup.

USER STEP PENDING: GRAJ/PLAY then NEW career TEST_X54EXT,England/PremierLeague only,small database,standardJuly2007;do not load old saves. After manager creation,pause,no save/holiday. On error,leave FM/dialog open. Explicit pristine first-world stock-query handling and first count-book publication remain actual-FM UNPROVEN until this trial. Existing D remains safe continuation checkpoint,132counts/1792credits. Old live-checkers need authenticated current9130 build/map/source binding;do not reusea116/1d31/ca737 pins blindly. Goal incomplete,no release/main merge.

## THIRD initial hold / explicit first-world COLD stock-query state packaged - 3 December 2026

User reported error under TemplateFixca737/helperd8c,FM10404/launcher21196 left open. Authenticated passive reader evidence runs/reputation-rankinfo-new-career-hold-20261203-c/{RESULT,STACK_SYMBOLS,RECEIVER}.json and owner.log:again -241,pristine CountHeader/Load5/owner,modern2/epoch1/setup1/date131465428/token3543423.63reads/263308bytes,no diagnostic writes/calls/suspends. Rejected receiver decimal616476752,UID1301394,basevtable015F6D4C,getterD73AE0,year2007,kind21,stages0. NEW real caller D6C8DC in D6C8C0 sums native count rows;retained CALLERS.asm proves max-only call atD6C8D6 and row callD6C900(returnD6C906),D7BF4C calls this sum,thenD7BF also calls getter directly. This progressed beyond XML template warmer. The two previous caller-specific fixes were insufficient for the whole legitimate first-world initialization,not a replay of published/load failure.

Isolated source runs/reputation-rankinfo-cold-start-fix-20261203-a/source. Production COLD frame4 still requires modern world,EXACT pristine zero Count/Load lifecycle headers,nonzero stabletoken and owner with NEVER started/published/retired/loaded state. Fresh owner lease acquired BEFORE any receiver fields and held across original getter. Stock queries in that explicit state now apply across callers (no growing native-return-address allowlist). Native vtable slotD73AE0 and positiveUID required;selected UEFA additionally needs exact basevtable,zero stages and year1900..2200. Caller raw index/nullable outputs/AL/stock bytes/LastError preserved. Receiver-field faults are caught to refuse after release;original getter exceptions propagate unchanged. No modern count lease/projection admitted in COLD. Every load/plan begin,prior publication/retirement or mutated control header still excludes this scope;ordinary published/load/annual/archive mechanics unchanged. Constructor/initial-YEAR scope unchanged. This supersedes older cards saying all ordinary first-world getters must refuse:they can use native stock data ONLY in the fully proven pristine lifecycle,not an unknown-init fallback or any later closed lifecycle.

Owned regression runs/reputation-rankinfo-cold-start-checks-20261203-a PASS511checks/48refusals,all3UEFA templates,actual sum/direct/other caller locations,native getter byte preservation,malformed receiver refusal,load/count header mutations,exception cleanup,concurrent load drain. Existing nativeframe68 + sixconstructor31/51/31/24/28/28 PASS. Separate native913097d385d62406db7b12aa66efd2488722ea5f8b69aac319a141a5dce308c1 at runs/reputation-rankinfo-cold-start-native-20261203-a;3changed Owner/Native/Dispatch objects,69parentCOFFs exact,d8c helper unchanged. runs/reputation-rankinfo-cold-start-pair-20261203-a/pair-checks-a PASS83stage/1150scope/2115finance. Root production sources,all prior pinned sources and active package bytes remain unchanged;no hotpatch or database edits.

Separate COLDSTART PACKAGE READY,NOT STARTED: J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo-ColdStart\FmLauncher.exe. runs/reputation-rankinfo-cold-start-package-20261203-a/PACKAGE.json/actual GUI readback/catalog7 PASS;correct TEST_X54EXT and unchanged rules/database identities. All package files verified;old AnnualRankInfo sibling/sharedruntime unchanged. D and physical hashed companion reverified exactf0fbe891.../c282f921...,132counts/1792credits. Readers pinned a116/1d31/ca737 MUST NOT be applied blindly to9130;derive binding from correct current build/map/manifest.

NEXT: request normal closure of FM10404 AND TemplateFix launcher21196 incl error WITHOUT saving failed attempt. Closure not yet confirmed. On confirmation,check absence;if old launcher left disabled by modal error,normal WM_CLOSE of its exact dialog then normal CloseMainWindow,never forcekill. Open ONLY ColdStart;user GRAJ,NEW TEST_X54EXT career,England/PremierLeague only/small DB/standardJuly2007,pause after manager,no save/holiday. Actual initial-book publication/new-career proof remains UNPROVEN;no completion/release/main merge. Automatic goal lastPAUSED/user-controlled;current work explicitly authorized. All failed variants/evidence preserved.

## TemplateFix launcher opened / user new-career step pending - 3 December 2026

User confirmed closed. Process poll showed FM13816 gone but old StartupFix launcher24860 still present with modal error;normal CloseMainWindow initially returnedfalse because main window disabled. Posted WM_CLOSE ONLY to exact Launcher error window owned by24860,then normal CloseMainWindow succeeded and process exited. No force-kill or game-memory mutation. Verified no fm/FmLauncher processes remained before opening new package. All64 TemplateFix PackageFiles and ordinary D+companion hashes verified before first launch;receipt runs/reputation-rankinfo-template-launch-20261203-a/PREFLIGHT.json. Opened ONLY AnnualRankInfo-TemplateFix/FmLauncher.exe PID21196. Nativeca737ef5.../helperd8c pair;no FM process started by agent. Settings ini/config may legitimately change after GUI startup.

USER STEP PENDING: GRAJ/PLAY then NEW career TEST_X54EXT,England/PremierLeague only,small database,standardJuly2007;do not load D or any old save. After manager creation,pause,no save/holiday. If error,leave open. Initial-template fix and first count-book publication remain actual-FM UNPROVEN until this trial. Existing D remains safe continuation checkpoint,132counts/1792credits. Historical readers need new compiled binding forca737;do not silently reusea116/1d31 pins. No release/main merge;goal incomplete.

## SECOND new-career hold / selected empty XML template / TemplateFix packaged - 3 December 2026

User reported another error under StartupFix1d31/helperd8c,FM13816/launcher24860. Exact dialog/journal again -241. New generic reputation_rankinfo_startup_hold_read.py authenticated installed1d31 and all build/source pins;retained reader/controls/owner/stacks/journal under runs/reputation-rankinfo-new-career-hold-20261203-b.63reads/259212bytes;no game writes,engine calls,suspends. Native count/load headers and owner remain PRISTINE,modern2/epoch1/setup1;date131530938/token6420827. Stack shows SAME native XML initializer D70DE0->D70BF0->D6C930->getterD6C94F,but NEW receiver0x236bf000 (decimal594276352):UID1301394,basevtable015F6D4C,getterD73AE0,year2007,kind21,stages0. Earlier rejected foreign157097 is no longer the stopped receiver;new rejection is explicitly selected empty CL template,not published UEFA count read or loaded-save regression. Passive stack addresses are candidates rather than suspended-context unwind.

Pinned fm.exe scan found sole direct D6C930 call at D70CD5(returnD70CDA),matching both captured stacks. Source/code evidence remains exact native fm.exe hash157f484b... . TemplateFix source isolated under runs/reputation-rankinfo-template-fix-20261203-a/source;prior root sources,StartupFix source/pins/packages unchanged. Retains pristine mode4+fresh-owner lease acquired BEFORE COMP fields,exact D6C94F/D6C976 caller and getter slotD73AE0. Now selected3UEFA XML templates ALSO pass native unprojected call ONLY with exact basevtable,zero stages,year1900..2200. Foreign behavior retained. Ordinary selected getters still refuse;nonempty/badyear/wrongvtable/closed-load/annual/retired/ever-loaded contexts refuse. No new mutation/getter bypass for published books,no changes to constructor/initial-YEAR/annual/save formats.

Owned tests runs/reputation-rankinfo-template-checks-20261203-a/RESULT.json PASS:308template checks/51refusals,all3selected UIDs with max+row preserving stock bytes,invalidstage/year/base/caller cases,all count/load header mutations and concurrent load drain/exception cleanup. Existing nativeframe68 + sixconstructor31/51/31/24/28/28 unchanged PASS. Compiled separate nativeca737ef51ec6b00a1de0dcbfa87d8ac8aeaa64f49424ed13a119b535616bb188 under runs/reputation-rankinfo-template-native-20261203-a:3changed objects,69parentCOFFs exact. d8c helper unchanged. runs/reputation-rankinfo-template-pair-20261203-a/pair-checks-a PASS83stage/1150scope/2115finance. No production/source database/active package code changes or live patch.

Separate READY,NOT STARTED launcher: J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo-TemplateFix\FmLauncher.exe. runs/reputation-rankinfo-template-package-20261203-a/PACKAGE.json and actual copied GUI/package/seed/twoseason/finance parser+7catalog checks PASS;TEST_X54EXT correct. Original AnnualRankInfo sibling/sharedruntime unchanged. D and hashed companion reverified exact,132counts/1792credits. Old live-checkers pinneda116/1d31 must not run blindly againstca737;new binding must authenticate new build/map/source receipt.

NEXT: request user normal closure of FM13816 AND StartupFix launcher24860 incl error,WITHOUT saving failed attempt. Closure not yet confirmed. Then verify absence and open ONLY TemplateFix launcher;NEW TEST_X54EXT career,England/PremierLeague only/small DB/standardJuly2007,pause after manager,no save/holiday. Actual initial new-career/count-book publication still UNPROVEN;no completion/release/main merge. Automatic goal lastPAUSED/user-controlled;current work explicitly authorized. All previous failed/evidence/source variants retained.

## StartupFix fresh launcher opened / awaiting NEW career - 3 December 2026

User confirmed both failed FM and old launcher closed. Process poll found neither before launch. Verified ALL64 StartupFix package files against package receipt before first launch;D save still f0fbe891... exact. Opened ONLY AnnualRankInfo-StartupFix/FmLauncher.exe,PID24860. Native1d31a38b.../helperd8c pair;new package was not started before this launch. Preflight runs/reputation-rankinfo-bootstrap-launch-20261203-a/PREFLIGHT.json. No automatic FM start,game-memory writes or source/database modifications. Earlier failed process26164 is gone.

USER STEP PENDING: PLAY/GRAJ,NEW career TEST_X54EXT,England/PremierLeague only,small database,standardJuly2007;do NOT load old saves. After manager creation,pause,no save/holiday. If another error,leave open for readback. Actual startup foreign-warmer fix and initial count-book publication remain unproven in FM until this test completes. Preserve D;goal incomplete,no release/main merge. Settings ini/config may legitimately change after opening GUI;do not demand prelaunch settings hashes later.

## NEW-career startup HOLD diagnosed / isolated foreign-warmer fix packaged - 3 December 2026

User attempted agreed NEW TEST_X54EXT career;FM26164/launcher10668 remain open with error "Native annual preparation blocked: -241". Read exact window text and retained journal. Passive structures/stacks/COMP bytes under runs/reputation-rankinfo-new-career-hold-20261203-a show runtime modern2/epoch1/setup1 but CountHeader entirely pristine (ABI1/bytes7815260,zero requests),Load5 pristine,owner empty/pristine. Getter caller D6C94F in native D6C930 cache warmer,called from D70CDA/D70BF0 during D70DE0 initial XML-template loading. Actual receiver0x23486710 has vtable016654C4,UID157097,year2007,kind25:FOREIGN non-UEFA COMP. No selected UEFA book exists yet;old Dispatch blocks every mode<0 before classifying this stock foreign warmer. Zero diagnostic game writes,calls,suspends. Full stacks retained;stack hit lists are passive candidates,not a suspended-context unwind.

Isolated fix source ONLY under runs/reputation-rankinfo-bootstrap-fix-20261203-a/source;historical root sources and all old pins unchanged. New pristine frame mode4 requires exact zero Count/Load lifecycle headers and nonzero same token in modern world. All normal getters/mutators still refuse mode4. Dispatcher permits ONLY exact D6C94F/D6C976 warmer caller,under new strict pristine-owner lease acquired BEFORE COMP fields,positive FOREIGN UID (excludes all3UEFA),native getter vtable slotD73AE0. Original stock call/nullable outputs/AL/LastError/exceptions retained;lease held across call and released in finally. Fresh lease refuses published/draining/retired/ever-loaded owners;load start drains held scope. No generic init fallback or reopened load/annual/archive guards. Existing constructor/initial-YEAR bridge unchanged.

Owned regression PASS runs/reputation-rankinfo-bootstrap-checks-20261203-b/RESULT.json:205 new checks/41 refusals incl active/partial load/count,selected UEFA,null/wrongcaller/vtable,exception release and concurrent load drain;existing native frame68 and6constructor cases31/51/31/24/28/28 PASS. Failed-a compiler warning in test constant preserved with before-image;corrected only test unsigned comparison. Candidate real native1d31a38b5ccf44c55993e1240e132af897150ba51dc31900788aef23d6014f81 built under runs/reputation-rankinfo-bootstrap-native-20261203-a:3 changed objects(Owner/Native/Dispatch),69 retained parentCOFFs exact. d8c helper unchanged. runs/reputation-rankinfo-bootstrap-pair-20261203-a/pair-checks-a PASS83stage/1150scope/2115finance;no package/game mutations by those tests.

Separate package READY,NOT STARTED: J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo-StartupFix\FmLauncher.exe. runs/reputation-rankinfo-bootstrap-package-20261203-a/PACKAGE.json:actual GUI parser/rules/seed/money and catalog readback PASS;old AnnualRankInfo sibling/sharedruntime unchanged. No source database change,no hotpatch,no release/main merge. Ordinary/protected D remains authenticated f0fbe891... and companionc282f921...,132counts/1792credits. Historical C/D readers remain pinned to a116 and MUST NOT run blindly against new1d31 candidate;derive new binding only after checking correct package receipt.

NEXT USER STEP: normal closure of failed FM26164 AND old launcher10668 without saving,including error dialog;closure not yet confirmed. Then verify absence and open ONLY StartupFix sibling. User GRAJ,NEW career TEST_X54EXT,England/PremierLeague only/small DB/standardJuly2007,pause after manager,no save/holiday. Actual initial-constructor/book publication/new-career progression remains UNPROVEN;no completion claim. Goal tool previouslyPAUSED/user-controlled;authorized manual current work resumed by user.

## Fresh new-career preflight / user FM closure confirmed - 3 December 2026

User confirmed FM closed after D current4/archive5 UI PASS. Process poll found no fm.exe;correct AnnualRankInfo launcher10668 remains open. All original PackageFiles hashes verified except legitimate user ini/config settings;receipt runs/reputation-rankinfo-new-career-preflight-20261203-a/RESULT.json. No binary/database/process-memory changes. User step: PLAY in existing launcher,NEW career TEST_X54EXT,England/Premier League only,small database,standardJuly2007;do not load old saves. Pause after manager WITHOUT save/holiday. Actual initial-constructor/initial-YEAR/count-book publication remains UNPROVEN until this new career and passive checks. D preserved;goal incomplete,no release/main merge.

## D current/archive UI confirmed / fresh new-career test next - 3 December 2026

User explicitly confirmed "zgadza sie" to LE/Fazy/Q1 comparison after actual fresh-process D reload: current2010/11 FOUR played ties,archive2009/10 FIVE. This closes the previously pending current-side UI confirmation; the earlier empty current screen was before scheduled9July draw. Actual native D reload evidence remains runs/reputation-rankinfo-reload-d-fresh-20261203-a/RESULT.json:132 counts/1792 paid receipts preserved,only exact lifecycle epoch rebind. No extra live diagnostics or production changes made for this user confirmation.

NEXT: request user normal FM closure WITHOUT another save,retain protected ordinary D; do not close/restart automatically. Then fresh process through same AnnualRankInfo launcher,NEW career TEST_X54EXT,one country/small DB/standardJuly2007,not old save. Pause after manager before save/holiday. Required initial unpublished-constructor/initial-YEAR/book publication remains actual-game UNPROVEN;verify source cohorts/count book,then matched new save/load and first qualifying progression. Goal incomplete;no release/main merge. User closure is not yet confirmed.

## RESUMED / actual D fresh active-phase reload PASS - 3 December 2026

User explicitly requested "odpal launcher,testujmy dalej" and confirmed loaded. Earlier session stop is superseded for authorized current work. Process poll found no fm/FmLauncher;opened exact verified AnnualRankInfo launcher10668,visible/responding. User started FM23368 and loaded EXACT UEFA_ROUND_COUNTS_D.fm. Package immutable files(excluding legitimate ini/config settings),ordinary+protected D .fm/.uefa hashes reverified before launch. No production/source database/active package code changed,no auto-restart or hotpatch. Goal remains incomplete;automatic goal state was previously PAUSED and user-controlled.

Actual D fresh-process reload PASS: runs/reputation-rankinfo-reload-d-fresh-20261203-a/{RESULT,PREFLIGHT}.json and native/RESULT.json. New reputation_rankinfo_reload_d_read.py authenticates original C reader against its original result pin,then generates an owned D-only reader with exact counted anchors:protectedD/status/count-source,NEW-PROCESS gen1/epoch2/serial1/publication1 and1792credits. Original C source/guards unchanged. Count matrices taken from immutable authenticated saved-C summary (same132counts),D completed2010graph payload authenticated by original matched D check. Derived source retained as read_reload_d.py. CurrentPID23368 explicitly differs from old23500;do not demand monotonic generation/epoch across process restart.

Actual load path J:/FM08dev/Dane/games/UEFA_ROUND_COUNTS_D.fm,ordinary/protected save SHA f0fbe891ec6bcd19e71215a11e756900f8d74348e91378f076ecea3fca73fe2e and companion c282f921adee3c268f23c3f76378436a8c28cd4367865386bb11e9a17665d210. Native a116/helperd8c pair still pinned. Load ABI5/phase7/inactive/result1/companion1,gen1/epoch2/token152224/date4September2010/watermark3239. Count ABI1/published phase2/result1/ACK1,serial1/kind1/gen1/epoch2/thread match;owner open/publication1/4years/zero pending. Six installed branch destinations exact compiled native. All132 owner count rows EXACT D/C-derived matrices. Entire103888-byte transport book EXACT D except epoch DWORD12 locally rebound3->2. Full8227540 restoredWorld4 EXACT D except DWORD8/136 locally rebound3->2,following exact compiled d8c LoadMonitor source. Live Finance2 RAW EXACT D/all1792 paid receipts and frozen prices/facts,zero additional payments. Original saved phase2010 fields/seeds/108slots preserved by exact image proof. This is actual native restore proof,not broad diagnostic normalization or cash-ledger replay. No diagnostic game-memory writes/engine calls.

USER STEP PENDING: without advancing time,LE/Fazy/Q1current2010/11 should now show4played ties,archive2009/10 five;leave lastscreen/pause/no save/no holiday. Current four-tie UI side had been pending because first check on4July was before scheduled9July draw;now after complete qualifiers it should exist. Do not mark user confirmation until reply. After that,agree fresh-process NEW CAREER on TEST_X54EXT(one country/small DB/standardJuly2007) to prove unpublished constructor/initial-YEAR/book publication before first book. Preserve D and close/restart only with user agreement. New-career initial admission remains owned-tested only;existing load/annual/full renewed qualifier campaign and D active-phase reload now proven. No release/main merge or completion claim.

Identity reminder:ordinary A/B/C were changed during later career progress;their original protected pairs remain valid. Do not replay old labels without checking against preserved before-images. Ordinary/protected D verified unchanged and is continuation checkpoint. Historical InputPins for ordinary files must use authenticated preserved copies,not weakened comparisons.

## USER REQUESTED SESSION STOP / renewed2010 qualifiers and protected D PASS - 3 December 2026

USER explicitly requested: "zapisz prosze sesje, konczymy". Stop implementation and live diagnostics after saving this checkpoint. Goal INCOMPLETE;get_goal confirmed PAUSED. Collected ONLY completion of the already-running OWNED FILE D checker after stop (PASS);no new live-memory operation or test started. Leave FM23500/launcher23452 as user left them,paused4September2010. Do not start/close/restart automatically. No user in-game step pending;next work requires explicit resume,fresh-process test agreement as applicable. No release/main merge.

FINAL PROTECTED D: J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_D.fm;SHAf0fbe891ec6bcd19e71215a11e756900f8d74348e91378f076ecea3fca73fe2e. Matched .fm08-uefa/f0fb...uefa SHAc282f921adee3c268f23c3f76378436a8c28cd4367865386bb11e9a17665d210. Preserved under runs/reputation-rankinfo-save-d-20261203-a/preserved with PRESERVED.json/SUMMARY.json. Date131727606(4September2010),snapshot season2010,sequence143,watermark3239.1792 credits501+503+502+286;132 per-season count rows. Ordinary D+companion and protected copies reverified exact. D reload has NOT yet been requested/performed.

IMPORTANT CHECKPOINT IDENTITY: stop-script first correctly REFUSED to assert ordinary A/B/C files unchanged. They now hash A=e5d5d17792ca4c5bfab35c84d0a3c39a09f5da0d105ec6d83d0d71f71ca7b0d5,B=57dc0d8d604d7c8d64fef476dfb833eddf519db8a9010225c95dac35864322e5,C=10e93cfe1205f999c3feec7eb90ad6d287572ab5441e45369d6109e476e8ffd4. Cause not investigated after stop;do not assume original checkpoints by filename or silently overwrite/restore them. Their ORIGINAL protected .fm/.uefa pairs under corresponding saved-run/preserved directories remain EXACT,as do original hashed companions in games/.fm08-uefa. Original A e7c8c444...,B fe1daf1f...,C558c0551... are available there. To replay any old point,use separately named copies from protected pairs after explicit resume,never the changed ordinary file without validation. D is the safe ordinary continuation point. No historical guard weakened: current-file status and preserved before-image identity are recorded separately.

Package remains J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo\FmLauncher.exe. Native a11696743a96a9ecc5cbba55d3dacd3307561e941f40f001e94efbffaf67e4dd;helper d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df. Session save reverified native/helper/exe/deployment/proof/outer manifest/RC,protected J,all protected A/B/C/D pairs,original c398 QueryTrace native. User ini/config changes are legitimate settings. No production/source database/active package code changed during actual tests;no hotpatch,game-memory diagnostic writes,export calls,RNG calls,Java/Ghidra launch or global reputation clamp.

SESSION ACHIEVEMENTS (prior cards retain exact evidence/pins):
- Actual fresh A reload PASS under FM23500:correct A physical path,gen1/epoch2,99 rows and1290 credits. Original first-load helper retained unchanged and reused only in a proven fresh process.
- Actual2009/10 finals and matched B PASS:three cups/all23KO ties each,18completed league/KO stage records,99 counts,1506credits;all1290 earlier entries unchanged. Evidence reputation-rankinfo-finals-2010-20261203-a and save-b-20261203-a.
- REAL annual2010 publication PASS:Countserial2/kind3/open/published,4years2007..2010,ownerpublication2. All99 old rows and3oldrawgraphs unchanged,new33counts from actual staged/live2010plan.2010Q4/Q3/Q2/Q1:CL7/10/14/14;LE12/13/9/4;Conference24/30/49/22. PreviousLEQ1 remains2009=5,2008=8. All1506 credits unchanged. Phase/finance correctly remained2009 until new league activation. Evidence reputation-rankinfo-annual2010-20261203-a.
- Matched C four-year book PASS:actual d8c UefaNativeRankInfoBookImage.Encode103888bytes,4native graph validations/132 counts,all1506receipts exact. All92 earlier stage records retained;annual coefficient closure added19REAL completed2009qualifying records,matching actual resolved Results.TeamA/TeamB(sorted Tie),not negative route-token Pairs. Total111oldstage records. Initial C diagnostics a forbade legitimate additions;b compared UIDs to route tokens;both preserved with before-producer copies.Final-c fixes ONLY diagnostic expectations,no production guards. C protected SHA558c0551e9c11bb338a6ffa9bcb59474e6a50ed0059b7a6cdf4c311ebabc4470,companion1a0f39f5a3cd4f45e35967dbdf18732a59c22fcd4987f8d90c84c5d3774312ad;seq128/watermark2909.
- C SAME-PROCESS reload actual PASS:gen2/epoch3,countserial3/kind1,published4years,ownerpublication3,all132rows/1506credits exact. Exact source-proven LoadMonitor rebind changes ONLY World4 DWORD8/136 to3 and count-transport DWORD12 to3;all otherbytes EXACT. Saved SourceEpoch2 is expected. Evidence reputation-rankinfo-reload-c-20261203-a. User confirmed archived09/10Q1five ties. Current2010/11 initially empty legitimately:USER SCREENSHOT says draw9July2010 while paused4July. Current FOUR-tie UI comparison still NOT explicitly confirmed,even though native results now independently prove four LEQ1ties.

FULL RENEWED2010 QUALIFIER CAMPAIGN UNDER INSTALLED MODULE PASS: runs/reputation-rankinfo-qualifiers2010-20261203-a/RESULT.json and reputation_rankinfo_qualifiers_read.py. All19rounds drawn/completed(0x7FFFF);208resolved qualifying ties independently validated by authenticated owned native outcomes reader e52efc43...;phase2010active,last_error0;all132 native owner count rows unchanged from C. Actual canonical native league stages contain36senior teams each,all108unique matching native snapshot AND financial phase slots. Native transport carries396unique calendar fixtures;8/8/6games and4/4/3home per club,proper2010/2011dates. Captured World4/liveFinance2 exact;all3oldfinancial years RAW EXACT C/all1506 paid receipts preserved.2010financial year233initial clubs,flags127,294events,286paid=178qualification+108entry. All108TVquotes frozen but0currentTVpayments before finals,as intended. Total1792credits. Stable snapshots313reads/24701300bytes;zero diagnostic writes/calls. Calendar proof from actual captured native transport,not separate rematerialization of every year object.

MATCHED D PASS: runs/reputation-rankinfo-save-d-20261203-a/SUMMARY.json and check_save_d.py. Exact d8c generic domain/World4/financial facts reader validates native-save/companion;actual four-year book API and4native count matrices match C,old3graphsRAWexact,current COMPLETED2010graphRAWexact actual game.208resolvedties,108phase clubs/3pairtables,396saved phase fixtures,111oldstage records unchanged.4financial years1792credits/all1506prior paid entries and quote facts preserved;rawFinance2/currentqualifying/108slot image match actual completed-qualifier snapshot. No game/process access in D readback. This is native returned-credit and matched-domain continuity,not independent whole-club cash-ledger replay or native individual-player award-history inspection.

New diagnostics only: reputation_rankinfo_reload_read.py(freshA),progress_read.py(finals),finals_save_read.py(B),annual_read.py(real4year publication),annual_save_read.py(C),reload_c_read.py(same-processC),qualifiers_read.py(new completed campaign);ReadSavedRankInfoBook.cs(actual controller file API);D check_save_d.py under its run. Existing actual d8c reader binaries reused with source/output hash checks. Legacy hardcoded3-year21-case load fixture MUST NOT be applied unchanged to4-year C/D. Preserve all failed experiments and strict historical before-image guards. Older reports' InputPins may legitimately refer to ordinary A/B/C as they were THEN;authenticate those via protected matching before-images,never pretend their CURRENT filenames still carry old hashes.

NEXT EXPLICIT RESUME: (1)inspect current process/readiness and agree next concrete test;no automatic restart. D reload is appropriate to prove active2010phase/396fixtures/4-year1792credits restoration (C reload had been before activation). Existing C reader is tied to C/gen2/epoch3/1506 and ordinary changed C;do NOT run it blindly on D. Derive from exact protected D+current receipts,with same-process gen3/epoch4 or agreed NEW-process fresh-generation semantics and precise two-word lifecycle rebind. (2)UI LEQ1current2010/11four ties vs09/10five now after completed draw,do not mark current side user-confirmed yet. (3)REQUIRED fresh-process NEW-career test on TEST_X54EXT,one country/small DB/standardJuly2007:unpublished constructor/initial-YEAR/book publication BEFORE first count book is still owned-tested ONLY. Agree closure/fresh launch,keep D. Check initial cohorts/source-year counts,save/load,and at least first qualifying progression. (4)Complete scope checks before marking goal achieved or planning release;no release/main merge authorized. Actual load/annual/full renewed qualifiers now proven,initial/new-career remains required.

## Current Q1 empty BEFORE scheduled draw /full2010 qualifiers requested - 3 December 2026

User checked after C reload: archive2009/10LEQ1 displays5 ties,but current2010/11 initially empty. USER SCREENSHOT explicitly says "Losowanie rozgrywek (Q1 - sciezka glowna) odbedzie sie9.7.2010". Current verified paused date is4July2010. Empty current pairs therefore reflect future scheduled draw,NOT an observed lost field or failed count restore. Do not mark current four-tie UI comparison PASS yet;it remains awaiting draw. Archive five-tie user confirmation stands. No new native mutation,patch,restart or speculative scheduling fix was made. Preliminary same current process-name poll matched FM23500/launcher23452;earlier source reads only,not an additional stage-memory trace.

USER STEP PENDING: preserve UEFA_ROUND_COUNTS_C.fm and holiday to4September2010,pause/no save at arrival. This will cover full NEW qualifying campaign under the installed dynamic count getter and annual-book reload;C remains short recovery point. Check all qualifying results/routes,current2010LEQ1 four resolved ties,three phases36clubs each/396 fixtures,all132 immutable count rows,old1506 credits unchanged plus actual new qualification/entry payments/TV frozen facts. Do not require old total1506 to remain the total after new phases;new payments are expected. If native calendar puts final legs later than target,inspect actual dates before asking for extension. At present no user holiday completion or next-phase result is claimed. New-career initial/constructor bridge still requires fresh-process trial after this campaign. Goal incomplete;no release/main merge or production/source database/active package changes.

## Actual C same-process reload PASS /gen2 epoch3 /132 counts1506 credits - 3 December 2026

User confirmed C loaded in same FM23500. Passive reputation_rankinfo_reload_c_read.py PASS: runs/reputation-rankinfo-reload-c-20261203-a/RESULT.json. Exact C physical name/path/hash/companion and all protected source inputs checked. Load phase7/inactive/result1/companion1,gen2,epoch3,token152224,date4July2010,watermark2909. Count ABI1,published phase2/result1/ACK1,serial3,kind1,generation2,epoch3/thread/token all match new load. Owner open,4year members,publication3 (previous annual2),zero pending state. Six installed branch destinations still exact compiled a116 native. All132 owner count rows EXACT authenticated saved C,including new2010LEQ1=4 vs09=5 vs08=8. Complete liveFinance2 EXACT C/1506 paid receipts and frozen prices/facts;no new payouts.

Actual LoadMonitor rebind semantics proven: preserved C image SourceEpoch2;actual restoredWorld4 differs ONLY at DWORD8 and136 (outer header,nested runtime epoch),both set to3 by exact production UefaPrivateLoadMonitor lines111-115. Reader authenticated compiled d8c source before reproducing only those two writes in LOCAL expected bytes;all other8227540 bytes EXACT,not broad diagnostic normalization. Full transport103888-byte count book similarly EXACT saved C except epoch DWORD12 rebound to3;all four graph payloads untouched. Restored raw image retained losslessly compressed and round-trip checked;SHA80e71b8811ef6fad5550ccfe11bc1de1bff0b5e99e35f62d89eeec0d6d7df060.34 reads/16632700bytes,zero diagnostic process writes/native calls. Historical J/A first-load helpers left unchanged;no weakened old guard or false gen1 expectation. This proves same-process generation advancement and four-year restore in actual FM,not just owned tests.

USER STEP PENDING: in LE/Fazy/Q1 compare current2010/11 four ties and archive2009/10 five ties;leave archive screen andpause/no save/no holiday. Last user-confirmed same-season/archive test had been before C reload;new current/archive UI remains unconfirmed. Then preserve C and test actual full qualifying2010 to4September2010 (not yet requested),since installed dynamic counts have been tested through2009league/KO/annual but not yet a full NEW qualifying campaign. Verify new phase activation/108 clubs/396 fixtures and new financial receipts while all old132 rows persist. Fresh-process NEW-career constructor/initial publication/save/load remains another REQUIRED check before goal completion. No release/main merge,source database or active package change;no individual-player award-history or independent bank-ledger replay claim.

## Matched Save C four-year book PASS /same-process C reload requested - 3 December 2026

User confirmed C saved. Protected C+physical hashed companion under runs/reputation-rankinfo-save-c-20261203-c/preserved, with PRESERVED.json/SUMMARY.json. C path J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_C.fm; SHA558c0551e9c11bb338a6ffa9bcb59474e6a50ed0059b7a6cdf4c311ebabc4470; companion1a0f39f5a3cd4f45e35967dbdf18732a59c22fcd4987f8d90c84c5d3774312ad. Date4July2010/131727544,sequence128,watermark2909,phase season2009;annual count book4years2007..2010. Source and preserved pair hashes reverified. A/B remain unchanged.

New reputation_rankinfo_annual_save_read.py and runtime/Reputation/ReadSavedRankInfoBook.cs verify exact actual d8c helper identity and matched C/domain/World4 before invoking ACTUAL UefaNativeRankInfoBookImage.Encode. Generic parser exports103888-byte four-year book. Authenticated retained native graph-count validator independently checks all4 exported graphs/count matrices equal actual annual2010 snapshot/132 native owner rows. First3 graph payloads RAW exact original protected J;new2010 graph RAW exact actual native current qualifying graph captured4July. All1506 financial records/quotes/facts and entire rawFinance2 EXACT B/annual snapshot;no new credits. Same career/world,all92 preexisting old-season stage records EXACT. Actual domain/financial fact validation passed. No process access in this save reader,no save/source database/package writes beyond new preserved evidence.

Closure adds19 REAL completed2009 qualifying stage records while retaining old92 unchanged (111 old-season records now). These newly materialized records correspond EXACTLY to all source2009 rounds retained in B: kind3/completed,correct cup/native stage and resolved actual participant order from Results sorted by Tie,TeamA/TeamB. Do not compare directly to round.Pairs,which legally retains negative winner/loser route tokens. This is native/managed coefficient closure archive retention,not duplicated new matches or altered outcomes. Initial save-c-a diagnostic incorrectly forbade additions;save-c-b then compared resolved UIDs to route tokens;both refused and before-producer copies retained. Final-c corrected ONLY diagnostic assumptions using exact old record equality + complete actual-source19-round membership;historical guards untouched. No production/source/native/package code changed.

USER STEP PENDING: load EXACT UEFA_ROUND_COUNTS_C.fm IN SAME FM23500,leave pause/no save/no holiday. Last load was A gen1/epoch2;annual publication now serial2/kind3/years4. C actual reload should advance load generation/epoch coherently (expectedgen2/epoch3),count control kind1/phase2/publication receipt4years and matching new load thread/token/epoch. Saved C SourceEpoch2 is expected: its raw restored transport may retain original epoch while running owner rebinds to new epoch;do not blindly equate saved image epoch with new live ownership. Derive a generation-aware passive saved-C reader from exact pinned sources;do NOT run unchanged first-load-only J/A helper or owned3-year21-case fixture. Require exact physical C path/hash/companion,restoredWorld4,all132 per-year counts/currentFinance2/past1506 receipts,no new payouts. Then UI LE Q1 current2010/11=4 vs archive2009/10=5 (and08/09=8),and new-career constructor/initial publication trial. Four-year C reload still unverified;no completion/release/main merge claim.

## Actual annual2010 count publication PASS /132 rows /Save C requested - 3 December 2026

User confirmed requested4July checkpoint. Passive reader confirms4July2010,date131727544,FM23500,exact AnnualRankInfo a116/d8c pair. runs/reputation-rankinfo-annual2010-20261203-a/RESULT.json with reputation_rankinfo_annual_read.py proves real native/managed annual bridge completed: CountHeader ABI1,phase2,result1,serial2,decision1,epoch2,token152224,generation1,kind3,103888-byte image,thread17896,4years2007..2010,writing0. Annual ABI2/enabled/phase2/inactive,gen1/epoch2/token match,source2009,target2010,events2904 (exact B watermark),decision3,result2AlreadyPrepared; duplicate later reset calls leave the same published book. Owner open,zero pending world/annual/thread,publication2 (previous1),4year members. This is actual native+managed annual publication,not merely owned fixture proof.

All99 old count rows EXACT before;all3 old staged25964-byte graph payloads RAW EXACT protected J. New33 count rows independently recomputed from staged2010 graph AND live native _qualifying2010 graph with the authenticated retained native graph validator; both match actual owner table.5 graph validations in total,not engine calls.2010 rows Q4/Q3/Q2/Q1: CL7/10/14/14;LE12/13/9/4;Conference24/30/49/22. Previous2009LEQ1 remains5,2008 remains8. Existing normal getters/canonical current2010/archive2009 UI still require direct user test;no per-getter tracing claimed.

LiveFinance2 RAW EXACT verified B finals snapshot:1506 previous credits/prices/frozen facts unchanged,no additional payment/repricing. Current phase runtime still completed2009 (normal:2010qualifying is prepared before next league-phase activation); no runtime last_error,enhanced/epoch2. Financial archive still3 years through2009,not prematurely initialized2010: no new phase/TV quote due at4July. Do not treat either legitimate phase/financial delay as a failed year rollover. Count/header/image/owner/current graph/status/financial pointer header/date stability checked.28 remote reads/8457120 bytes,zero game writes/native calls. Raw packet/ownerbook/currentgraph/four stagedgraphs/compressedFinance2/native validator logs retained. No production/source database/active package changes,no release/main merge.

NEXT USER STEP PENDING: Save As NEW UEFA_ROUND_COUNTS_C.fm (4July2010),preserve A/B,pause/no load/no holiday. Preserve/hash actual C+companion;reuse exact d8c ReadSavedAwards generic reader. Snapshot sporting/financial Season may still2009 until league-phase activation while Seeding has4 annual/qualifying years through2010;do not assume snapshot.Season==2010. Authenticate all1506 receipts and current native annual graph;build four graph book from C with actual d8c UefaNativeRankInfoBookImage or ReadHistoricalRankGraphs compiled against d8c (historical actual95 reader cannot load new helper identity blindly). Existing21-case RankInfoLoadChecks fixture hardcodes3years/last2009 during confirmation;do NOT run it unchanged on4-year C and misdiagnose as game failure. Next actual C reload needs generation-aware reader (same-process next load likely gen2/epoch3;count kind resets1,years4) and source/preserved C identity;keep historical first-load-only guard untouched. Then UI LE Q1 current2010/11=4 vs archive2009/10=5 (and08/09=8),save/load/annual persistence and fresh-career constructor/initial publication trial. Goal incomplete;fresh-career and later initial season/phase activation still unproven.

## Save B/complete finals matched PASS /annual2010 test requested - 3 December 2026

User confirmed B saved. Exact current a116/d8c binding checked; B and physical hashed companion preserved under runs/reputation-rankinfo-save-b-20261203-a/preserved with PRESERVED.json/SUMMARY.json. B path J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_B.fm; SHAfe1daf1f18c5405aed014f2f919f4e30d356d6db73fb638dd1d0cee9b9efae46; companion037599fc7582ae6d5a3ca2362b03ea2b291a390754813dffb50667c73fda6ac9.23May2010,date131727502,sequence124,watermark2904,same career/world as A. Source/native pair and preserved copies hashed stable before/after.

New reputation_rankinfo_finals_save_read.py reuses authenticated unchanged d8c ReadSavedAwards/owned rank-book/capture checker binaries,without recompiling production or weakening their pins. Actual matched companion/domain/financial-facts validation passed.18 current league/KO stage records completed,all pre2009 stage records and first2 finance years unchanged. Three qualifying graph payloads exact original J book;21 owned book-stage checks rerun;99 rows preserved.1506 credits501+503+502,all1290 prior complete paid records and prices retained byte-exact. SavedWorld4 Finance2 raw-exact latest live finals snapshot. Full savedWorld4 RAW EXACT actual post-save capture (no diagnostic differences at this point); existing10 capture checks/seven negative mutations pass. Zero game-memory writes/engine calls. These prove matched save/full domain/receipt continuity,not independent club cash-ledger replay or native individual-player award-history inspection.

USER STEP PENDING: preserve B and holiday to4July2010,pause/no save/no reload at arrival. Test actual native/managed annual count-book publication and new elimination plan. Expected old2007/08/09 graph-derived counts unchanged;2010 appended from its actual plan (do not guess from XML/current2009). Count control now may legitimately use annual kind3/new request serial/generation; load receipt still refers to last load. Do not compare whole CountHeader to frozen old load header or run first-load/finals-date helpers unchanged after rollover. Validate stable control published receipt/owner year membership/new sporting graph and all1506 previous credits,then matched new checkpoint if successful. FM23500/launcher23452;last confirmed23May2010,holiday status awaits user. No new-career constructor/initial publication proof yet. No production/source database/active package changes,no release/main merge;objective incomplete.

## Actual 2009/10 finals PASS /1506 credits /Save B requested - 3 December 2026

User confirmed23May after requested holiday. Passive read confirms23May2010/FM23500, same AnnualRankInfo a116/d8c pair. runs/reputation-rankinfo-finals-2010-20261203-a/RESULT.json and reputation_rankinfo_progress_read.py authenticate exact build/map/source binding. Runtime configured/setup success,last_error0,world enhanced/epoch2,phase season2009; all three completed-stage masks63,all23 KO ties per cup completed,positive final winners CL1759/UEL992/Conference967. These are native runtime completion/winner checks,not independent individual-award/history or entire score-ledger proof.

Count control unchanged from actual A fresh reload; owner published same epoch/token and all99 immutable rows2007/08/09 EXACT initial book,including08UELQ1=8 vs09UELQ1=5. LiveFinance2 same enabled modern owner/active pointer/epoch,no pending work. All10 financial groups frozen in each year,all due rows paid,unique context keys.2007=501,2008=503,2009=502 credits,total1506,new216. Both old complete years raw-exact; every one of prior1290 paid8-int records (including currency/base quotes) unchanged. Stable before/after count/status/knockout/owner/finance/date checks. Losslessly compressed finance2 snapshot and exact count-book/KO buffers retained in run.27 reads/16366208bytes,zero diagnostic game writes or native calls. This is native receipt continuity,NOT independent bank-ledger replay, full managed sporting/financial replay or native player-award validation; matched save validation next.

USER STEP PENDING: Save As NEW UEFA_ROUND_COUNTS_B.fm (23May2010),preserve A,pause/no load/no holiday. Once replied,preserve/hash B+matched companion,decode with exact d8c reader (existing save-a-c/reader is generic ReadSavedAwards compiled against d8c; reuse only after output/receipt pin checks). Authenticate full domain/World4/financial facts,compare rawFinance2 to latest finals snapshot and every prior paid record,complete three graph book and all original years. Do not run first-load date/unchangedJ live reader or save-a helper unchanged on progressed B: those intentionally require4Sep2009/rawJ sections. Then rollover to4July2010 for real annual publication/appending2010 while all2007-09 counts stay unchanged;keep B as short recovery point. New-career initial/constructor trial remains after annual. No production/source database/active package changes,no release/main merge;goal incomplete.

## RESUMED / protected A fresh-process reload PASS - 3 December 2026

User asked next plan, explicitly requested launcher startup and confirmed loaded. This resumes authorized work after the prior stop. AnnualRankInfo launcher23452 opened after verifying every original package file except the legitimately user-modified ini/config; exact A/native/helper/deployment/proof/outer manifest/RC hashes checked. FM23500 fresh process uses expected shared runtime/game/fm.exe. No production code, package binary or source database changed. Prior FM13656 was already absent; it was not killed/restarted by the agent. Goal remains incomplete; tool automatic status was previously paused and is user-controlled.

Actual A fresh-process reload PASS: runs/reputation-rankinfo-reload-a-fresh-20261203-a/RESULT.json plus native/RESULT.json. New reputation_rankinfo_reload_read.py authenticates preserved A pair and all six decoded section bytes against protected J BEFORE reuse of the unchanged, historically pinned first-load reader. Actual load path J:/FM08dev/Dane/games/UEFA_ROUND_COUNTS_A.fm verified before/after; correct .fm SHAe7c8c444e8c0a86326ff206d1aa3a467f0e633074f681309dd6d15829c655c08 and companion54d4f017a8f2950313a48e0f510c80da64b0adfa1ab1fa991c411e4bb1026722. LoadABI5/phase7/inactive/result1/companion1, generation1,epoch2,token152224,date4September2009,watermark2271; count header ABI1/published phase2/result1/gen1/epoch2/token/thread agree. All99 owner rows, complete restoredWorld4 and liveFinance2 EXACT original J/A;1290 credits501+503+286 preserved, no extra payouts. Actual six branch destinations and retained YEAR chain match the compiled a116 native. No process writes or native calls by diagnostics.

Fresh-process semantics matter: generation1 is correct in a NEW process; do not require it to exceed generation1 in the prior PID. The derived reader explicitly refuses using the original first-load checker for a second load in the SAME old process. It leaves all original reader/source/hash guards unchanged. Earlier user-confirmed same-process reload before stop still has no separate passive snapshot proof; this fresh reload is now verified instead. User-observed five-versus-eight LE Q1 UI switching had passed before this restart; no new UI-switch proof claimed here.

NEXT USER STEP PENDING: preserve A and set holiday to23May2010, pause/no save at arrival. Check three completed cups, yearly immutable count book, financial archive continuity and errors under the new module. If a failure/stall, retain process for passive read, no guard bypass/hotpatch. Then checkpoint and rollover to4July2010 for actual annual append, followed by new-career constructor/initial publication tests. No release/main merge or completion claim. Last confirmed state4September2009; do not infer holiday started/completed until user/progress evidence.

## USER REQUESTED SESSION STOP / actual count-load, archive UI and Save A PASS - 3 December 2026

USER explicitly requested: "zapisz podsumowanie sesji, chwilowo konczymy". Stop implementation and live diagnostics after saving this checkpoint. Continuing objective remains INCOMPLETE; get_goal confirmed PAUSED. No release/main merge. Earlier reload question is superseded by the stop; user then supplied a late reply confirming A loaded and paused. Record that confirmation but do NOT treat it as authorization to resume work. No live read of the reloaded A was performed after the stop. Leave FM/launcher as the user left them; do not close/restart them automatically.

This session reached real FM: exact separately built AnnualRankInfo launcher opened with explicit user agreement, PID12828; FM13656, shared runtime/game/fm.exe. Package binaries/manifest pins verified before launch; native a11696743a96a9ecc5cbba55d3dacd3307561e941f40f001e94efbffaf67e4dd and helper d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df. Private package path remains J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo\FmLauncher.exe. Existing c398 QueryTrace native unchanged. User settings ini/config changed normally when GUI opened; do not falsely require the original prelaunch settings hashes. Native/helper/deployment/runtime proof/outer manifest/RC hashes remain unchanged and verified on session save.

First real count startup/load PASS: runs/reputation-rankinfo-live-j-20261203-a/RESULT.json. Exact six installed branch destinations plus retained YEAR guard/Calls.year and result1 verified, count/load receipts agree, completed phase7. Actual99 immutable count-owner rows for2007/08/09 match independently reconstructed J. Current2009UELQ1=5, archive2008UELQ1=8, currentConferenceQ1=23. Restored8227540 World4 and liveFinance2 EXACT protected J, all1290 unique returned-credit archive entries501+503+286. User confirmed UI LE Q1 has five ties for2009/10 and eight for2008/09, both switch correctly; repeated passive read after navigation also passed, evidence reputation-rankinfo-live-j-after-archive-20261203-a. No diagnostic game-memory writes, engine calls or hotpatch. This is actual first load and user-observed current/archive UI proof, NOT comprehensive getter tracing or archive stress proof.

New Save A PASS: J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_A.fm; SHAe7c8c444e8c0a86326ff206d1aa3a467f0e633074f681309dd6d15829c655c08. Companion .fm08-uefa/e7c8...uefa SHA54d4f017a8f2950313a48e0f510c80da64b0adfa1ab1fa991c411e4bb1026722. Fully preserved under runs/reputation-rankinfo-save-a-20261203-c/preserved, with PRESERVED.json and SUMMARY.json. Exact d8c controller reader authenticated native-save/companion pair/domain; all six saved sections byte-exact protected J; all previous stage state, three complete qualifying graphs and1290 complete payment entries unchanged. Source save/preserved copy hashes reverified. Date4September2009/token152224,sequence101/revision71710848-7d44-413c-8d36-08bed2883fe1,watermark2271. Unchanged state correctly retains sequence/revision: actual PublishNativeCheckpoint updates current only when section content differs. No fabricated progress event.

Capture comparison MUST remain precise: live raw World4 differs from saved image at nine bytes within SIX diagnostic DWORDs at offsets76,80,92,96,100,104 (entry_calls,last_uid,entries[3],completion_calls); saved22/99000001/1/1/1/27 versus live0s after restore. Full headers and epoch2 match; all other bytes identical. Actual d8c UefaNativeWorld4Image.Read validates live context and its LogicalSha256 exactly matches saved883041cba440289c1d8e64d76771eb431434e3f116e866ab8f43c6538f7c9d03. Existing ProjectFromVerifiedPrevious deliberately reuses original checkpoint when sporting/financial logical identity is unchanged. This is NOT a raw whole-capture equality claim. RankInfoSavedCaptureChecks.cs:10 owned checks, seven outside-diagnostic mutations refused (last_stage,error,stage-mask,UID,qualifying,finance header/payment-area). All six saved sections remain RAW exact, including finance; no weakened game/source guard. Existing RankInfoLoadChecks recompiled earlier against d8c reran21 owned stage/readback/ACK checks and exported complete77924-byte three-season book; all graph payloads exact previous reconstruction. That owned check is not a second actual FM load.

New source helpers: reputation_rankinfo_save_read.py and runtime/Reputation/RankInfoSavedCaptureChecks.cs. No production source/native/package code changed during actual J/save checks. Initial save-check-a incorrectly assumed sequence must increase, then b incorrectly assumed raw diagnostic counters must equal after restore; both refused and are preserved with before-producer copies. Final-c corrected the test assumptions using exact pinned production publisher/logical-image behavior and narrower positive/negative checks, never changing a historic input pin. Keep those failed runs. Current helper script is pinned in final-c; preserve its before-image before any later edit.

FINAL USER STATE: A was confirmed reloaded in same FM and paused AFTER stop request; no additional save or holiday requested. Still needs passive verification. Last verified first-load receipt generation1/epoch2; after reloading A legitimate generation/epoch change is expected. Current reputation_rankinfo_live_read.py is intentionally FIRST-LOAD-only (hardcoded generation1 and protected-J restoration), so it must NOT simply be run on the next loaded A and interpreted as a game failure. Next explicit resume: poll process/path/actual pending load control read-only; implement/verify a derived reload reader tied to exact A and previous receipt, requiring newer coherent load/count generation/epoch and all99 counts plus1290 credits (no relaxed historical pin). Confirm no extra payouts and current/archive switching. Then annual transition and new-career constructor/initial publication trials, preserving checkpoint A/J. Goal still incomplete; no release acceptance, global reputation clamp, old-career migration or native individual-award/cash-ledger replay claim.

## Actual current/archive UI comparison PASS - 3 December 2026

User confirmed "zgadza sie" for LE Q1 current2009/10 five ties versus archive2008/09 eight ties, after loading protected-J copy under AnnualRankInfo. Repeat passive read after archive navigation PASS: runs/reputation-rankinfo-live-j-after-archive-20261203-a/RESULT.json. Same completed load/count receipts and exact99 immutable owner rows/8227540 restoredWorld4/liveFinance2/1290 credits remain unchanged. No writes or native calls by reader. This adds user-observed UI navigation proof; repeat snapshot alone is not per-call getter tracing or full archive-lifetime stress proof.

NEXT USER STEP PENDING: Save As NEW UEFA_ROUND_COUNTS_A.fm; preserve UEFA_ROUND_COUNTS_J_20261203.fm; pause/no reload/no holiday until the new .fm plus hashed companion is preserved and verified using exact new d8c helper. Then same-process reload, compare current/archive and count-book epoch/receipts/1290 credits. Do not reuse the initial live reader blindly after second load: generation/epoch change legitimately and its current first-load-only assertions intentionally refuse. FM13656/launcher12828 remain open. No source database/active package/native code edits, no release merge; objective incomplete.

## FIRST ACTUAL FM LOAD PASS / annual count book - 3 December 2026

User explicitly agreed test and requested launcher startup, then confirmed loaded. Exact complete AnnualRankInfo package files reverified before opening launcher12828; visible FM08 Extended window responding. User clicked GRAJ and loaded the prepared protected-J copy. FM13656 uses shared runtime/game/fm.exe. No hotpatch, source database edit, release/main merge or old-package replacement.

Passive live read PASS: runs/reputation-rankinfo-live-j-20261203-a/RESULT.json (reputation_rankinfo_live_read.py). Actual six installed branch destinations plus retained YEAR guard/Calls.year chain and install_result1 match exact compiled a116 native. Count/load receipt epoch/token/thread/generation agree; load phase7 completed. All99 count-owner rows for2007/2008/2009 exactly match independent protected-J reconstruction: archived2008UELQ1=8, current2009UELQ1=5, currentConferenceQ1=23. Raw8227540 World4 and live Finance2 exactly match protected J; all1290 unique returned-credit archive entries501+503+286 preserved. Actual date4September2009.32 remote reads/16408165 bytes;zero game writes/engine calls. This proves first actual startup/install/load and immutable year-book restoration, NOT every getter execution, UI archive switching, independent club cash-ledger replay, future annual mutation or new-career admission.

USER STEP PENDING: in LE/Fazy/Q1 compare current2009/10 five ties and archive2008/09 eight ties, leave archive screen and pause/no save/no holiday. Next passively verify archive mutation/admission and retained world/credits. If blocked leave process untouched for readout; never force continuation or bypass guards. Then save/load and annual/new-career tests. Existing long-range goal incomplete; no count-fix release acceptance yet. User controls automatic paused-goal resumption; authorized work continues in current turns.

## RESUMED / complete annual-count candidate ready for agreed FM trial - 3 December 2026

User explicitly resumed: "dobrz ekontynuunuj co trtzeba". Earlier stop is superseded. Continuing objective remains incomplete. Tool goal was still paused on resume; only the user can resume automatic goal turns. Authorized current-turn work continued. No FM/launcher launched, no live-process memory access, no active package replacement, no release/main merge. Process-name poll found no fm/FmLauncher. Do not start FM until the fresh-process test is agreed.

Actual managed AnnualMonitor now stages the complete book after atomic PublishNextWorld4Annual and before decision3. It retains the committed checkpoint across the narrow native phase2/count-plan pending window, without recapturing source, rerolling RNG or republishing. Stage/readback/length validation precede ACK-last. Same observer handles load and initial/annual plans. Managed sources: Controller, AnnualMonitor, LoadMonitor, Program plus two new book/load classes; complete131-source helper d8c5e75091e42a553f837deb87a8d08b665a64424fbf65af99cee2813dff68df.

Fresh-constructor admission is implemented with bounded TLS and an unpublished owner pin. Actual constructor D805B0 is RET12; only its own clear call D80949 and exact warmer calls D6C94F/D6C976 qualify. Initial YEAR has a one-shot permit from the existing verified initial predicate, bound to manager/receiver/all arguments; its own clear return D64998 and RET16 D64AEA are independently pinned. Domestic COMP clear/year calls retain stock behavior. Normal queries remain closed without canonical published metadata. No generic constructor/load passthrough. Installer checks seven sites, installs six new branches/trampolines, and reuses the existing YEAR hook through Calls.year. New native a11696743a96a9ecc5cbba55d3dacd3307561e941f40f001e94efbffaf67e4dd includes all current plan/constructor/initial-YEAR changes;58 parent COFFs byte-exact,2 recompiled,12 added count objects. Old f19 DLL is superseded evidence only, not current candidate.

Evidence under FM08-Database-Workbench/runs: reputation-rankinfo-managed-plan-20261203-b (managed stage53, load21, existing barriers14 with1290 credits,7 actual changed Load4 owned scenarios); reputation-rankinfo-annual-pending-20261203-a (13 actual AnnualMonitor post-publication fixture checks, not whole native annual execution); reputation-rankinfo-constructor-20261203-d (six cases31/51/31/24/28/28, owned ABI fixtures); reputation-rankinfo-install-20261203-d (393 checks,245 mutation refusals,six trampolines); reputation-rankinfo-native-adapter-20261203-d (68); reputation-rankinfo-plan-20261203-b (27/18/20); reputation-rankinfo-hookup-native-20261203-d (complete native BUILD); reputation-rankinfo-full-pair-20261203-b (83 stage,1150 scope,2115 finance plus managed policy/money/barriers); reputation-rankinfo-package-20261203-a (actual copied GUI package parser, seed/native JSON, season constructors, finance policy and catalog PASS); reputation-rankinfo-candidate-binding-20261203-a (actual compiled symbol/export/input binding PASS, no process access). Before-images preserved under managed-plan-before,constructor-before,initial-year-before. Historical pin guards remain strict. Initial failed/report-only producer runs retained; use final evidence above.

Separate coherent GUI: J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-AnnualRankInfo\FmLauncher.exe. Native/helper paired, deployment/runtime proof/outer manifest/RC hashes updated, old metadata preserved under ANCESTRY. Passive getter QueryTrace is not double-installed; existing reputation/awards observers stay chained. Rules ac3b4127 and source DB83f62a99 unchanged. Original c398 QueryTrace sibling and shared runtime were reverified unchanged by package producer. This is a private candidate, NOT a release or actual FM proof.

Exact test copy: J:\FM08dev\Dane\games\UEFA_ROUND_COUNTS_J_20261203.fm, from PROTECTED J, date4September2009/token152224. Save SHA4eed0afee5c5fec927926ef63e8c4c2a7ce2a029d78583dc3d7b00f68f64a9e2; companion07b39e02392be9a6fe701014bd596c076c73f3f86172996241899f9ea1b40593 at .fm08-uefa/<saveSHA>.uefa, existing companion accepted ONLY if exact. No normal J overwritten. Three authentic books/99 rows;2008UELQ1=8,2009UELQ1=5,2009ConferenceQ1=23;1290 credits501+503+286. Never substitute current graph for all historical years.

NEXT: agree fresh-process FM trial, then open ONLY AnnualRankInfo launcher and load the exact test copy, pause/no save/no holiday. Passive reputation_rankinfo_live_read.py --package <AnnualRankInfo> --output <NEW run> --pid <FM> verifies exact installed branches, existing YEAR chain, load/count receipts, all99 actual owner rows, raw World4 and Finance2,1290 credits; it never calls exports or writes process memory. Its binding-only mode already passed; actual live path is NOT executed/proven yet. It does not claim per-getter execution tracing, UI navigation, or independent bank-ledger replay. Then inspect current2009 vs archive2008 in UI, save/load, annual rollover and new-career checks. Unpublished constructor/initial annual timing and actual native patch/rollback remain real-FM test requirements. Do not mark the goal complete, repair inflated old careers, clamp global reputation, or merge release/main.

## USER REQUESTED SESSION STOP / native hookup + initial annual bridge - 3 December 2026

USER explicitly requested: "zapisz sesje, konczymy na ten moment". Stop implementation after saving this checkpoint; pause the continuing goal, do not mark complete. Previous goal turn PROGRESS (dispatch/startup candidate); this turn PROGRESS (production frame/resolver, real PrivateInstall hookup and initial/annual native publication bridge). No FM or launcher launched, no live-memory read/write, no active package replacement, no release/main merge. Protected J and original c398 QueryTrace native reverified unchanged by session-save script. No user in-game step pending until a concrete coherent package is ready and fresh-process test is agreed.

Production ReputationRankInfoNative.c/h now binds actual current lookup C21500 at DATABASE1B1ECD0, already-loaded archive via root slot1B1FAB8+3514, token1911160, CountControl and actual ModernLoad4. Resolver runs ONLY under Binding's owner lease, performs no D80AA0 materialization, catches only its own resolver faults, and validates before/after frame. Ordinary queries are denied during held WORLD/ANNUAL scopes and root teardown; exact native warmer remains separately scoped. Stable published metadata is readable at load phase7 before release. Completed classic load is stock only when matching closed count/load receipts agree. No Runtime.state_lock across FM callbacks.

Owned production-adapter tests: runs/reputation-rankinfo-native-adapter-20261203-b/RESULT.json,68 checks PASS. Actual adapter/dispatch uses owned token/root/current lookup fixtures:2008UELQ1=8,2009UELQ1=5, closed/writing/foreign-token refusal before invalid receiver/root, resolver-own fault releases lease, real WORLD/ANNUAL owner-kind/thread/generation checks, published phase7, matching classic retirement and rejection of false companion. Fixed FM addresses compile but were NOT executed. Original C21500 body not replayed. First adapter-a was before phase0 plan-scope support; authenticated before-image recovered with exact SHA including correct LF bytes, not a weakened old pin guard.

Actual Fm08UefaPrivateInstall.c is conditionally integrated with FM08_PRIVATE_RANKINFO: six-site original preflight before parent patches; native_prepare configures same Runtime/Calls/Dispatch and five trampolines; existing D648F0 annual guard original target now routes through Calls.year using existing code+336 trampoline; commit adds only five new getter/lifecycle branches. Existing awards and reputation observers remain chained by the retained wrapper, passive getter QueryTrace is not double-installed. Original base source f7af1377 preserved under hookup-before. A separate native DLL compiled successfully BEFORE the later plan-bridge edits: runs/reputation-rankinfo-hookup-native-20261203-b/BUILD.json, SHA f19af061e09f2bbb083ffe3e40ba3b2f7c18ddde8eb9de9fe6accab6938584d4;58 parent COFFs byte-exact,2 recompiled (PrivateInstall/Load4),11 new count objects. Native module is NOT packaged, installed, or a ready FM trial.

Baseline Load4 source09654972 before-image reproduces ALL34 parent COFF sections' runtime bytes/relocations and113 symbols, except explicitly nonruntime timestamp/layout, discardable CodeView S_OBJNAME object OUTPUT path/length and its removed .chks64 debug entry. Exact first comparison refused, retained under hookup-native-a. Corrected comparison validates CodeView object-name record and compiler record, all other section bytes/relocations/symbols, and rejects4 mutations (code/data/relocation/symbol). BASELINE_COFF.json retained in final-b. This is runtime-object ancestry agreement, NOT byte-exact complete COFF identity. Original award receipt pins PrivateInstall f7af; it did NOT pin unchanged Load4, hence this explicit reproducibility proof. Never overwrite the old parent object.

NEW after that DLL build: Count Runtime plan_begin/prepare/complete/cancel and Owner.resume_annual implemented. Native initial wrapper closes before actual annual helper; exposes book request after native preparation; requires complete book ACK/publication before selectors. Native annual wrapper closes before helper, handles ALREADY_PREPARED by same-thread zero-reader resume of UNCHANGED book/64-byte header/image (no request serial exposed), otherwise prepares request and requires publication before returning to old reset. Count kind2=initial WORLD,kind3=ANNUAL; phase0/1 held frame support added. Missing ACK or attempted historical count rewrite stays closed. Source and before-images preserved under hookup-native-b/*.before-plan and PrivateInstall.before-plans.c.

Native plan checks: runs/reputation-rankinfo-plan-20261203-a/RESULT.json, cases27/18/20 checks PASS. Uses authentic protected-J graphs: initial publication2007+2008, append2009 preserving2008Q1=8 while2009Q1=5; missing ACK refuses; independently valid altered2008 graph/counts refuses historical rewrite; already-prepared cancellation restores entire64-byte header and staged image and read readiness. These are actual count runtime/owner tests, NOT full sporting annual/reset executions. No finances/results/awards/source database edited.

IMPORTANT CURRENT BUILD LIMIT: f19 DLL predates plan_begin/prepare/complete/cancel source edits. Current native sources have only the focused plan and adapter-b checks, NOT a rebuilt combined DLL. hookup_build.py still references adapter-a and will intentionally refuse current source pins. Next update its evidence to current adapter-b/plan-a after validating current inputs; preserve old producer before edits. Old adapter/installer evidence source pins require their authenticated before-images (Owner/Runtime under hookup-native-b/*.before-plan, Native.c.before-plan verified exact). Do not weaken historical guards or claim f19 contains new plan hooks.

NEXT ON EXPLICIT RESUME: (1) implement managed annual/initial book staging in UefaPrivateAnnualMonitor via current count control, after atomic PublishNextWorld4Annual and BEFORE native decision3; use the complete published domain, exact annual generation/epoch/token/thread, stage/readback/ACK-last. Native plan_prepare executes immediately after annual helper phase2; account for this narrow pending-control window without redoing RNG/publication. No managed annual staging exists yet. UefaPrivateController currently arms rank-info for loads ONLY. UefaPrivateInitialMonitor.cs does not exist: the same AnnualMonitor handles request.Initial. (2) finish/prove fresh-constructor admission: unpublished initial native D77BA0 can run before count book exists; do NOT add generic passthrough/guess canonical context. Original D805B0 calls D77BA0 atD80944; single direct D6C930 warmer caller isD70CD5. Full warmer ignores outputs; normal getters do not. (3) rebuild paired native/controller, check existing load/current/archive/annual/exception invariants and all packaging manifests; create separate GUI package. (4) agree fresh-process FM protected-J test, retain1290 credits, compare current2009 vs archive2008, then save/load/rollover/new-career tests. No release/main merge; objective incomplete.

## Typed getter dispatch and startup installer candidate PASS - 3 December 2026

Goal ACTIVE/incomplete. Previous turn PROGRESS (typed lifecycle wrappers); this turn PROGRESS (actual getter dispatch candidate, root-teardown refusal, LastError preservation and pinned startup installer). No FM/launcher launched, no live memory access/write, no active package replacement, no release/main merge. Process-name poll found no fm/FmLauncher. Protected J pair and existing c398 QueryTrace native remain byte-exact. Count projection is STILL NOT installed or ready for a user FM trial.

ReputationRankInfoDispatch.c/h configures the SAME owner as Calls; actual fastcall entry captures its own return address. Only exact D6C94F/D6C976 warmer calls inside the existing attested mutation scope bypass projection. Normal requests use Query ABI2, Binding and canonical snapshot callback; a closed world/teardown frame refuses BEFORE an unsupported-index stock fallback too. Root teardown reader admission is now explicitly false, preventing our resolver from touching partially destroyed DATABASE state. Full original native exception propagation and original LastError across post-validation/lease release are retained. The explicit-caller core is an unexported owned-test seam, not a remote/hotattach interface. The actual canonical native callback/held-frame adapter is still required; test callbacks are not production attestation.

Final dispatch evidence:runs/reputation-rankinfo-dispatch-20261203-c/RESULT.json. Nine updated mutation-gate scenarios pass, including root destructor callbacks refusing ordinary queries on an invalid pointer before snapshot/original access. Dispatch has525 checks/66 current+archive rows across all3 cups: original cached D73AE0/DA5BA0, BYTE index aliases, unchanged14 noncount bytes, actual protected-J UEL2008Q1=8 versus2009Q1=5, native exceptions releasing lease, classic stock fallback, closed-frame refusal including invalid row11, and ONLY exact warmer bypass. These are owned x86 checks, not a live FM lifetime or full simulator proof. Initial dispatch-a macro collision in nested test mains was preserved and fixed via a test-only RANKINFO_GATE_MAIN name; b passed523 checks, c adds closed-frame invalid-index regression. Do not weaken the old historical pin guards.

New ReputationRankInfoInstall.c/h + pinned RankInfoSites.h implement a fresh-start-only installer candidate. Six original32-byte sites are authenticated: getter D73AE0; lookup D80AA0; archive replacement DAE620; cache clear D77BA0; root destructor DB8650; YEAR D648F0. Five whole-instruction non-relative trampolines use lengths5,8,9,5,7 and RX memory. YEAR is NOT patched a second time: caller must supply existing code+336 trampoline and route the existing annual guard's original target through Calls.year. Prepare binds runtime/Calls/Dispatch before publication; commit rechecks all five new sites, refuses a passive getter trace already installed, writes only those five branches and attempts original-byte/protection rollback on failure. Suspended-launch failure must abort, never resume a partially installed process. This installer has NOT yet been invoked by PrivateInstall or an FM process.

Final installer evidence:runs/reputation-rankinfo-install-20261203-b/RESULT.json. MSVC x86 /W4 /WX compile/link passes.321 owned checks verify mapped pinned PE headers,196 original-byte/vtable mutation refusals, exact whole-prefix trampoline bytes/continuations and untouched output on invalid builder arguments. Non-FM EXE preparation/commit refuse before runtime owner configuration. Actual FM VirtualProtect/patch/rollback and parent installer YEAR chaining remain untested. Initial producer comparison stopped before build on Windows CRLF versus LF; corrected text comparison retains exact ASCII content and instruction checks. First installer-a compiled dispatch-b; FINAL-b compiles current dispatch-c. Parent package/native sources were not rebuilt or replaced.

NEXT concrete integration: implement native canonical current C21500/already-loaded root+3514 resolver UNDER the owner lease and trusted frame from count-control/load thread. No D80AA0 materialization in getter, no Runtime.state_lock across native callbacks, no arbitrary constructor passthrough. Wire prepare/preflight/commit into a derived PrivateInstall using the existing YEAR hook; compile actual Load4 with FM08_PRIVATE_RANKINFO. Complete authenticated initial-career and annual book publication before asking for user tests. Then build/preflight ONE coherent separate native/controller/GUI package, agree a fresh-process trial on protected J, inspect2009 current versus2008 archive and preserve1290 credits. Current source-only installer/dispatch must never be copied into the old GUI package alone.

## Typed native mutation wrappers / nested getter admission PASS - 3 December 2026

Goal ACTIVE/incomplete. Previous turn PROGRESS (actual controller/Load4 integration); this turn PROGRESS (native ABI-typed lookup/replace/cache/year/teardown wrappers, real archive setter execution, nested write-owner query support). No processes launched/accessed, no active package/runtime replacement and no actual hook installation. Count projection is not yet usable in a real FM trial; do not ask the user to test an unprepared candidate.

ReputationRankInfoGate.c/h is a bounded64-depth TLS writer scope, separate from Runtime.state_lock. Stable modern mutation closes/drains owner readers then explicitly enters writer phase4. Nested operations on the same immutable API/frame borrow that scope; only the outer successful exit reopens the unchanged book. WORLD/ANNUAL scopes can borrow an already closed, same-thread, zero-reader native boundary, proven through owner_mutation_ready. Their exits do NOT reopen the external boundary. World token may change during deserialization; epoch/thread/held-kind still must match. A real native adapter must attest these frames; owned callbacks are not that production attestation.

New owner_start_archive explicitly distinguishes draining from actively executing writer phase4. Only that writer thread may obtain owner_enter_writer, including through the production Binding adapter BEFORE any receiver access. It can select immutable old/current-year counts while synchronous native mutation callbacks reenter the getter; other readers and writers remain excluded. Year-specific/native outputs still use the original cached D73AE0 and two-byte count projection. This avoids both a global worker disable and holding any owner/Runtime lock across FM callbacks.

Successful root teardown retires the count book to inactive phase3 without inventing a new Runtime epoch. A later actual new world can advance normally. Native mutation exception/context change poisons owned archive scope to phase5: no ordinary OR writer reads and no in-place begin_world, so a partially destroyed object cannot become readable again after an outer finally. Existing cookie release remains possible. Production must use its hold/abort transport and fresh process after such native failure; no automatic recovery or fallback to stale metadata.

ReputationRankInfoCalls.c/h provides ABI-typed native wrapper entry functions for D80AA0 lookup(RET4), DAE620 replace(RET4), D77BA0 cache clear(RET0), DB8650 teardown(RET0), and D648F0 original year/reset path(RET16). Calls preserve complete original EAX return and Win32 LastError across bookkeeping. Original exceptions propagate through finally with count admission closed. A returning hold callback cannot produce false success (the adapter waits permanently); owned tests use a raising callback. Configure is single-shot before startup patching. These wrappers are not installed yet. D648F0 is already intercepted by the existing annual guard; the new YEAR wrapper must replace that guard's ORIGINAL trampoline target, not add a competing hook at the same address.

Warming exception is limited to exact D6C94F/D6C976 call sites, and only on an active same-thread mutation scope or attested held WORLD/ANNUAL frame. D6B978 and arbitrary callers are not admitted. No generic phase4 passthrough or archive materialization. Normal nonwarm getter reads during writer phase4 still require canonical current/already-loaded archive binding; unpublished constructor receivers only qualify for the proven stock warmer path. Actual startup/new-career constructor attestation remains pending.

Final evidence:runs/reputation-rankinfo-gate-20261203-c/{RESULT,PREFLIGHT,ORIGINAL}.json. Full ORIGINAL DAE620 bytes execute in owned x86 (indirect native destructor callback before root+3514 pointer publication), together with original cached D73AE0 and DA5BA0 for real owner-bound nested year reads. Nine scenarios PASS: normal nested YEAR->LOOKUP->CLEAR/REPLACE and teardown; worker reader drained before mutation; original exception after pointer replacement; same-thread reader reentrancy refuses before any original; borrowed world; borrowed annual; changed frame refuses/poisons; classic untouched originals; nesting limit64 unwinds without reopening. EAX/LastError, 2009UELQ1=5 nested reads, same-thread phase4 access, reader exclusion, root retirement, destructor ordering and failure closure checked. Other original lookup/year/clear/teardown functions are owned fixtures, NOT full FM function executions. No actual archive loader/reset/body or live lifetime exclusion claim.

Initial-a compiler failure was a macro local-name collision; preserved Calls source before rename to native_result. Initial-b warnings were test-only potentially uninitialized locals; preserved before zero-init/bounded file read. Final-c passes all cases. Parent load-c inputs authenticate against the preserved gate-before source for changed Owner.c/h; historical guards stay intact. Current candidate controller hash remains0fa1cb40..., but native owner/gate sources advanced and must be rebuilt into the eventual paired module.

NEXT PRIORITY remains actual hookup: implement native frame/canonical resolver and getter dispatch, fresh-start preflight/install for the five mutation boundaries plus D73AE0 getter, reuse the existing annual reset hook, configure count runtime/calls before any patch, and retain native hold/abort. Then wire authenticated new-career/annual book publication through existing held monitor boundaries, compile/preflight a separate coherent native/controller/GUI package, and agree the protected-J test. Current c398 QueryTrace package must not be modified or hotpatched. No release/main merge.

## Actual controller and Load4 count-book integration PASS - 3 December 2026

Goal ACTIVE/incomplete. Previous turn PROGRESS (guarded scopes and complete book); this turn PROGRESS (wired actual managed/native load boundary, full131-source controller build, classic interlude retirement). No FM or launcher launched, no active package/runtime files changed, no release/main merge. Current new sources alone must NOT be copied into an old package: the new controller requires the paired native export/feature, and the startup installer still must configure it.

Actual UefaPrivateLoadMonitor/Controller/Program sources were independently checked byte-exact against the actual95 frozen controller BEFORE changes; before-images saved in runs/reputation-rankinfo-load-before-20261203-a. New UefaPrivateRankInfoLoad and the proven UefaNativeRankInfoBookImage are now production source files. Schema3 Program explicitly arms annualRankInfo; Controller requires the native rank-info export and passes the load observer to LoadMonitor. Phase5 performs existing physical companion/domain/world/token/date validation while the native source stays write-locked, then stages all seasons, reads back the image, and writes stage ACK last. Reply to existing native finish is only AFTER staging. Phase7 requires the native publication receipt before coefficient readiness/session adoption. Legacy callers without the new explicit flag retain their old load behavior. No sidecar schema, saved awards/credits or source database changes.

Native ReputationRankInfoRuntime.c/h adds one bounded process-lifetime count owner and64-byte-header cold staging channel plus max301 full graphs. New functions do not call FM; runtime_configure must be called once by the FRESH installer before threads run (NOT wired yet). Actual Fm08UefaPrivateLoad4.c has FM08_PRIVATE_RANKINFO compile-time integration: close/drain count readers BEFORE FinancialWorld begin/Runtime reset; request book after actual native token/date exist; publish only after managed phase5 ACK and BEFORE native finish/coefficient callbacks/release. Missing configure returns load-230 before reset; missing ACK or invalid packet returns load-232 without restore completion/session retain. Same-thread reentrant guard aborts immediately; another reader drains through the provided bounded yield callback. No hot allocation/RNG/FM call in the query path.

Classic interlude issue addressed: leaving a count owner pending on a completed classic load would bind its writer forever to that load thread. New owner_finish_classic retires the pending world writer into closed/inactive phase3 (no counts admitted), clears pending thread/token/year membership, and permits the next strictly newer world on another thread. Native load_classic is invoked at actual Load4 classic completion before phase6. The book remains unavailable in classic mode; this does not project modern counts into classic competitions.

Full131-source controller compiled from exact129 frozen95 sources with ONLY three selected source changes plus two new files. Candidate helper SHA2560fa1cb40c35b3edb58546906bc5d4d35576057a3afb5321f6ada5a8bf8ea9428. Native-only expansion reused this build only after all131 current selected source hashes, every compiled output and all baseline compiler/reference inputs matched. It is an isolated build under runs/reputation-rankinfo-load-20261203-c/controller, NOT a packaged/accepted launcher. GUI/native pair/startup/getter projection are still pending.

Final load-c evidence:runs/reputation-rankinfo-load-20261203-c/{RESULT,PREFLIGHT}.json. Actual managed stage observer21 checks: image/readback/ACK-last, receipt confirmation, refusal for expired hold, foreign token/thread and missing receipt; all actual J graphs/payload preserved. Existing managed save/load barrier14 checks still pass with1290 native receipts and durable journal/coefficient hold. Actual changed Load4 and count runtime execute seven owned x86 cases with mock sporting/archive/runtime owner: success; missing stage ACK; foreign packet token; absent startup configure; self-held reader refusal BEFORE reset; worker read drained BEFORE reset; EXT->classic(worker thread)->EXT(main thread). Success checks count readiness four times before native load release; classic sequence checks eight times across two modern loads. All tests use SAME actual J token152224/date131662070(4September2009), not the legacy mock date. Finance buffer remains byte-exact to the protected J fixture. Case6 confirms three closures and a subsequent modern load on a different thread after classic retirement.

Initial-a compilation stopped at test-only potentially uninitialized pin; source/log preserved before explicit zero initialization. First-b passed six cases but retained the old mock date; before-expanded preserves that source and helper. Final-c uses actual shared date/token and the additional classic threaded sequence. Old source/hash guards are not weakened. Native sporting/archive deserialization remains an explicit mock in these checks; do NOT call this actual FM restoration or whole cash-ledger proof.

NEXT: native fresh-start installer must configure this runtime and install the real getter + lifecycle protections for D80AA0/DAE620 archive exchange and DB8650 teardown. Implement authenticated new-career/annual publication through the same complete-book format; no getter archive materialization. Bind exact held D6C930 cache-warming contexts without blanket load passthrough. Then compile/coherently preflight separate native/controller/GUI package, and agree fresh-process FM test using PROTECTED J; check2009current and2008archive before holiday. No user in-game step is required until that concrete package is ready.

## Guarded receiver admission, archive drain and complete year-book transport - 3 December 2026

Goal remains ACTIVE/incomplete. Previous goal turn was PROGRESS (BYTE index/J three-year reconstruction); this turn is PROGRESS (real pre-receiver read lease, canonical binding adapter, archive drain and actual-controller/native publication format). No FM/FmLauncher process was found at the start; no game, launcher or package was started, changed, rebuilt or installed. Do not claim production hook/lifecycle integration or ask the user to test an unprepared candidate.

Query API is now ABI2: acquire(context,receiver,scope) runs inside its finally BEFORE Query reads ANY COMP UID/year/vtable. ABI1 refuses rather than calling an incompatible callback. New Binding.c/h obtains owner_enter BEFORE the first receiver byte, converts the same lease via owner_select to a specific immutable year, then asks the canonical snapshot callback (same current/already-loaded archive layout as PickerNative). Unsupported UID releases before stock passthrough. The query still preserves signed BYTE indexing/raw original argument, AL/RET12/nullability and count-only two-byte projection. Production must supply the actual native snapshot under the same lease; owned snapshots are NOT actual archive admission proof.

Owner now supports year-independent read leases and same-world begin_archive/finish_archive. Archive close drains existing readers and rejects new ones; it cannot publish/rewrite the count book. Already admitted readers can select their year and finish during drain. Pending mutation is bound to the initiating thread; a foreign writer cannot replace, publish or reopen it. begin_world cannot supersede a pending archive mutation. No owner/Runtime lock is held across the original getter. Native boundaries MUST honor READY before mutating; REENTRANT must abort/unwind, not wait on itself. External native boundary wrappers and nested native writer handling remain pending, so these APIs do not yet protect any actual FM free/reset.

Final scope-c checks: original query966; BYTE27,648 cases/123,113 checks; owner671 plus48,004 worker checks/16,000 leases/8 threads; passive trace4,373 checks/12 CPU comparisons. New scoped real-owner adapter773 checks includes99 rows from protected J's 2007/08/09 books, PAGE_NOACCESS receiver while uninitialized/closed/classic/invalid/ABI1, exception release, same-thread reentrancy, another thread blocked until a reader drains, foreign writer refusal, annual append and epoch replacement. Open-owner invalid receiver AV propagates to the owned caller and still releases the guard. This is not a blanket invalid-pointer safety promise. Evidence:runs/reputation-rankinfo-scope-20261203-c/{RESULT,PREFLIGHT}.json. Initial-a failed compilation on a test-only name conflict; preserved source before rename. First-b passed768 checks and is preserved under before-expanded; final-c adds five guard/AV checks. Frozen pre-ABI2 sources are under reputation-rankinfo-scope-before-20261203-a. Older source-pin guards correctly refuse changed current sources; final scope producer explicitly authenticates old hashes against those before-images instead of weakening the historical guards.

NEW cold publication format:32-byte RKBK/ABI1 header (magic,ABI,bytes,epoch,token,years,first,last), followed by complete consecutive 25,964-byte qualifying graphs. Native ReputationRankInfoBook.c/h verifies framing/world/year bounds and delegates all graph/count validation/publication to the existing owner/builder. Missing, duplicate, reordered or malformed seasons must refuse; no current-year graph substituted for history. Managed candidate UefaNativeRankInfoBookImage.cs lives in Workbench/runtime/Reputation and uses actual UefaDomainCodec.Validate plus existing qualifying Encode/Read, with token binding. It is an ephemeral transport image, NOT a new companion schema. Neither source has yet been wired into an active launcher/controller/load monitor.

Actual95 controller cross-language test PASS: protected J, real token152224, owned transport epoch7, three years/77,924 bytes. Managed11 checks including six invalid domain/world variants; native70 checks/21 malformed packet refusals; all99 rows exactly equal the independent prior J reconstruction. Graph payload EXACT previous qualifying-book.bin, full transport SHA256255d57e83e628f900602494e2ee537ca627e59196c22b3bdab8595455c180a5f. Old years unchanged: UEL2008Q1=8, UEL2009Q1=5, Conference2009Q1=23. Evidence:runs/reputation-rankinfo-book-20261203-a/RESULT.json. No save/database/award/reputation/credit writes.

NEXT PRIORITY: wire the candidate book channel into authenticated managed new/load/annual holds, and native entry/real lifecycle boundaries (load reset, annual changes, D80AA0/DAE620 archive exchange and DB8650 teardown). Reuse canonical native roots, never materialize archives from the getter. Proven D6C930 cache warming needs only the exact admitted held load/constructor context, not blanket phase4 passthrough. Keep native hold/abort on unsupported modern state. Build a separate coherent native/controller/GUI package, preflight it fully, then agree a fresh-process trial with protected J and verify current2009 + archived2008 before holiday. No release/main merge. Full objective remains unchanged; do not broaden into global reputation clamps or suppress normal annual changes.

## Season-specific round counts: active goal and BYTE-index fix — 3 December 2026

User explicitly requested the continuing implementation goal; create_goal succeeded and goal is ACTIVE/incomplete. No release/main merge. Next agreed in-game source is the PROTECTED J (4 September 2009), not the overwritten normal save. Current process poll found no fm/FmLauncher; do not automatically start/reload a game before the candidate package is concrete and the fresh-process test is agreed.

Protected J was decoded with the retained actual95 controller and independently checked by the existing native graph validator: 3 authentic yearly graphs/99 count rows. 2008 has five differences from frozen XML; 2009 has only UEL Q1 5 instead of 6 and Conference Q1 23 instead of 24. Archived 2008 UEL Q1 remains 8; never replace every year with the current graph. Evidence: runs/reputation-rankinfo-j-history-20261203-a/RESULT.json and qualifying-book.bin (SHA256 2c5cb5821bc551940d0bedce77db316438198d504eb0a6c6f3f94bfb3e48cf50). No save or package writes.

ReputationRankInfoQuery.c now uses signed LOW BYTE of row index; original raw integer is still forwarded unchanged. Cached maximum-only ignores the index, as original D73AE0 does. Unsupported signed-byte rows preserve stock passthrough. Old candidate missed high-byte aliases used by actual native consumers. BEFORE sources/harness preserved in runs/reputation-rankinfo-byte-before-20261203-a. Original BYTE array getter found uniquely at 0x50E1A0 and executed with original cached D73AE0 and DA5BA0 in owned x86. 27,648 cases/123,113 checks PASS, 660 high-byte valid row aliases, all 10,032 granted leases released. Same new cases reproduce 19,938 failed checks with the frozen OLD candidate. Both frozen baseline and updated legacy harness pass 966 checks. Evidence: runs/reputation-rankinfo-byte-20261203-b/RESULT.json. Earlier-a is intermediate only; use final-b and preserved old sources when assessing historical hashes. Never weaken a stale historical source-pin guard.

Current shared harness now models BYTE indexing and tests invalid aliases 267/384 instead of valid 256/257. Current owner regression passes 671 owner + 48,004 worker checks/16,000 leases/8 threads; current passive trace regression passes 4,373 checks and 12 CPU comparisons. Evidence: runs/reputation-rankinfo-byte-regressions-20261203-a/RESULT.json. No current/native package was rebuilt or installed; count projection is STILL NOT in the game.

Integration must reuse the existing PickerNative canonical current lookup C21500 and already-loaded archive root *(1B1FAB8)+3514; never call D80AA0 from a getter to materialize an archive. D80AA0 may construct/read archive, then DAE620 destroys the OLD archive via vtable[0] at DAE631 BEFORE storing the new pointer at DAE637 (original raw disassembly retained in byte-delivery/ARCHIVE_REPLACEMENT.json). DB8650 also destroys the held archive on root teardown; inspect/pin that boundary before integration. Pointer/epoch comparisons alone do not keep objects alive. Count lease must cover original getter and all reset/free/year/archive replacement boundaries. Acquire a world read guard BEFORE reading receiver UID/year (current isolated query reads these before its year-specific acquire); do not claim the existing year lease solves this outer lifetime window.

Retained whole D6C930 cache-warmer test (runs/reputation-rankinfo-warm-owned-20261202-a) proves only captured load-thread D6C94F/D6C976 calls ignore returned rows and AL. Consider ONLY that exact held load/constructor context for stock warming before book publication; NOT blanket load-phase passthrough. D6B900 and D6C8C0 really consume counts. Real managed historical book publication, pre-reset/drain gates including archive exchange, canonical admission, new-career/annual hooks and native hold/abort transport remain pending. Do not install the isolated query alone.

Latest prior tested checkpoint K is protected under runs/reputation-diagnostic-save-k-20261202-readback-a: 6 June 2010, 1506 credits (501+503+502), all old1290 unchanged; same-process reload and all three award histories were confirmed by user. Latest H/J/K evidence supersedes the older Cold-G top card below. This task did not infer new live-game state or repeat holidays.

## Cold G PASS / actual getter windows / normal annual arithmetic - 2 December2026

User confirmed G loaded. QueryTrace freshFM14316/launcher11028 actualstartup observer installresult1 and exactE9->compiledentry confirmed;currentdate23May2009. Dedicated cold-G reader verifies exactnewc398build/map/sourceancestry (59oldobjectsunchanged),originalreputationstore/RET4 andexactobserverentry. Oldgenericreputationreader correctlyREFUSEDnewbuildstatus BEFOREprocessaccess;itwasnotweakened. Newdedicatedreader verifiescurrentbindingthenusesunchangedbinaryringdecoder. Observer0accepted/0refused/losses duringload. Full8227540restoredWorld4 EXACTprotectedG;currentenabledFinancialWorld2 owner==active4,epochheld,pending0,live8163136Finance2 EXACTG. All1004credits (501+503),26canonicalreputations,34KOdefinitions,33semanticcache rows andqualgraph preserved. Historicalcachepadding notidentity. Rawrestore/finance retainedlosslessly compressedandroundtripchecked. ActualpathJ:/FM08dev/Dane/games/UEFA_REPUTATION_DIAG_G.fm,loadABI5/gen1/phase7/inactive/result1/companion1/watermark1936. Evidence:runs/reputation-query-trace-cold-g-20261202-a/RESULT.json and reputation_query_trace_cold_g.py. No cashledger replay or countprojection claim.

Actualgettertrace has155deduplicated contexts/29883selectedhits,zero busy/refused/fault/changed/capacity/exhausted;BUT32768-probe contextbudget reached once inphase7,so NOTuniversalcompletecapture. Retainedloadphase4 ACTIVE shows sixwindows:3UEFAcups x years2007/2008,each11rowcalls(returnD6C976)plus1maximum-onlycall(returnD6C94F),all onloadthread. Maximum-onlynativeindexmaybegarbageandmustnotbeinterpretedasrowaddress. Currentphase7callsfromD6B946(max)/D6B978(rows)dominatepausedrendering. Rawreceiver/vtable/year observations areNOTcanonicalarchive-registration or pastlifetimeproof;no historicalreceiverdereferenced. Nativecontainercomparisonrecords currentnumericpointerequality only. Evidence:runs/reputation-query-trace-live-20261202-a/RESULT.json and reputation-query-context-classification-20261202-a/RESULT.json. Currentbudgetfastpathwon'tcapturelaterqueriesuntilscalarloadcontextchanges;do notclaimannualquerycoveragefromnextholiday. Reputationobserver hasitsownfresh8192ring andisnotlimitedbythiscounter.

IndependentnormalannualD734C0 arithmeticPASS:23,732originalx86checks include3,690targetcases,all10001oldvaluesfororiginalthird/quarterupdatebranches,and16actual18June2008requests. Retainedfirstseasonaccepted4072ring+rolloverprefix independentlyreconstructall20leagueUID11reputationsbeforethefirstannualsetter;min4842/max9161. PreservedmatchedFcompletedtableUID11/year2007contains20rows;eachactualrequestbyte60 equalsqualificationkey+1. All16requests areconsecutive50..65/one thread/date,13decreases+3increases,exactrequestedwords. Formula target=trunc(min+(max-min)*clamp((N-position+1)*100/N-15,10,90)*EXACTbinary32(0.01));originalx87trunc112F26Cexecuted,not guessedrounding. Increaseold+trunc((target-old)/3);decreaseold-trunc((old-target)/4). Liverpool9161->8891 islegitimate andpreserved. Fourabsentsetters haveNOinferredreason. OriginaltargetD73664..D736E1 andup/downarithmeticruninownedmemory;fullD734C0list/eligibilitycallbacksNOTexecuted. OnlyrelativetruncCALL andsevenactualconstantoperandsrelocated;firstincorrectexpectedoperandcount8refusedbeforeexecutionandpreserved,finalmultisetguards7actualoperands. Evidence:runs/reputation-annual-adjustment-20261202-a/{RESULT,RAW}.json,checks.log and reputation_annual_adjustment_checks.py/AnnualReputationTargetChecks.c. NoFMcalls/writes ornormalgrowthsuppression.

User asked ONEholidayfromGto4July2009,preserveG,pause/noSave/noReload;awaitreply. Lastpassivedatepollstill23May2009. Do notstart/reload/restart/hotpatchautomatically. Nextreadactualsecondrolloverreputations/annualplan/1004creditcontinuity,thenprotectnewHifneeded. Countowner/querycandidate remainsNOTinstalled;mustsupportloadphase4historicalyearbookpublication/archiveadmissionandrealhold/lifecycle. Existingfiveannualcountdifferencesremainpending,oldstage migration andactualvirtualspecificmatchmode/materialization remainopen. FullgoalACTIVE/incomplete;currentturnPROGRESScomplete951publications/Gcoldrestore/actualquerywindows/annualarithmetic,notblocked.

## All951 match publications / protected G / QueryTrace launch - 2 December2026

Actual unchanged95 controller LoadMatchedSave+DomainCodec and ValidateAllClosureReceipts independently replay protected F's first closed2007season. Frozen SourceFull64372bytes and nativeArchive50416bytes/hash d49ffa92... reproduce complete coverage/actual dates/ledger;original producer guards remain active. New pure consumer additionally refuses15 malformed wire packets. All951actual UEFA matches (420qualification,396league,135mainKO) bind to EXACTLY ONE accepted native7E245B publication for EACH TEAM/date:1902unique keys/events,no missing or duplicate. No guessed XML/scheduled dates or new calendar process reads. Rawaccepted4072ring decodedindependently andlossfree;excluded national teams are outside scope. This is date+TEAMUID binding,not independent native matchID/all-domestic coverage or replay of RNG/scores. Evidence:runs/reputation-all-match-publications-20261202-a/{RESULT,MULTIPLICITY,closed/RESULT}.json,originalscorearchive/sourceFull and actual-controller reader build/sourcepins.

G appeared on disk while the user question was pending; exact pair protected BEFORE restart. Actual95matched decode PASS:23May2009,career7a3c321b,phase2008,sequence82,watermark1936,capture[5,8235508,0,43,2,1936,1,0]. Save cc2ccb8497a2fa20998e2698b1b9d5b007e6f4772f252a5a8e19ef88366e5f23;companion b644d05d6fe0b0a87c14d6ae7a7dca791cdb86ebb855c8ec75c2ee0b00316316. Full8227540saved image EXACTheldlivecapture;currentfinance/qualgraph match secondfinals proof,all788previouspaidrows exact,total1004credits (501+503),108phaseentrants and26currentreputations exact. Native credit archive is not an independent bankledger replay. Evidence:runs/reputation-diagnostic-save-g-20261202-a/{PRESERVED,SUMMARY}.json and preserved correct.fm08-uefa pair. G fresh-process restoration remains PENDING.

User explicitly confirmed BOTH FM andlauncher closed and authorized QueryTrace. Get-Process confirmed nofm/FmLauncher;prepared58filemanifest/buildinputs/Gpair rechecked exact. New QueryTrace GUI OPENED,PID11028,not the old Diagnostics copy. Path:Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace/FmLauncher.exe. ActualFMstartup/hook/load stillpending;do not claim successfulFM install from GUI opening. UseraskedGRAJ->existingUEFA_REPUTATION_DIAG_G.fm->pause,noSave/noHoliday/noNewCareer;awaitreply andvalidate actualentry/trace/load/1004archive before further usersteps. Newc398native observesgetterqueries ONLY;no annualcountowner/projection linked,source/rules/policies unchanged. Do notreopenanotherFM or hotpatch. Evidence:runs/reputation-query-trace-launch-20261202-a/PREFLIGHT.json.

GoalACTIVE/incomplete;previousgoalturnPROGRESS originalmatch-sideinput83627checks,thisturnPROGRESS complete951publications/Gpreservation and authorized newdiagnosticGUI. No blocker audit;actualcount/lifecycleintegration,oldstage migration,and actualvirtualspecificmatchmode/materialization remainopen. AnnualD734C0 source/formula investigation ongoing:16observed requests at18June2008,one thread/consecutive50..65;their byte60 positions match preserved20club tableUID11. Do notyetclaim wholefunction/nativeformula replay or infer reasons for four absent setters.

## Match-side reputation input proved outside FM - 2 December2026

Original 6D8D20 home slice6D90E7..6D9155 and away6D91BD..6D9237 run in owned x86 storage with exact original D8FE80 TEAM getter and402E90 first-team getter. Only original relative CALL addresses are relocated;the final club-list callback returns an owned first-team object. 20,902cases/83,627checks PASS:all reputations0..10000 for each first-team side,plus signed-short edge cases for types1/2 and parent values. For TEAM.type0,match-side+28 receives TEAM+70 exactly. Nonzero types use max(own reputation,trunc(parent-first-team reputation/4));signed truncation and the original branch/callback multiplicity are verified. Only side+28 differs from the poisoned side image;both TEAM images remain exact. No RNG or FM call/write.

Static exact-PE consumer slices separately bind GAME_MATCH6D4E40 calls to B54570 at6D4E99/6D4EA4. B54570 reads both match sides+28 atB5460C/B54611 and compares a difference1750. Together with the already pinned GAME_MATCH+14 quick callback, this establishes a direct reputation input to quick-simulation calculations,not merely indirect virtual-player strength. It does NOT replay the complete simulator,prove the mode/lineup of a specific completed fixture,or attribute its score solely to reputation. No simulator/reputation/source values were changed.

Evidence:runs/reputation-match-reputation-input-20261202-a/{RESULT,RAW}.json,checks.log;reputation_match_input_checks.py and MatchReputationInputChecks.c. Initial consumer-slice boundary mistake refused BEFORE output/native execution and is retained under reputation-match-input-preflight-refusal-20261202-a;corrected boundaries were independently disassembled from original function entries. Existing virtual-materialization arithmetic820088checks and roster/quick-routing17208checks remain scoped;no stale rotating-cache CA assigned.

Current goal ACTIVE/incomplete. ProtectedF788credits and second actual completedseason1004credits are already verified;G save remains PENDING at last filesystem check. Do not infer this latest F user reply confirms G. FM25464/launcher8976 remain unchanged;QueryTrace sibling is prepared but NOT opened. Await protected/matchedG then explicit user closure before any new diagnostic process. Five annual root-count metadata corrections and actual production lifecycle/hold integration remain pending;no old-career migration or global reputation clamp.

## Passive getter-query diagnostic package prepared - 2 December2026

NEW separate QueryTrace GUI sibling is prepared and ACTUAL GUI package/catalog preflight PASS:
J:\FM08dev\Launcher_ReputationRankings_DEV_20261202_01\FM08-Extended-Launcher-X54-ReputationRankings-QueryTrace\FmLauncher.exe.
It has NOT been opened and FM has NOT been restarted. CurrentDiagnostics8976/FM25464 andsharedruntime arebyteexactbefore/afterpreparation. Gsave/request remainsPENDING;lastverifiedFM23May2009. Do notswitch/reload/restartwithoutuserconfirmation andprotect/matchedverifyGfirst. ExistingF/D/E protectedpairsremainavailable.

Modulec398c8a1c848e9714278759fd80369e631443d0cfe759b1828985160e08ed34f derivesfromactive1acaae27 parent:59COFFobjectsbyteexact,onlyPrivateInstall recompiled and2traceobjects added. Actualcontroller95/rulesac3b/sourceDB83f6/resources/EFA/XML/policies remainexact. NOannualcountprojection/countowner included. Newstartupwrapperpreflights original32D73AE0bytes andACTUAL_COMP+284vtabletargetbeforeexistinginstaller,then adds ONLYpassivegetterentry5-bytebranch. Freshstartupguard46checks PASS:all32originalbytemutations+4vtablemutationsrefuse,ownnonFMEXEstartuprefuses. SuccessfulFMVirtualProtect/rollback/startup notyettested. No hotattach endpoint. Failedstartup MUSTaborttheownedlaunch,notresumeapartiallyinstalledprocess.

Trace entry replaysexactoriginal83EC205355 (subESP20,pushEBX,pushEBP),thenD73AE5. OwnedoriginalcachedD73AE0/DA5BA0andtracecomparison4373checks+966retainedquerychecks PASS.12comparisons preserveRET12/fullreturnregisters/flags/DF/LastError/x87/XMM/MXCSR andcalleroutputs,includingdisabled/max-only/nullablemax. OriginalgetterAV stillpropagates afterobserverisolatesitsownreadfault. FullXMLmisspath NOTexecuted. First-a/WXshadowedtestvariablefailure retained; renamedlocalcpu_mode withoutchangingnativeguards/warnings,final-bpasses.

Fixed trace393296bytes:80-byteheader+4096samples96bytes. Hash/de-dup key records rawgeneration/phase/active/loadthread/loadepoch/token/thread/caller/receiver/UID/year/type/vtable/index/argumentshape/cacheflags. Dates andcachefields areobservations,notcanonicaladmission. Allowsgeneration0/year0/constructor-like type0 onpurpose. Per-scalar-contextbudget32768thenassemblyfastpathskipsdiagnosticC/FXSAVEuntilgeneration/phase/activechanges. Busy/capacity/fault/changed/quotalimits explicit;nounboundedlogging/allocation/RNG/fileIOinentry. Fourtightownedworkers4000attempts:1442selected,2558nonblockingbusy drops;all1442retainedhitsbound,notcompletecaptureorFMperformanceproof. Recordversion=2*hits;bounded64-probehashposition/duplicatekeys/counters validatedindependently. Decoder10malformedrefusals PASS. Initialdecodernegativefixture usedbusy-offset52insteadrecords48 andfaileditsownexpectation;beforeproducerretained,-bcorrectstestoffsetwithoutweakeningdecoder.

Newreputation_rankinfo_trace_read.py validatesactualDLLSHA,sourcepins,generatedinstaller,export/map/buildRVA,actualinstalledresult1 andE9destinationbefore readingliveexport. Header/raw/header+DATE/loadframestabilityrequired. It nevercallsexports/dereferenceshistoricalreceiverpointers. Build-onlybindingPASS(noFMaccess);actualroottraceDATA RV A39584160/entry246640 recorded. Per-recordOriginalActualCompvtablematch is NOT canonical/past-timeidentity proof. Actualearlyload/constructorcallcontexts remainPENDINGuserfreshtrial.

Exactnative/controller/policyregressionsPASS:83stage/1150scope/2115financeplusmanagedpolicy/money/savebarriers. Derivedpairchecker intentionallyREMOVEDoldbaselinerecopyloop:neveroverwriteauthenticatedderivedCOFFobjects. Newnativebuild verifiedunchangedbefore/afterchecks. Packagekeepssame58parentfileswithnewancestry/native/proof/metadata,sharedruntimeuntouched;ReputationRefusalDiagnostics.Build correctlypointstonewbuildsofuturepassivereadersbindnewDLL/map. NoG/replaysavecopy/databasewrite/release/merge/UIlaunch. Evidence:runs/reputation-rankinfo-trace-{owned-20261202-b,install-owned-20261202-a,decode-20261202-b,native-20261202-a,binding-20261202-a,pair-20261202-a,package-20261202-a}.

CurrentturnPROGRESS(passiveentry/CPU/quota/decoder/nativepair/GUIcandidate),notblocked. GoalACTIVE/incomplete. Nextprotect/checkGwhenuserconfirms,thenasktoclosecurrentFM+launcherbeforeopeningthisconcretediagnosticcopy. Actualcountowner/lifecycle/yearpublication/holdintegration,oldstage migration andvirtualspecificmatchmode/materialization remainopen. Thisdiagnostic isneededtolearnnativequerywindowsbeforeenablingcountprojection;do notadvertisecountsasfixedorclaimactualFMhooksuccessfromownedtests.

## Second actual full-season reputation PASS - 2 December2026

Passive currentdate read found23May2009 FM25464 evenbeforeuserholidayconfirmation. Fourindependentreaders thenverified stable samepauseddate131661966:acceptedobserver/refusalring/native34KO+33rootcache/current26canonicalclubvalues. No gamecalls/writes. All15mainKOstages completed;allthreeactualfinalpairs andfinalseatranks0/1 verified. Observer4147acceptedentries,no acceptedoverwrite/busy/exhaustion;all659receiverchains continuous,first1443exactSeptemberprefix. All26targetchains startatprotectedMay2008finalvalues andendatcurrentcanonicalvalues.19new/reworkedclubsrange[-13,+4]versusapprovedsourceandpriorMayfinals. Examples:Iberia3994,Atert1999,Sabah4491,Riga4498,Pafos5504,Astana5487. Sourcevalues andnormalgrowth preserved;noUIDclamps.

Exactly 5 whole-cup podium setter requests occur in this entire second-season trace, ALL on 20 May 2009 (date from events), ALL bound to actual final roles and exact original thresholds/formulas. UCL: Paris Saint-Germain (868),9426->9569; Milan (1099),8856->8970. UEL: Olympique Marseille (866),7764->7823; Newcastle United (688),7731->7757. Conference: FC Copenhagen (505),6943->7048. Conference winner Manchester United (680) has8493>=8000threshold,so absence of setter agrees with the original branch and last native final-match publication. Club names independently checked against the retained source overview CSV. There are NO qualifier/nonfinal podium requests. Do not require6settercalls when one winner already exceeds the threshold.

CurrentliveFinancialWorld2 EXACTlaststablecapturedWorld4finance. Entireold2007financialyear27120bytes remainsEXACTprotectedF. All788oldpaidrecords unchanged. Completed2008yearhas503credits=108entry+179qualification+108ranking+108TV;old2007year501,combined1004. Bothfrozengroupmasks1023,allpaidcompositeidentitiesunique. No awardcountsassumedfrompriortrial(twoadditionalqualifyingcreditsversusfirstseason). Thisisreturned-creditarchiveproof,notindependentwhole-clubbankbalance replay. Nativequalifying2008graph stillbyteexactF;newfullsnapshot andcurrentfinance retained. Evidence:runs/reputation-diagnostic-second-finals-20261202-a/{SECOND_FINALS_PASS,COMPLETED_KO,observer/RESULT,accepted-chains/RESULT,refusals/RESULT}.json plusnative-world4.bin/current-finance2.bin.

Excluded1304attempts allhavereason2(vtablemismatch);onlylast128samplesretained,1176olderidentitiesunavailable. Thislimitsuniversaltraceclaims,not acceptedchaincontinuity. Existingrootcache stillmatchesfrozen2007XML;fiveannualcountdifferencesremain. Nativeannualcountowner/querycandidate notinstalled. Actualvirtualmaterialization/specificmatchmode,oldserializedstage migration andnewsecondseasoncoldsave persistence stillOPEN. Firstfixedseasonandsecondactualseason nowpasspodium/targetreputation checks;fullgoal remainsACTIVE/incomplete.

SeparatelargechangeC610C1isNOTUEFApodium. OriginalC61080prologue/callbytes proveitssetterraw_stack[7] carriesitsoriginalsignedshortdelta;outerreturn86816A mapscall868165from8680C0. All3actualentries satisfy clamp(old+signeddelta,1,10000):Hull6655058+0,NottinghamForest6926988-1048=5940,Stoke7215307+0. OTHER_NATIVE_ROUTE_PASS.json pinsoriginalPE/R5andrawentryrecords. Thisisargument/clamp agreement,notfullC99A00policyexecution orindependentproofwhytheeventfired;do notlabel/suppressalllargechangesorclaimrelegation solelyfromthissnapshot. C61080sourcealsohaslarge-changeclubECflag,butitslivestorewasnotinstrumented. Preservethisroute.

UseraskedNEWUEFA_REPUTATION_DIAG_G.fm at23May2009,pause/noReload/noHoliday,preserveF;awaitreplythenpreserve/matcheddecode1004credits/currentframe/reputations. Do notrestart/reload/replaceactivepackageautomatically. CurrentturnPROGRESS(actualsecondfullseason/1004archive+distinctnativeadderroute). OfflineearlyrankinfoquerydiagnosticisPLANNED,notsomethingalreadyinstalled/prepared. Needactualconstructor/loadquerywindowevidencebeforeturningonprojection;realnativehold/lifecycleintegration remainspending.

## Annual rank-info lifetime owner in owned x86 - 2 December2026

NewReputationRankInfoOwner.c/h implements a real immutablecountbook/leaseowner,stillNOTinstalled. Owner allocation29912bytes covers301yearrows/256simultaneousleases. Publish consumes complete authenticated immutablequalifyinggraphs,validates viaexistingproductiongraph/countbuilder outsideownerlock,then atomicallycopiescountrows. Hotacquire/check/release uses shortSRWlocking,never holds Runtime.state_lock orownlock acrossoriginalFMgetter. Binaryyearlookup,copied11rowcounts,process-unique64bitcookieacrossinstances/generations,threadbinding,epoch/token/publicationbinding;no hotownerC allocation.

begin_world closesnewadmission BEFORE resetpermission. READY1 permits caller'sreset/publication;DRAINING2 means anotherthreadstillholdsolddata;REENTRANT-2 means thisthreadholdsareadandMUSTabort/unwind ratherthanwaitonitself. Heldoldlease remainsvalid duringdrain;oldcountbook is not replaced until everylease finishes. Newworldepochsaremonotonic. Same-worldannualpublication must preserveallhistoricalrows andmayappendonlyoneconsecutivenewseason;nooldyearrewrite/drop. Invalidpublication leavesadmissionclosed andoldbookunchanged. Caller must externallyunpublish/joinallusersbeforedestroy;production canretainthesmallownerforprocesslifetime.

Finalownedtest:671ownerchecks+966retainedoriginalgetterchecks+48004workerchecks PASS.8threads/16000leases;separateheldworkerprovesDRAINING whilemaincannotpublish/releaseanotherthread'slease,thenREADYafterrelease. Realownercallbacks wrapactualoriginalcachedD73AE0/DA5BA0ownedcode for66historicalrows,exactly5countchanges. Realqueryexceptionreleasesownerlease. Tests includeforeignownerswithsameepoch/token/counts,cookieforgery/doublerelease/stalescope,256-capacityrefusal,invalid/reordered/dropped/rewritten/jumpedannualhistory,pub/serialoverflow,UINT_MAXepoch andsameobjectreuse. Graphinputbytesremainexact. OwnerHotAllocations0 counts instrumentedownerCcalloc only,NOTWin32internals/wholeFM. Overflowmutations occurONLYinownedteststorage. Evidence:runs/reputation-rankinfo-owner-20261202-a/{RESULT.json,checks.log};nativeAnnualRankInfo/ReputationRankInfoOwner.c/h,RankInfoOwnerChecks.c andWorkbench/reputation_rankinfo_owner_checks.py.

CRITICAL integrationfinding:existing Runtime.c explicitly forbidsholding itsrecursive state_lock during originalnativecallbacks/workers. Reusingthatlock for getterlifetimewouldriskdeadlock. Existingmodernload4 beginsactive/generation BEFORE owner.begin/runtime.begin_world;these native boundaries must close/drain the newowner BEFORE actualdeserialization/reset,notjustcompareepochsafterwards. Actualarchive/constructorquerywindows stillneedclassification beforeactivatingprojection;do not inventfresh-loadpassthrough or claimcanonical pointers exist duringeveryconstructor. Realcanonicalresolver/new/load/annualhooks,authenticatedmanagedhistoricalbookpublication andexistingnativehold/aborttransport remainPENDING. Ownedleaseproof doesnotpreventunhookedFMreset/free onitsown. Existingcountquerycandidate MUSTNOTbeinstalledwithoutthoseboundaries. No globalworkerdeactivation,nativecallbackunderlock or sourceclamp introduced.

PreviousgoalturnPROGRESS(query966);currentturnPROGRESS(realowner671+48004workerchecks). CurrentFM25464/launcher8976 remainunchanged;lastdateconfirmed4September2008. User'sONEholidayto23May2009 preservingFstillpending;noautomaticrestart/reload/holiday. F788creditcheckpoint remainsprotected. GoalACTIVE/incomplete;oldserializedstage migration andactualvirtualmaterialization/specificmatchmode remainopen. Next independentwork:explicitload/annualadapterandearlyquerywindowdiagnosticpreparation,then fresh-process test onlywithuserapprovalaftercurrenttest.

## Isolated native annual rank-info query candidate - 2 December2026

ReputationRankInfoQuery.c/h is NEW isolated code,not installed or added to the active build. It wraps a caller-supplied original D73AE0 getter only inside an externally acquired lifecycle lease. Return1 publishes successful modern output;0 requires unchanged original passthrough (original notcalled);-1 REQUIRES native hold/abort transport,never fallback to stale metadata. A real lease owner/production admission/hook/transport is stillPENDING. Merely checking epoch before/after is explicitly NOT accepted as implementing that lease.

The candidate admits only exact0..10 row indices and conventional max-only requests;fullinteger aliases/negative rows/unrelated UIDs/classic modes preserve native passthrough. For modern requests,checks exact canonical current/already-loadedarchive COMP pointer,vtable,UID,D8year,type21/22,nonzeroepoch/token/lease andheldyear-specific11countrows. Historicalreceiver must be older than canonicalcurrentyear. Rechecks the supplied heldscope after originalexecution. Originalnullableargument pattern remains exact;originalsuccess is AL,not fullEAX. Modern native refusal or inconsistentmaximum causes decision-1 with unpublishedcalleroutputs. Normalrowprojection changes onlysignedshortcountbytes0..1;the other14bytes(labels,type,padding,etc) and nativecache remain untouched. Count-onlymaximum stays11. Nativeexceptions propagate after finally releasing a returnedlease;no swallowingnativefaults or blanketinvalidpointer/outputatomicity claims.

Owned x86 final-b test executes original D73AE0 cachedprefix/RET12 andfullDA5BA0 rowwriter/RET20 onboth2007/2008historicalfields,using the independentlyauthenticated165-row historicalcountsource.66distinctrows are checked with/withoutmax;exactly5countchanges versusfixed2007cache.966checks PASS,33negativecases;all222grantedleases released. TwootheracquireCALLS(224total) returnstock/refusalwithoutgrant,not leaks. Casesinclude foreignsame-UIDCOMP,invalidcanonical/currentyear/type/counts/UID/token/epoch,post-originalepoch/tokenchange,maxmismatch,originalAL0,acquire/check/originalexceptions,stockfallback and64freshgenerations reusingobjectaddresses. OriginalXMLmiss branch is an explicitownedAL0epilogue,NOT fullXMLparserexecution. Ownedcallbacks/modelleases are not proof of actualFMlifecycle exclusion. First-a919checks/25cases retained as historical;beforetest/producer copies saved before expanded final-b.

Evidence:runs/reputation-rankinfo-query-candidate-20261202-b/{RESULT,checks.log}.json/log,ownedEXE/buildlogs;newAnnualRankInfo/ReputationRankInfoQuery.c/h andRankInfoQueryChecks.c. This advances getter ABI/fieldpreservation/refusal handling only. Next implement real world/year-count publication andlifetime owner with productioncanonical admission andholdtransport,then fresh-processpackage validation;do notinstall this candidate alone. Existing fivecurrentXMLcountmismatches andoldserializedstage migration remainopen. Actualvirtualmatchmaterialization/mode evidence also remainsopen;conditionaloriginalx86strength/counter/routing proofs remain scoped.

Currentrealtest FM25464/launcher8976 was passivelyverifiedalive at4September2008 duringthisturn (DATE131596535);no newholidayresultconfirmed. Fexactpair remainsprotected;ONEholidayto23May2009 ispending userexecution/result. No gamecalls/writes,newFM,package/runtime/sourceDBchanges. Goal ACTIVE/incomplete. Previousturn wasPROGRESS(Fmatched788/history165);thisturn isPROGRESS(new966-checkgettercandidate),not a blocked/wait-onlyturn.

## Protected F and historical annual-count reconstruction - 2 December2026

User saved UEFA_REPUTATION_DIAG_F.fm at4September2008/pause. Exactpair preserved BEFORE any further holiday under runs/reputation-diagnostic-save-f-20261202-a/preserved with correct.fm08-uefa child. Native SHAe6c70ad1e5a4c0b28ca8c7b6f0f9aeee74c49ad24576b167e4a92cfeeb83d7eb;companionc18fb21255ff764615faaa2ca84317bdb795c98e0019c0b8b397689bb3e5df74. Actual95matched controller accepted career7a3c321b/phase2008,sequence59/watermark1303. Full8,227,540-byte savedWorld4 EXACT mostrecentstable native capture (transport serial21,not sequence59). Currentgraph,all212ties,108phaseentrants and26paused reputationvalues match. Prior2007annual financial archive and qualifying archive EXACTE;501old+287new=788credits,unique paid composite identities. No source/career/package writes. F fresh-native-load persistence not yet tested;do not infer it from companion. Returned-credit archive is not independent whole-clubbankbalance proof.

Offline actual95controller historical exporter now reconstructs each annual graph from the MATCHED complete annual access plan+qualifying season,using existing UefaNativeQualifyingImage.Encode/Read and full domain validation. D has2007;E deliberately hasphase2007 with BOTH2007/2008 qualifying graphs;Fphase2008 retainsBOTH. All5graphs are byteexact prior authentic native graphcaptures,not fabricated fixtures. Production-native candidate countbuilder independently matches managed graph counts for all165rows;40managedchecks include year mismatch,duplicate native stage andmissinground refusals. Directnative CLI rejects truncated,extra-byte andinvalidyear inputs before output. No process access in this reconstruction. First-a diagnostic stopped on absent legacy PreservedCompanion key;producer retained. Final-b derives the required hash-named child from preserved native path and independently verifies its actualbytes/hash;no fallback to an unrelated companion.

Evidence:runs/reputation-historical-counts-20261202-b/RESULT.json;runtime/Reputation/ReadHistoricalRankGraphs.cs and native/ClubReputationObserver/AnnualRankInfo/ReadHistoricalRankCounts.c. This proves historical data is available without using current graph for all years. It is NOT an installed runtime getter/cache/year-binding adapter. Fivecurrentrootcounts stilldiffer from2007XML. Need safe canonical COMP/current/archive year,worldepoch/token,load/reset lifetime binding and native AL/RET12delivery;oldserializedstage migration/materialization evidence also remainopen. ExistingRuntime/getter/package unchanged.

Lastverifiedgame state4September2008 FM25464/launcher8976. User askedONEholidayto23May2009 preservingF,pause/noSave/noReload;result PENDING. Do not automatically reload/restart/replace module;observer is first-load-only in this process. Goal ACTIVE/incomplete. Next capture secondfullseason/finals/reputation and financial continuity when user confirms date,thenprotect nextcheckpoint. Continue isolated annualcountintegration meanwhile.

## Second-season qualifiers pass;annual count arithmetic candidate - 2 December2026

Actual4September2008 FM25464:all212qualifying ties complete,all19native KOdefinitions exactlycorrectXML,all108league rankpositions correct andthree36-team fields match currentcapturedslots.1443accepted requests/410continuous receiverchains,no accepted loss;first222exactrolloverprefix. No UEFA whole-cupwinner/finalist calls duringsecondseasonqualifiers. All26target chains match passive values;19new/reworked clubs' changes sinceMayfinals are[-12,+3],no source/clamp changes. Legitimateordinary/domestic/seasonal routes remain.314excludedvtable attempts remain outsideacceptedcapture;do not claim universaltrace.

ActualcurrentFinancialWorld2 matches mostrecentstableWorld4capture. Entireold2007financialyear27120bytes is EXACTcoldD:501credits. New2008yearhas287credits=108entry+179qualification;combined788. Newyearinitial234/frozengroups127/events295;oldyearinitial234/frozengroups1023/events512. No duplicate paid composite identities in either archive. This is returned-credit state,not independent whole-clubbankbalance proof. Evidence:runs/reputation-diagnostic-second-qualifiers-20261202-a/{SECOND_QUALIFIERS_PASS,LEAGUE_RANKS_PASS}.json,observer/native/refusals/accepted-chains,native-world4.bin/current-finance2.bin.

AnnualRankInfo/ReputationRankInfoCounts candidate is separate source,NOT installed. Pure builder consumes complete canonical production-validated graph,uses existingfm08_uefa_qualifying_node_info,combines bothpaths bycup/round and emits33shortcounts;alloutputs unchanged on failure.199ownedchecks PASS against actual2007,corrected2008,andother-career2010binarygraphs (each independentlyvalidated by retainedproductiongraphoracle),99actualcountrows,malformedstates and zeroUELQ1round fixture. BothABI1/2validsyntheticpendingstates accepted;futureunresolvedrounds donotrequireplayingmatches. No duplicatedshapeformula in productioncandidate. Intendedcoldannualpreparation,notper-framepolling. Evidence:runs/reputation-annual-count-candidate-20261202-a/RESULT.json. Runtime/getterbinding,currentqualifyingyear+epoch/token/canonicalCOMP/readiness,andhistoricalyearmetadata stillOPEN. No existing Runtime/source/package changed. Fivecurrentrootcountsremainwrong;do notclaimadaptationdelivered.

Native root-count consumer D7BEF0 accumulates signedshortrowcounts into ranking ranges,so count mismatch must not be dismissed as text-only. D70640/D719A0alsoqueryCOMP+284 metadata;their exactcomplete effects remain unexecuted. Any futureadapter must preserve original AL/RET12ABI,labels/padding,classic/nonUEFAboundaries,actualhistoricalyearandlastphase/nextqualifier split;neverinferyear solelyfromWorld4.phase_season. Need actualnative lifecycleintegration before newpackageacceptance.

Eprotectedbe923144...remainsinitial2008point. User askedNEWUEFA_REPUTATION_DIAG_F.fm at4September,pause/noReload/noHoliday;awaitreply,thenpreserve/matcheddecode/currentcapture788credits. Goal ACTIVE/incomplete. No automaticFMrestart/reload/package replacement or oldcareer repair.

## Corrected annual rollover / protected E,metadata issue explicit - 2 December2026

Actual4July2008 FM25464/launcher8976:222accepted attempts,133continuous receiver/UID chains,no accepted overwrite/busy loss. All26chains match passive values;ALL19new/reworked clubs are UNCHANGED since23Mayfinals. No UEFA whole-cup podium request occurs. Normal paths remain:206C5EA calls (103via8E6021,98via8E6099,5viaD5295A),plus16D734C0 requests on18June fromreturnsD7370F/D7373A. Their rawframe COMP pointer matches current canonical UID11(nonUEFA). Liverpool9161->8891 is in that preserved native route;no global clamp/podium suppression. Do not claim fullD734formula or past-pointer lifetime proof. Refusals244allvtable mismatch;last128NATIONAL_TEAM,116older samples no longer retained. Native newyear2008graphvalid,shape41/11/24/103,completedmask0,fourinitialKOdefinitions correct. CurrentliveFinance2 is byteexact coldD,501credits unchanged.

Confirmed remainingmetadata defect INTHIScorrectedcareer:rootcache stilluses2007XMLcounts. Five differences versus actual2008graph:LMQ2level9 14->15;LEQ2level9 9->8;LEQ1level10 6->8;ConferenceQ2level9 48->49;ConferenceQ1level10 24->23. Actual entrant graph alreadynewyear;this is NOT a frozen participant bug. No count adapter installed,not release-ready. Evidence:runs/reputation-diagnostic-rollover-2008-20261202-a/{ROLLOVER_CHECK,observer/native/refusals/accepted-chains}.json and current-finance2.bin.

User savedUEFA_REPUTATION_DIAG_E.fm,nativebe923144e1391e0075bccd6b1390dea500c5d5d2b0f3299d5bb72e65d82330e0,companionee09f69ab6e81a0c6f15cf3e1a3adc9511b48e9d3e70e2b8cdbfe0eba00e62a1. Exactpair preserved BEFORE any further holiday under save-e/preserved with correct.fm08-uefa child. Actual95matched decode+heldnative8,227,540-byte capture match,sequence44/watermark972. IMPORTANT lastcompletedphase remains2007,while qualifying graph is2008:Runtime.c deliberately keeps lastphase until new league phases activate;World.c validates annual.season=phase_season+((annual_flags&5)?0:1). Eflags0 thereforeREQUIRE nextqualifyingyear2008/phase2007,not blanket same-year equality. The original producer's wrongphase-year assertion refused and is preserved;not an accepted badsave.

All18prior2007StageRows remain exact BYKEY;19completed qualifying stage rows were additionally archived from matching retained2007qualifier results (37total),not replacements or unrelatednew2008stage rows. Both2007and2008QualifyingSeasons have19rounds. A strict whole-list equality assertion refused these additions;beforeproducer retained,then exact18subset+all19added-result checks introduced. Capturecalendarflag0 and zero7936calendarbytes are REQUIRED in this pending-phase state by actualPrivateTransport4 producer;using priorcompletedDflag1 was another diagnostic assumption,not a game failure. Finalfinish_e.py checks all identities,years,bytes and26currentreputations. Credits/history unchanged;no native reputation persistence claim until later reload.

Evidence:runs/reputation-diagnostic-save-e-20261202-a/{PRESERVED,SUMMARY}.json,finish_e.py and retained beforeproducers;original reputation_save_e_check_20261202.py remains a refused draft,not a generic deliveredchecker. ProtectedD remains available. No game/source/package writes or hotpatch. User askedONEholidayto4September2008 fromE,pause/noSave/noReload;awaitresult. Next validate allsecondseasonqualifiers/newphases/reputations and financial continuity;annualcount implementation/currentqualifyingyear binding,oldstage migration,actualmatchmode/materialization stillopen. Goal ACTIVE/incomplete.

## Phase publication multiplicity and old-save refusal - 2 December2026

Retained matched D native financial facts contain all396actual phase scores (144LM,144LE,108Conference),each fact's base64 bytes verified against its exact FactsSha256. Oriented fixture coverage matches all396 saved fixtures. Their actual dates/TEAM UIDs give792unique club-date keys,and all792 bind to EXACTLY ONE accepted C9CFA0 call from native7E245B. All792 event sequences are distinct;no missing/duplicate publication for those keys. Original scheduled dates would falsely report2missing: Milan1099/RealSociedad1742 was scheduled13December2007 but actual native result date is19December2007. No date was guessed/rebased. Three actual finals also each have two normal publications;their sixroles have only4threshold-eligible podium calls,consistent with the prior true-final formula proof. Evidence:runs/reputation-phase-publications-20261202-a/RESULT.json and reputation_phase_publication_checks.py.

Scope:date+UID binding,not an independent native match-identifier trace or all-domestic coverage. Accepted club ring has no loss;excluded national teams remain outside this check. Actual qualifier/nonfinalKO dates are still needed for a comparable complete match-by-match audit. This does not identify detailed/quick simulation mode or execute scores.

Actual unchanged95controller matched-reader independently tested isolated exact native+companion copies. Old career F0614635d/rulesBE3569C6 is refused with InvalidDataException:UEFA state belongs to a different career,executable or ruleset. Corrected D8bee967f/rulesAC3B passes and decodes501credits. Native saves and companions remain exact. Initial direct-read attempt found the preserved companion beside the save rather than in expected .fm08-uefa;that layout failure is NOT compatibility evidence. Final cases construct the expected subfolder only in NEW run copies. Evidence:runs/reputation-save-compatibility-20261202-a/{RESULT,ACTUAL_RESULTS}.json and per-case stdout/stderr. This is offline actual controller behavior,not a fresh in-game error test or an old-career migration/repair. Existing serialized old stages/reputations are unchanged.

Current real test:unchanged Diagnostics launcher8976/FM25464,cold D PASS;user holidayto4July2008 pending at last verified23May2008 pause. Do not start/reload/patch FM automatically. Next actual rollover and annual-count capture before further save. Full reputation goal ACTIVE/incomplete.

## Cold D restored;nonvirtual roster/quick gate proved - 2 December2026

User closed FM4712+launcher26100 and authorized fresh startup. Same Diagnostics package/native1acaae27/controller95/rulesac3b reopened as launcher8976/FM25464. Actual loaded path is UEFA_REPUTATION_DIAG_D.fm,23May2008,modernloadABI5/generation1/phase7/result1/companion1/inactive.26reputations exactly match protected final values;all34KOdefinitions and33semantic rank-cache records match prior native capture. The cache's unspecified padding bytes are NOT sporting identity and were not compared as pointers/data. Qualifying graph is byteexact protected D. Observer has0attempts/refusals/losses during load.

Full8,227,540-byte load-control restore image is EXACT protected D section6. More importantly,current enabled FinancialWorld2 owner equals actual active4;its live8,163,136-byte Finance2 is EXACT saved Finance2,including501paid rows. MSVCx86 offsetof compiled from current actual struct/header establishes owner.finance132,ack136,epoch16560,enabled16568,pending16572;World4.finance64404;load.restore2112. Owner epoch matches held load,enabled1/pending0,all bytes stable on reread. These are passive reads,not export calls or cash transactions. This proves current returned-credit archive preservation,NOT an independent whole-club cash-ledger replay. Original missing compdraw include and mistaken map attribution of COMMON observer symbol are retained in before producers/build logs;correct include root and exact COMMON/export binding fixed diagnostics without relaxing equality checks.

Evidence:runs/reputation-diagnostic-cold-d-20261202-a/{RESULT,restored-world4.bin,current-finance2.bin},native/observer,layout-c and check_cold_d.py. Protected D remains exact. User asked ONEholidayto4July2008,pause/noSave/noReload to test annual rollover and new counts;await result. First-load-only observer must not reload again in this process. No package/runtime/source/reputation changes. Goal ACTIVE/incomplete;old-career stage migration and annual count adapter remain open.

Independent owned x86 proof:17,208checks execute whole original C9EBD0 roster counter on26retained actual roster compositions,original false433B70 and virtual truth thunkD052B0->EF3730,plus4,096AEF770 dispatch-prefix cases. Full PLAYER PERSON+1F4 returnsAL0;VIRTUAL_PLAYER returnsAL1. C9EBD0 caches the excluded virtual count at TEAM+A0 and returns signed low-word roster count minus virtual count;repeat uses cache until invalidated. Thus fifteen retained new-club23virtual/0full rosters each yield0,not23. Original871040 low-word sum<7 comparison at8711AF/target8712ED sets quick flag if that branch is reached;earlier gates can select differently. GAME_MATCH primary150F7C8+14 maps6D4E40. OriginalAEF770 quickprefix performs one slot5 call for each nonzeroquickflag;zero flag pluscompletion-mask0xC returnswithoutworker;zero/clear mask reaches the replaced detailed branch marker. Exactotherbytes preserved. Owned callbacks never simulate goals or callFM.

Evidence:runs/reputation-virtual-match-gate-20261202-a/{RESULT,RAW}.json,checks.log and source pins. This proves count/routing mechanism,NOT which path a specific live fixture used or the full influence on its score. Existing820088original virtual-strength arithmetic checks and rotating-cache UID exclusions remain valid. No stale full-player CA assigned,no materialization or new instrumentation installed.

## Rank-info cache lifetime and ABI proof - 2 December 2026

The original ACTUAL_COMP vtable015F6D4C maps slot+284 to D73AE0 and slot+354 to D77BA0. Original D648F0 annual-dispatch slice D64990..D64998 calls +354 with the competition in ECX. The selected original D77C05..D77C2C cache-clear slice sets COMP+204 (maximum cached rank count) to FF and calls the embedded list at COMP+1F4 via +18 with two arguments 1/1. This is native invalidation evidence,not an installed annual-count adapter. D805B0 is the constructor,not the annual renewal function.

Owned x86 test executes original D73AE0 cached prefix (two RET12 exits),full DA5BA0 row writer (RET20),annual dispatch slice and cache-clear slice.286checks PASS:66rows from the independently retained2007/2010 graphs,132get callbacks,6clear callbacks,24owned parser-miss cases. Cached row copy is16bytes;number_teams is signed short+0,label+4,type+8,secondary byte+9,sub-label+12. Padding is preserved. D73AE0 success is AL only,not full EAX. The omitted XML miss path is replaced ONLY in owned memory by an explicit AL=0 epilogue;the test does not execute the full parser or annual lifecycle. List callbacks and host are owned buffers;no FM process is opened or called. First /WX function/data-pointer conversion failure is retained in -a;explicit UINT_PTR vtable storage fixed the harness without relaxing warning policy or assertions.

Evidence: FM08-Database-Workbench/runs/reputation-rankinfo-cache-20261202-b/{RESULT,RAW}.json,RankInfoCacheFixture.h,checks.log and source pins. No existing runtime/package/native object or database is replaced. Annual count adaptation must still select the current bound world/season/graph,refuse load/reset races and handle canonical COMP identity. A possible query-result adapter would change only the returned count after original lookup,not persisted cache or historical reputations;this is a design option,not delivered code. Existing runtime_read_qualifying alone is insufficient admission because it copies under lock but does not check load_paused/world readiness. Whole-season rank-cache reload,old serialized-stage migration and actual simplified-match/virtual-player materialization remain open.

Current D is protected (8bee967f native,56644999 companion,501returned credits/all285previous preserved). FM4712/launcher26100 were still alive at the last process-only check. Awaiting the already-requested user close-only-FM/restart-through-same-launcher/load-D step;do not reload in the old first-load-only observer process or start a second FM. Full reputation goal ACTIVE/incomplete.

## Corrected first full season and protected D PASS - 2 December2026

Actual23May2008 FM4712:4072accepted setter attempts retained without busy loss/overwrite,613receiver/UID chains continuous. All26target chains match passive final values;ALL19new/reworked clubs remain within[-7,0]ofsource,without source edits or clamps. All15mainKOstages completed;all34KOdefinitions and33rootcache entries match correctedXML. Actual final seats carry0winner/1loser. Four genuine UEFA final podium requests occurONLY21May2008 and match exact original formulas:LMRoma8578->8933,Atletico8799->8919;UELMarseille7742->7767;ConferenceFreiburg7399->7459. UELwinnerMilan8838 andConferencewinnerAtalanta8292 are already>=native16*500threshold8000;no setter is consistent with the original threshold branch,last match publication and final passive values. Do not invent six mandatory setter calls or suppress legitimate ordinary/domestic changes. No qualifier or league podium request reappeared.

Refusal total1208,ALL reason2/vtable mismatch,while bounded128sample ring overwrote1080older samples. Last128 and retained earlier128interim samples are NATIONAL_TEAM;first20were separately proven. Do NOT extend sample identity to all1208or claim generic universal capture;details of many exclusions no longer exist. Club accepted ring itself has no loss. No observer checks weakened.

User saved UEFA_REPUTATION_DIAG_D.fm,native8bee967f.../54,535,152bytes+matchedcompanion56644999...,both preserved before further operations. Actual95matched decode and full8,227,540-byte held native capture match. Samecareer7a3c321b/rulesac3b/source83f62a99;sequence40/watermark967,capture serial36. Complete2007financialyear has501returnedcredits:all285Ccredits byte/field-equivalent,108entry+177qualification+108ranking/stage aggregates+108TV. Three final entrants match native completed ties. This is returned-credit archive evidence,NOT independent whole-club cash-ledger proof. ColdDload NOTyetproven.

Evidence:runs/reputation-diagnostic-finals-20261202-a/{FINAL_REPUTATION_PASS,COMPLETED_KO}.json and observer/native/refusals/accepted-chains;reputation-diagnostic-save-d-20261202-a/{PRESERVED,SUMMARY}.json. User asked to closeonlyFM(noSave),clickGRAJ in unchanged Diagnostics launcher,loadD in freshprocess,pause/noholiday;awaitreply. First-load-only observer cannot reload in oldprocess. No launcher replacement/hotpatch/source/reputation edit. Goal ACTIVE/incomplete;do not declare release or old-save repair.

## Calendar-season readback and actual annual-count variation

Passive rank reader originally required qualifying season==calendar year,which is wrong forMay2008/season2007. New helper requires ABI2/exact25964bytes and current-or-previous calendar year,then independently requires ALL3nativeCOMP+D8 seasons equal captured qualifying year. Two focused tests accept retained2007graph inSep2007/May2008 and refuse foreign year,badABI/size/truncation. ActualMay2008full capture passed afterwards;no FMcode changed. Previous producer preserved in runs/reputation-season-readback-20261202-a.

Retained matched F2010(OTHERcareer354df429) native graph validates with actualshape[40,11,23,104]. Compared with frozen2007root XML counts,fivequalifier metadata counts differ:CLQ2 14->15,CLQ1 13->12,UELQ2 9->8,UELQ1 6->7,CFQ1 24->23. Evidence runs/reputation-annual-rankinfo-audit-20261202-a/{RESULT,actual-2010-graph}.json. This establishes annual metadata adaptation is needed;it is NOT a prediction for currentcareer2008 or an installed cache writer. No old graph,XML or source DB changed. Actual rollover/annual-cache lifetime and compatibility of serialized old stages remain open.

## Diagnostic replay explains all20refusals;C protected - 2 December2026

Actual4September2007 FM4712:1158accepted club setter-entry attempts,312continuous receiver/UID chains,maximum absolute delta38. Separate raw refusal ledger reproduced20attempts,ALL reason2/exact vtable015CA554 with original pinned-image RTTI NATIONAL_TEAM,ALL22August2007/caller7E245B. Original CALL at7E2456 binds setterC9CFA0. Thus this replay has no unexplained excluded attempts or losses;generic observer complete_capture remainsFALSE because its club-only guard properly excludes national teams. Do not retroactively label the earlier20 receipts proved,or relax admission. No accepted whole-cup qualifier podium calls;all26target chains match passive final reputations. All210ties,19KOdefinitions,33rootcache entries and108league rank rows pass. Initial graph equals protectedA,but final outcomes differ fromB;not deterministic same-result/performance proof.

User saved UEFA_REPUTATION_DIAG_C.fm,native22bea093.../44,505,262bytes,matchedcompanion463bcac7...;both preserved before further holiday. Actual95decoder and held native save frame match all8,227,540bytes,career7a3c321b/rulesac3b/source83f62a99,sequence17/watermark334.108unique league entrants and108entry+177qualification=285returnedcredits;57qualification rows notdue;TV0. Different outcomes explain different qualification-state counts vsB286. This is returned-credit archive,not independent whole-club cash ledger. Native capture serial14 is process-local,NOT companion sequence17;the initial wrong equality refused and its producer preserved. Raw refusal decoder comparison also preserves all raw fields while separately authenticating appended immutable RTTI;initial extra-JSON-key mismatch retained. No guards relaxed.

Evidence:runs/reputation-diagnostic-replay-sep04-20261202-a/{REPLAY_PASS,LEAGUE_RANKS_PASS}.json;reputation-diagnostic-save-c-20261202-a/{PRESERVED,SUMMARY}.json. C has NOT been reloaded;first-load-only observer must not reload again in this process. REPLAY_A normal filename was overwritten by autosave during holiday;originalA remains protected under save-a/preserved and was authenticated before replay. BothX54sources/runtime unchanged. User asked ONEholidayto23May2008,pause,noSave/noReload to test league completion/true finals;await result. Goal ACTIVE/incomplete.

## Virtual-strength feedback and actual roster representation

Original selected90D7A0 arithmetic plus full112F26C helper execute in owned memory:820088checks PASS,rep0..10000/both BLvalues/40noise outcomes. Conditional BL0 exampleR2000?CA19..58 versusR9899?165..178;not full context,actual match ability or a simulation proof. New passive4SepFM4712 roster read finds232full+346virtual across26targets;15newclubs have23virtual/0full each. ALL346cached pool pointers are already reused by anotherUID;no stale CA attributed/no materialization invoked. Source approved reps remain unchanged. See UEFA_REPUTATION_VIRTUAL_STRENGTH_20261202.md and virtual-strength/virtual-rosters-sep04 run evidence. Actual match materialization and simplified simulation remain open.

## Captured league predicate and full accepted-chain checks - 2 December2026

New owned x86 proof executes the original podium predicate with all108 real native league rank rows captured on4September.219 checks PASS,no league row eligible;retained68KO records independently repeat150 checks,including6actual-final records eligible. This is original predicate execution on owned memory,NOT execution of full league completion/E14FB0 or proof of final effects. First build passed native checks but wrapper validation refused an inflated parent check count151:CHECK incremented shared counter before calling retained test. Before source/log retained in -a;call moved outside CHECK,not an assertion relaxed;final-b150+219 exact.

New accepted-ring/raw decode comparison covers all1163 retained attempts,313distinct TEAM receiver/UID chains,all recorded kind0. Every requested-to-next-old transition is continuous;maximum absolute delta38. Two tests cover interleaved receivers and refuse discontinuity/reordering. This remains setter-entry evidence,NOT independent terminal memory/store proof;20earlier refusals remain unresolved and no universal-capture claim is made. Neither tool accesses or changes FM.

Evidence:runs/reputation-league-native-gate-20261202-b/RESULT.json;reputation-accepted-chains-20261202-a/RESULT.json. Current diagnostic FM4712 was last passively read on7July2007 with accepted0/refused0;user holiday to4September is pending. No new launcher/runtime/DB changes. Goal ACTIVE/incomplete;real finals,multi-season behavior,annual rank-info counts,old serialized-stage compatibility and temporary-player/simplified simulation role remain open.

## Diagnostic replay initial load verified - 2 December2026

User closed old FM25056/launcher4032 and authorized the separate diagnostic package. Launcher26100/FM4712 now use native1acaae27 with unchanged95controller/rulesac3b/resources/source. Actual first load path is UEFA_REPUTATION_REPLAY_A.fm,7July2007,loadgen1/phase7/result1/companion1. All26 approved source reputations are exact,all4 created KO rank definitions and33 root-cache rows match XML. Full25964-byte qualifying graph equals protected initial A. Both accepted and refusal ledgers are empty,with no drops/overwrite. The diagnostic module is now running,not merely prepared.

The passive round reader selects the declared diagnostic build map and authenticates its reputation export RVA against the actual DLL before using private map addresses. The previous producer is preserved under reputation-ranking-sep04-20261202-a/reputation_ranking_round_read_before_diagnostic_map.py.before;prior report pins remain historical.

Evidence:runs/reputation-diagnostic-replay-start-20261202-a/RESULT.json and observer/refusals/native captures. No game calls/writes,source changes,clamps or hotpatch. B remains protected and has not been reloaded. User asked ONE holiday from REPLAY_A to4September2007,pause,noSave/noReload;await result. Next identify refusal reasons against actual receivers/call sites,then final/league/finance/award/multiseason/annual-count and old-save compatibility work. Goal ACTIVE/incomplete. Initial empty ledgers do not explain old20 refusals or prove full-season behavior.

## Reputation all qualifiers/B scoped PASS;refusal diagnostics ready - 2 December2026

FM25056/4032 stillpaused4Sep2007.210ties/all19qualifierstages completed;allKO+33rootcachevalues exactXML. ActualLEAGUE_STAGE.settings+3C typedLEAGUE_SETTINGS015FF35C,36teams,arrays+78/7C/80 EXACTall108rankrows. +34untypeddata RTTIguard refused initialwrongguess;no calls/writes. Observer1163accepted+20REFUSED(no busy/overwrite):visible26chains exact,no acceptedpodiumcalls,BUTNOTcompleteuniversaltrace;unknownrefusals needreplay. Source untouched.
B1ff9d423.../44486668+companion preserved;actual95decode matches heldnativeWorld4saveframe EXACT,career7a3c321b/rulesac3b,seq17/watermark335;108phaseentry+178qualcredits=286,56notdue,TV0. Graph/current108slots exact;notindependentcashledger. SEP04_SCOPED_PASS andsave-bSUMMARY. No B reloadyet;doNOTreloadcurrentfirstgenobserver.
Ownedarchive-loops422checks/34cases PASS (sourcefields51..58 save/load/copy),notfullarchive;failedcopyEBPentrycontext andWX logsretained. Newrefusalextension ONLY5existingrefusal counters,originale3a8source/guards/acceptedABI unchanged;10288bytes128rawsamples. Original5323checks+17reasonchecks,3decoder tests PASS. Newnative1acaae27 changesONLYObserver.obj,59objects exact;83stage1150scope2115finance+managed PASS. Separate Diagnostics sibling ready,GUI/catalogparsers PASS;resources/XML/rules/source unchanged,currentFM untouched.
Protected initial REPLAY_A copiednormalgames native64dc0fb0/matchedcompanion. AskedusercloseFM+launcher(noSave);awaitconfirmationbeforeopening Diagnostics andloadingREPLAY_A forJuly-Sep replay. Need identify20,thenfinal/league/finance/awardhistory/multiseason/oldsave migration. FormalgoalACTIVE/incomplete.

## Reputation FIX Q2 live PASS - 2 December2026

FM25056 actual4Aug2007/loadgen1phase7;536attempts/no losses,first219 EXACTQ1. ALL71Q2ties complete;ZEROwholecupwinner/finalist events(totalQ1+Q2also0),versusold71+71inQ2. FiveQ2native stages ranks [0,9,0,9,8,9];allcreatedKO+33rootcachecounts/labels exactXML.317newordinaryattempts,maxabsdelta18;all26targetchains matchfinalpassive values. Evidence runs/reputation-ranking-q2-20261202-a/Q2_LIVE_FIX_PASS.json. No repclamp/sourceedits/hotpatch. Newcareer differentRNG,not controlledsportingAB.
Askedholiday4Sep2007,pause,noSave/noReload;A protected. Next Q3/Q4,all3leaguephases/entrymoney/actualleaguearrays;bindanylegitimateSupercup/domesticpodium separately ratherthan claimingallglobalpodiumeventsbad. Realfinal/finance/awardhistory/multiseason/oldsave migration stillPENDING. FullgoalACTIVE/incomplete.

## Reputation FIX first real Q1 PASS - 2 December2026

Isolated NEW TEST_X54EXTEnglandSmall FM25056/launcher4032 actual7July2007:26source reputations exact;4instantiatedKO stages parsecorrect6rankbytes;33rootcachecounts/labels exact;shape41/10/24/104. NewA64dc0fb0.../38125893bytes preserved+matchedcompanion,career7a3c321b...,rulesac3b4127...,seq3/watermark5/no moneyyears. Native graph exact binarysection6;empty JSONImage bydesign,not missingarchive. ActualAfirstreload PASS allranks/reps;modernloadgen1phase7;observer0drops0beforeholiday. DoNOTreloadagaininthisobserverprocess.
21July:43Q1tiescompleted;219entryattempts/no losses;ZEROwholecupwinner/finalist calls versusold43+43. Normalchanges remain:47C5EA via8E6021/8E6099+172direct7E245B,maxabsdelta38;all26targetchains exact,10minorchanged. Iberia4000->3998,Riga4500,Atert2000,Pafos5500->5497. Actual3Q1ranks [0,10,0,10,9,10]. Newcareer/differentRNG,not samefixtureAB/performanceproof. Q1_LIVE_FIX_PASS.json and updatedprototype doc/mirror.
Useraskedholiday4Aug2007,noSave/noReload;awaitresult. NOsource/repclamp/activecareerrepair/hotpatch. Q2/realfinal/league/finance/awards/multiseason/oldsave migration stillPENDING. GoalACTIVE/fullgoalNOTcomplete. OldFM11976closedbyuser;no oldcareer repair.

## Reputation native field proof / fresh trial GUI - 2 December2026

Previous Q2/prototype turn made concrete progress. Additional original E10B60+E0BC50 ownedx86 field/action-writer proof1226checks PASS,68actualcup records+108numericattribute fixtures. DO NOT claim actualleagueparser executed:DCDDC0 remains separate/unexecuted. Before-b misleadingleaguewriterlabel retained;current-c scopeexplicit. PassiveoldFM4Aug all3COMPrank-info caches empty(+1F4count0/data0,+204=-1);D73AE0lazycache behavior mapped,annualinvalidate/migration NOTdone. Newdocsection+mirror.
Userclosedboth;verifiednoFM/launcher,opened isolatedReputationRankingsGUI4032 on2Dec11:55. CatalogONLYTEST_X54EXT,newrulesac3b4127...;database list automatically skipped is EXPECTED. Useraskedthatquestion;answeredcontinueEnglandPremierSmallJuly2007;awaitnewmanagerpause BEFOREsave/holiday. No automatic FMstart/hotpatch/source edits. New-package GAME status notyetverified. Old compiled rules need own migration;goalACTIVE.

## Reputation Q2 repetition proved / isolated XML trial ready - 2 December2026

FM11976 paused4Aug2007:749attempts/no losses,first295exact prior21July. ALL71Q2ties=71whole-cupwinner+71finalist events;all142formulas match actual20/16/16;all26target chains match passive values. ABI2negative entries are SOURCE-TIE TOKENS,notbyes/TEAMuids;exact owned production pair_uids resolver validates captured25964bytegraph,never callsFM. Earlier raw-token assertion and /TC compiler error retained;guards unchanged. Evidence AUG04_Q2_REPEATED_PODIUM_PASS.json.
Prototype adds rankings all34KO+3league stages;150originalx86predicate checks:62nonfinal records refused,6real-final eligible. NewEFA append/readback preserves old payload and6unchanged members. Isolated launcher at Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-ReputationRankings/FmLauncher.exe;OWN604file runtime,ONLY3XML+1EFA changed;51e20native/95controller unchanged. ActualGUI parsers+7catalog checks PASS;only unchangedTEST_X54EXT admitted. Newrules ac3b4127... deliberately refuseoldidentity. BothX54sources+oldpackage/runtime unchanged. NOTlaunched/nativeparser/FMQ1/final/league NOTyettested;rootcounts frozen2007,annualadaptation/sharedlabels/oldstage migration pending. NOreputationclamp/sourceedits/currentcareerrepair. GoalACTIVE/fullgoalNOTcomplete. Next usercloseFM+launcher(noSave),thenNEWJuly2007EnglandSmallcareer;do not load oldsave innewtrial. Noauto processclose/start beforeconfirmation.
See UEFA_REPUTATION_RANKING_FIX_PROTOTYPE_20261202.md+mirror and runs/reputation-ranking-prototype-20261202-a/PACKAGE.json.

## Reputation Q1 ROOT MECHANISM REPRODUCED ? 2 December2026

FM11976 on21July2007:295entryattempts/no losses;all26typedold-newchainsmatchpassivefinalvalues. Actualqualifyinggraph ABI2/25964/shape41,10,24,104 completednodes0/7/12:LM13+LE6+CF24=43ties. EXACT43winners->868990 and43losers->8699D0 viaC5EA60/C9CFA0;all86formulasmatchACTUAL COMPprestiges20/16/16(NOTassumedLE18). Firstbadjump17JulyLM,19JulyLE/CF: Atert2001->4000,Riga4500->5875,Iberia4000->5500;loserSabah4497->5047.
Actualall3Q1compiledCUP_STAGEroundfields current/high/low are0/0/0winner,1/1/1loser:whole-cup podium! ModernXMLomitsranking_levels+ranking_level_info;stockXMLqualifiershaveunresolved0/high0/low8winner,rank9loser. ParserE13700/E10B60->round+53..58;E0E7B0->teamranks;E169F0/E14FB0dispatchpodium. Sourceclubvaluescorrect;NOUIDclamps/sourceedits/activecareerrepair. ROOTmechanismprovedQ1,fixNOTready. Mustfixallphasesrankmetadataandtestrealfinal/normalmatchreputation,financial/save/awardhistory;XMLaloneDOESNOTproveoldserializedroundrepair. Temporaryplayerstrengthsecondary/unproven. Askedholidayto4Aug2007,pause,noSave/noReload;awaituserwhilepreparingprototype. F+initialTESTFpreserved.
Newdoc UEFA_REPUTATION_Q1_ROOT_CAUSE_20261202.md+mirror. Evidence JUL21_QUALIFIER_PODIUM_CAUSE_PASS/JUL21_COMPILED_RANKINGS/JUL21_TARGET_CHAIN_PASS. Oldfailedinitialscope/assumedLE18scriptsretained.before;actualreadbacksused,invariantsnotrelaxed. GoalACTIVE.

## Reputation runtime caller frame clarified ? 2 December2026

Previousgoalturn=PROGRESS:actualbaseline+99events/26changechains. CurrentFM11976verifiedalive/still14July2007/count99;user21Julyholidaystepstillpending,notterminal/no restart. NewexactrawC5EA60pushESI/pushEDI/RET4 ABIprovesouterreturninrawstack[4];all13actualC5EAattemptsbindverifiedCALLsites8E601C/8E6094 in8E5A70,NOT868990cup-win. Other86direct7E23B0 publications. C5EA60_CALLER_FRAME_PASS.json retainsfull35bytes/13events/EXE+inputhashes. Staticpodiumdispatch E169F0->E14FB0->868990/8699D0/86A1A0 hasrank/typegates;actualUEFAqualifierreachUNPROVEN. RootcauseOPEN;goalACTIVE. NoFM/sourcewrites/hotpatch/reputationchanges. Nextcapture21Julyroundcompletion;donotaskduplicatesorstartanotherFM.

## Reputation first week PASS / await21July ? 2 December2026

FM11976 on recovered7July2007 baseline advancedto14July2007. Actualobserver99entryattempts (86caller7E245B,13callerC5EA7B),NOoverwrites/busydrops/refusals. All26canonicaltypedtargetpointers/old-newchains/finalpassivevalues match;threechangednewtargets Sabah4500->4497,Elimai4000->4003,Atert2000->2001. LargestobserveddeltaacrossALL99=-14,NOTexcessgrowth. NoD734C0orprovenpodiumbonuspathreachedinthissample. DoNOTclaim13C5EA7Battemptsarecupwins:rawstackshows8E6021/8E6099,mostlynochange. RootcauseOPEN.
Proof JUL14_CHANGE_CHAIN_PASS.json +JUL14_OBSERVER. Askedholidayto21July2007(pause,noSave/noReload) tocoverrevanche/roundcompletion;awaituser/currentlastpassivedatestill14July. PreserveF+TESTF+BASELINE. GoalACTIVE,nopause/complete/packagechanges. Nextcaptureallentries/typedfinalvalues andactualfirstlargejump,thenreceiver/caller/FPUformula. NoanotherFMlaunch/reload.

## Correct July2007 reputation baseline LIVE ? 2 December2026

Userclosedlate-A FM14860;PLAYinvokedinverifiedobserverlauncher8868;freshFM11976 loaded recovered UEFA_REPUTATION_BASELINE_A.fm. Passiveactual7July2007,gen1/count0/drops0/refusals0,actualC9CFA0patchtopinned51e20 DLL. ALL26reviewedtypedfirstseniorTEAM reputations EXACTsource,includingall19new. RECOVERED_BASELINE_LIVE_PASS.json binds proofs. AskedholidayONLYto14July2007,pause,noSave/noReload;awaituser. KeepFpreserved,observerfirstloadonly. GoalACTIVE/rootcauseOPEN. Static868990process_cup_win repformula125*prestige+0.75*old (rawnegativeconstant);actualqualificationreachNOTyetproven. Do notpatchbasedontheformulaalone.

## Actual observer startup / original baseline recovered ? 2 December2026

Private ReputationObserver PID14860:actual installedC9CFA0 branch targets pinned51e20 DLL,firstloadgen1,zeroevents/drops/refusals. BUT current UEFA_AWARDS_SMALL_A was overwritten:actual2May2008/hashfcaa4e38...,notJuly2007;26typedbaseline capture alreadySabah8264/Iberia7370/Riga8443/Atert5368. Do NOT infer first-change fromthislateA.
Recovered TESTF.fm hash181ddb41...,exact38148852bytes,matchingcompanion and actual95codec show SAMEcareer354df429/date7July2007/seq3/watermark5/nofinancialyears. Preserved TESTF+companion under club-reputation-priority-20261202-a/TESTF_PRESERVED;newcopy Dane/games/UEFA_REPUTATION_BASELINE_A.fm byteexact andmatchedcodecPASS. OldA/sourceTESTF unchanged. AskedusercloseONLYFM(noSave),keepcurrentlauncher;nextfreshprocessloadONLY recoveredbaseline. Firstload-onlyobserver meansno secondloadinPID14860. Awaitclose;noautomatickill/reload. F remainsprotected. Live/evidence observer-live-start-a/DELIVERY.json. GoalACTIVE/rootcauseOPEN.

## Reputation observer ready / F preserved ? 2 December2026

Formal highest-priority reputation goal ACTIVE;cause OPEN. F6June2011 verified/preserved:FM0614635d...,companion70209650...,career354df429,season2010/seq164/watermark3878,2014financialcredits (NOT individual-history proof). User award exception PlayerOfYear2011 stillunspecified.
Private ReputationObserver native51e20c23/controller95 compiled from exactf797parent;6720ownedx86 checks,8000concurrentattempts/6416recorded/1584explicitbusydrops;10decoder tests;83stage+1150scope+2115finance+managedchecks andactualGUIparser PASS. Newbounded C9CFA0 entry observer only (8192*92+36=753700bytes);preserves regs/FX/LastError,originalstore/RET4;recordsATTEMPTS notcommits,noenginecalls/RNG/I/O. Requires firstenhancedloadgen1,phase7,active0;laterloadrefused. Nohotpatch/currentcareer/reputation/source changes. Separate package FM08-Extended-Launcher-X54-ReputationObserver;userconfirmedFM+launcherclosed,openednewlauncherPID8868;awaitGRAJ/UEFA_AWARDS_SMALL_A loadpause,NOTF/newcareer/holiday/save. Runtimehook notyetverified. Docs UEFA_REPUTATION_OBSERVER_20261202.md+mirror;proofs runs/reputation-observer-{owned-x86-20261202-f,native-20261202-a,checks-20261202-a}. Original AwardsDeferralFix unchanged. Next authenticateactualinstall/loadbaseline,shortfirst-change observation andnativecaller/valueproducer. D734 gateFALSEcurrentcups;784A70<-AA5E60top3 context notprovenpostmatch. NoJava/EXEpatch/remote writes.

## ACTIVE HIGHEST PRIORITY: club reputation analysis - 2 December2026

User explicitlyrequestednewcontinuous reputationgoal andclearedoldapplicationgoal;create_goalSUCCESSactive. Oldtoolsgoal scope/checkpointpreserved/incomplete,NOTcompleted. Objective:rootcausefirstchange/nativewriter/callmultiplicity/tempplayers,repro+evidencebackedfix/proposal;noUIDclamp/sourceoractivecareerchanges. Newdoc UEFA_REPUTATION_NATIVE_WRITERS_20261202.md +mirror. CurrentFM476paused6June2011. Userawardreply:awards present exceptunspecifiedPlayerOfYear2011;identity/timingnotassumed. AskedNEW UEFA_AWARDS_SMALL_F save,pending;noauto reload/holiday/restart.
Evidence runs/club-reputation-priority-20261202-a:31staticselectedword70writer candidates/6selfchecks;exactsetterC9CFA0 RET4,CLUBdeltaC61080,absoluteC5EA60,30verifieddirectcalls. Candidatepostmatch784A70<-AA5E60 andpublishing7E23B0 needruntimeproof. D734C0formulausesbyte60/minmax BUTcurrentvtable88/D6D140 gateFALSEforUCL21/UEL22/CF22;do notblamewithoutactualreach.26typedfirsttargets/all19newRaw54=Raw5C=0/byte60=0. NoJava,newhooks/nativecalls/gamewrites/DBchanges. RootcauseOPEN. NEXT directpostmatchvalueproducer+count andboundedfirstchangeobserver/privatefreshprocesswhenready.

## June2011 scoped test readback - 2 December2026

FM476 reached6June2011 afterEholiday. All3nativecup finals verified inownerlog,currentstats1205/1112/2005;UCLawardperiodends26May/general5June. THESE ARE NOT UIhistoryproof. Askeduserthreehistories BOTH2009/10+2010/11 andgeneral2010/2011,pending;leavepause/no furtherholiday/restart/save untilanswer. Noallocatingnativehistorygetter.26reputationsseniorfirst/type0:Sabah9960,Iberia9161,Riga9850,Atert8205,Juve9825;causeOPEN,noedits. CurrentEautooverwritten7b71f444...,companionexists;original2009E+companion preserved;do notinferautoEexactdate. Evidence runs/release-awards-reputation-20261202-a/JUNE2011_CAPTURE.json +REPUTATION_AFTER_TWO_YEARS.json. LargerWorkbenchgoalremainsPAUSED,userresumedonlyaward/reputationpoints.

## Scoped user resume - awards and reputation plan, 2 December2026

User explicitly resumed onlyreleasepoints1/2. Broad Workbench goal remainsPAUSED;do notauto-resumeit. Existing AwardsDeferralFix f797/95 validated actualGUIparser16inputs,openedlauncher20904;userGRAJ/FM476 then Eloadedpause. Passive6June2009 counts1416/1240/2012 and26reputations captured;E_START/REPUTATION_TIMELINE in runs/release-awards-reputation-20261202-a. Confirmedsmallcareer onset7July2007 baselinecorrect ->20May2008 Sabah8264/Iberia7370/Riga8443/Atert5368 ->6June2009 9715/8656/9412/6047. A/B/E proofs samecareer354df429. Cause stillOPEN,noUIDclamp/dataedit. New plan UEFA_REPUTATION_VERIFICATION_PLAN_20261202.md mirrored:day-of-change/nativewriters/callcounts/actualgreylineups/comparablecontrols,notimplementedobserver/hooks. AskedONEholidayto6June2011,awaitresult;Epreserved,do notrestartinterrupt/save. No new awardqualificationscope decision. CurrentLeagueReputationEnabled=false nothistoricalcausalproof. No package replacement/newcode/runtimewrites byanalysis.

## SESSION STOP requested by user - awards and TM batch, 1 December2026

User explicitly ends today:save summary and PAUSE continuous goal. NO automatic resume/FM restart/package replacement/remote writes. FM/launcher left unchanged;current date not reread. Canonical summary FmLauncher/documentation/SESSION_STOP_AWARDS_TM_BATCH_20261201.md + exact mirror. AwardsEuserconfirmedafterreload:twoannualcycles2007/08+2008/09 andglobal2008/2009;E1005financialcredits separatelydecoded/preserved. Requestedholiday6June2011 stillunconfirmed;old2009/10NOTrecovered,qualifier-scope decisionpending. B02final:6source+21transport+10collector tests,SDK4jobs20clubs/32players/4and14historyrows,45retained+4cache then49cache-only/newprocess;actualmissingpartialexit2/no releases. TM_BATCH_COLLECTOR_DELIVERY_20261201.json+final-bFINAL_DOCUMENT_CHECK;catalog85/docs5mirrors exact. Protected41/40,8legacy,16roles+matrix,userSI45 exact. NoFM/network/DBwrites intooling. NEXT explicitresume:authenticated/rebuiltcollectionconsumer before movement/UID;realpilotOFF/postwinter,productiondecode/livegatepending. C07 ownconvertedFMtest andD05lifecycle/nativehold stillpending;reputationrootcauseopen. Own48284/33275andchildren21348/17156/25812terminal. Fullgoal NOTcomplete;pause onlyatuserrequest.

## B02 batch collector delivery - 1 December2026

GoalACTIVE. tm_collect.py/manual retained profile supportsleague clubs/squads/player histories,perjob receipts/cost/underlyingcache dependencies/expliciterrors.10testsPASS,currentfinalactual4jobs:20clubs/32players/4and14historyrows,45backend+4cache reads;freshprocess49cachehits/0backend/identicaloutputs. ActualpartialoneOK+oneMISSINGfixture exits2,noemptyreplacement/releases;success exits0. Delivery TM_BATCH_COLLECTOR_DELIVERY_20261201.json,final-bRESULT. Catalogue85/STAGES/PLAN_STATUS/docs mirrored;protected41/40,8legacy,16roles+matrix,userSI45 exact. NoFM/network/DBwrites. NEXT independentlyauthenticate/rebuildobservationreports before movement/UIDqueue;sourcecompleteness notprovenbySDKsuccess. RealpilotOFF;productiondecodebound/livebackendpending. C07 ownconvertedFMtestawaitsreadiness,do notinterruptcurrentawardsFM. E userawardsworkingafterreload;askedholiday6June2011,pending;noautoFMrestart. Own48284/33275terminal;all3childPIDs21348/17156/25812terminal. Fullgoalnotcomplete.

## B02 raw transport/restart delivery - 1 December2026

ToolinggoalACTIVE. tm_transport.py+tm_replay.py final-b:21transport+6source testsPASS;actualSDKclub9510season2026 consumes36oldresponses/32histories,newPythonprocess36cachehits/0upstream/identicalnormalizedSHA18cc9a5a...;old9Novage retained,syntheticheaders explicit. Append-only raw/partial/error receipts,OScyclelock,budget/retry/rate/timeout/dedup,403/429restartblock and close-drain checks. Delivery TM_RAW_TRANSPORT_DELIVERY_20261201.json;catalog84/STAGES/PLAN_STATUS/docs mirrored. Protected41/40,8legacy,16roles+matrix,userSI45 exact. NoFM/network/DBwrites. Production decoded-memory bound/live backend/manual multi-club collector+coverage andUIDreviewintegration remainpending;realpilotOFF. NEXT offlinecollector/coverage,plusindependentD05optionalsettings+60nativehold/lifecycle;C07ownconvertedFMtestawaitsreadiness,do notinterruptcurrentFM. AwardsEuserconfirmedworkingafterreload;twoannualcyclespass,old2009/10notreconstructed. AskedONEholidayto6June2011,pending;noautomaticrestart. Allownedprocesssessions29319/75065terminal.

## Awards E reload user PASS - 1 December2026

User confirmed "nagordy dzialaja" after requested E reload/three-history check. E_RELOAD_USER_AWARDS_PASS.json records exact UTF8 reply. Two consecutive annual cycles published and reload preserved;old missing2009/10 NOT reconstructed,qualification scope/weighted selection stillopen. Matched E1005credits separately verified/preserved. Continue tooling goal ACTIVE without changing currentFM.

## Awards E matched checkpoint - 1 December2026

User saved UEFA_AWARDS_SMALL_E.fm at6June2009. Matched reader PASS:career354df429,season2008,sequence83,watermark1937;503+502=1005financialcredits,bothcomplete. E SHA4b70e9ab5345f8250ece3c84391bc0a44cfc995771a8564b43a66ce5c25ce469. ExactFM+companion preserved under awardsresumerun/small-e-save-check-20261201-a/preserved BEFORE further holiday/autosave. E reload/three UI histories pending;do not claim finance archive proves individual histories. No game/settings/runtime changes. Toolinggoal ACTIVE;tm_transport.py exists but untested/incomplete,do not admit as delivered.

## Second annual awards checkpoint - 1 December2026

User reached6June2009 FM15156 and confirmedALL3newhistories:UCLGoldenBoot/BestPlayer2008-09,GENERALBoot2009. BackgroundPNG confirmsEndrick/Real24goals27apps48points,old2008Marin retained;nativecounter/tiebreak replaynotdone. runtime-stats-20261201T210427940876Z actualcurrentrows1416/1240/2012. SECOND_CYCLE_2009_UI_PUBLICATION_PASS.json andAUTO_SAVE_COPYevidence. IMPORTANT autosaveoverwroteD:original7e99...notondiskanymore,currentD8d751c...copiedbyteexacttoUEFA_AWARDS_SMALL_2009_AUTO_A.fm,matchingcompanionexists;C246a63...unchanged. User askedNEW UEFA_AWARDS_SMALL_E.fm save/pause BEFOREreload;awaitreply. No gamewrites/settingschange. Then matchedsavecheck/reload,considerone2yearholidayto6June2011for2009-10skipregression,verifiedEcopy BEFOREholiday. Qualifierexclusiondecisionstillpending;do notchangeactiveawardpolicy/history.
ToolinggoalACTIVE,currentD05adapterdelivery84policy/23cases+333raw/52cases,noFMhooks. B02SDK5.0.0/66sources+60raw/32histories+6tests delivered,catalog82;rawcache transportstillNEXT,offlineonly. C07 ownconvertedFMtestawaitsreadiness,do notinterruptFM.

## B02 source/fixture checkpoint - 1 December2026

GoalACTIVE. tm_source.py+config/transfermarkt_sdk.json verifySDK5.0.0 all66Pythonfiles/currentHTTPX0.28.1 version againstoldsourceproof. All60retainedHTTPbodies exact,60uniqueGETs/32internalhistory requests;6testsPASS,zero network/DBwrites. Delivery TM_SDK_BINDING_DELIVERY_20261201.json;doc TRANSFERMARKT_RAW_CACHE_20261201.md+ENGINE_MAP/PROGRESS mirrored;catalog82. Rawtransportcache/SDKreplay/retry/rate/timeout/resume NOTyetimplemented. NEXT implementonecycle-scoped durable injectedHTTPtransport,notnewcollection;offlinefixtureallowed,realpilot remainsOFF untilpostwinterdecision. Headersoriginallyabsent;source timestamp aggregate only. Preserveoldprobe/data. Protected41/40,8legacy,16roles+matrix,userSI45 exact. NativeD05newactivityadapterdelivered -b84policy/23cases+333raw/52cases;optionalsettings+60owner/load/reset/callups/realholdtransport stillpending,noFMhooks. AwardsFM15156 userholiday6June2009andqualification-scope decisionpending;do notinterruptFM. C07 ownconvertedFMtestawaitsreadiness.

## Scoped activity adapter checkpoint - 1 December2026

ToolinggoalACTIVE. Newnative SuperleagueActivity bindsCOMPUID/world/generation,supportsNEWemptyinitializerhostexact1UID/otheractive0empty,andblocksGLOBAL E47D20dispatchforALLknowngroups. OFFnativepassthrough. Sharedleases heldthroughcallbacks;finallycleansnormal/error/exception andpropagatesnativeexception,not swallowed. Final-b84policychecks/23cases+333actualD68CB0rawchecks/52cases+4Python+7native rawforgery refusals PASS. Onlyactive+14changes inrawnonhostpath,poisonedsettingssafe,actualhostconstructionNOTtested. Delivery SUPERLEAGUE_ACTIVITY_ADAPTER_DELIVERY_20261201.json;newdoc+ENGINE_MAP/PROGRESS mirrored,catalog81. Protected41/40,8legacy,16roles+matrix,userSI45 exact. NoFMhooks/currentcareerchanges. CRITICAL:originalmanagerignoresAL;realnativehold/aborttransportrequiredBEFOREinstall. Optionalsettings+60continentalowner,archive/reset/callups/5-12-3/TVsavepending. Earlierpolicyonly-a preserved.
Awardsseparate:FM15156 userholiday6June2009andqualifier-exclusiondecisionstillpending;do notinterrupt/changeactivegame. C07 ownconvertedFMtestawaitsreadiness.

## Full original plan tracking checkpoint - 1 December2026

ToolinggoalACTIVE,incomplete. All37 originalplansections nowlinkedverbatim+sectionSHA inSTAGES;9missingcards restoredPLANNED(A09,B02,B07,B09,C07,C08,D06,D07,D10),notimplementedclaims. PLAN_STATUS.md/readablemap; runs/plan-scope-traceability-20261201-a/RESULT.json matches37sectionhashes/currentSTAGES. Currentgroupowner48,399checks/bridge16,954/3111scopeleases and9Python+12refusalsdelivered;catalog80. Next concrete scopedcreation/seedingadapters usingnewsharedgroup lease andexactABI,thenactuallifecycle/nativehold;C07 ownconvertedFMteststillawaitsuserreadiness,do notinterruptcurrentFM15156 awardssecondcycleholiday. Qualification-scope decisionpending;noactivegamechanges.

## Shared group scope owner checkpoint - 1 December2026

GoalACTIVE. Existing sg_owner_enter_group nowleasesHOSTandOTHER withsameworldgeneration/map/drain asregistration;callbackNULLwithserial STILLrequiresrelease. Protectedoldownerfiles under runs/superleague-group-scope-20261201-a/before. Currentowner48,399checks(8mixedstressworkers+1held);bridge61numericgroups/51hypotheticalhosts16,954checks/3111group leases;9Python+12currentcompiledrefusalsPASS. NoFMhooks/globalactivitysuppression/hostselection/nativeholdtransport. Protected41/40,8legacy,16roles+matrix,userSI45 exact,catalog80. Newcurrentevidence SUPERLEAGUE_GROUP_SCOPE_DELIVERY_20261201.json;oldpinnedreports historical.
Awards:FM15156 userholiday6June2009pending. ColdDthreehistoriesPASS;qualification-onlyDiony/Omonia confirmed;askedexcludequalifiersfor3UCLawards,decisionpending. Do notinterruptFM oraltercurrentpolicy/history.

## Award qualification-scope finding ? 1 December2026

ColdDthreehistories PASS;userholidayto6June2009requested/pending,do notinterruptFM15156. Confirmed2007/08BestPlayerDiony1612002947/Omonia460 UCL6apps5goals,sum45;authenticCcompanion showsQ1/Q2wins,Q3loss,thenUELQ4win+UELleague,NOTUCLleague. Nativecandidatepoolthereforeincludesqualification-onlywinner. Exactevidence QUALIFIER_ONLY_UCL_WINNER_SCOPE_CONFIRMED.json;newrawD76B60/AA4300x87dump. Award+7E35 forBestPlayer/DreamTeam,0forGoldenBoot;fullruntime threshold/weighting notreplayed. AskeduserexcludequalificationsforUCLGoldenBoot/BestPlayer/DreamTeam;decisionpending. Club-onlyfilter insufficient because eventualleagueentrants havequalifiergoals too. No currentpolicy/history/DB/runtime edits. Old2009/10notrecovered. IndependentD05ABIproofs delivered/catalog80,not actualglobal suppression;goalACTIVE.

## D05 initializer/seeding ABI checkpoint ? 1 December2026

ToolinggoalACTIVE. Empty-group originalD68CB0:225x86/26cases+5Python+7native refusals PASS;RET4/AL,notfullEAXboolean. Original managersD9D43A/D9DB9A active-byteguard/ignoreAL. NewE47D20seeding full157bytes+twoactualgetters+resetedge195bytes:20,749asserts/4096cases+5Python+8directrefusals PASS. ECX=manager+5F4owner,group stackarg,RET4;E47390ownedrecorder RET12. All256masks/mode0,1,2,255/null masks/direct-reset contexts tested;empty COMP count doesnotstop dispatch. No FMflags/modechanges/hooks/lifecycle/global suppression;host COMP/callups/TV stillpending. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalog80. Deliveries SUPERLEAGUE_EMPTY_GROUP_ABI_DELIVERY_20261201.json and SUPERLEAGUE_SEEDING_ABI_DELIVERY_20261201.json;docs/ENGINE_MAP mirrored.
Awards separately:User confirmedALL3histories afterfreshD load PID15156,503financialconfirmations. AskedONEholidayto6June2009 preservingD;awaitresult,do not restart/interrupt. Missing2009/10 recovery/BestPlayerweights/qualifierscope/reputationcause stillopen.

## Awards D cold-load checkpoint ? 1 December2026

User confirmed all THREE histories after fresh FM15156/launcher13308:UCL GoldenBoot/BestPlayer2007-08 and GENERAL EuropeanGoldenBoot2008. DsaveSHA7e99ce2d... matched503 financial confirmations;passive6June2008,nextLMend21May2009/general5June2009. Evidence D_FRESH_PROCESS_HISTORY_PASS.json in awardsresumerun. Cold firstcycle PASS;secondcycle pending. User asked ONE holidayto6June2009 preservingD;awaitreply,neverrestart/interrupt. Missing2009/10 NOT recovered;BestPlayerweights/qualifierscope/reputationcause open. WorkbenchgoalACTIVE;new225x86emptygroup proof needsfinalrefusals/docs,noFMhooks/globaldeactivation.

## General European Golden Boot UI checkpoint — 1 December2026

User now opened GENERAL EuropejskiZlotyBut. Background PrintWindow(verifiedFM,noforegroundchange) confirms2008historyrow:AlvaroMarin/Celta29goals33apps58pts;AndreSilva/Porto29/33/58;Malen/Roma28/33/56. Prior2007Totti/olderhistory retained. Native6June2008nextperiod5June2008–5June2009;currentcandidatepool0,not historical-score proof. No nativearchivegetter/calls/writes. Evidence GENERAL_EUROPEAN_GOLDEN_BOOT_2008_UI_AND_CANDIDATES.json underawardresumerun. Asked NEW UEFA_AWARDS_SMALL_D save/pause BEFOREreload;awaitreply. LMfirst2007/08,CsameprocessreloadandpostrollUI PASS. Cold/secondcycle/weights/qualifiers/2009-10 recovery stillopen;reputationunchanged.
Toolinggoal ACTIVE,currentbridge61values/51hypotheticalhosts7621asserts,7Python+12nativenegatives PASS,78catalogue. Next D05 must handle per-COMPcreation,not just hostcountryregistration(hostcountry callback could still create old host cups). Candidate proof:originalD68CB0 activeflag0/count0 path beforecreatingCOMP;actual ABI/cleanup/rawpath test needed,not yet implemented. DA17DD is beforeDA12F0returns and aftermasterconstruction;first map cannot be published only afterreturn if registrationmustalreadybe filtered. No FMhook/globaldeactivation/hostselection yet. Converter ownFM/globalPERSON/CREATE pending. Do not interrupt currentuser test or launch anotherFM.

## Captured map/owner bridge checkpoint — 1 December2026

Tooling goal ACTIVE. Final superleague_map_owner_checks -b authenticates actual61group report into TESTONLY780byte numeric fixture and ownedCowner.51hypothetical countryhosts EACH preserve exactly1host/suppressknownothers,drain thenreusepointersundernewownergen.7,621asserts/153OWNcallbacks,7Python+12direct native pre-owner refusals PASS. Captured pointers never dereferenced/called;observed FMepoch2 !=ownedgen1;nohostselected/FMlifecyclehooks/globaldeactivation. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalog78. Evidence runs/SUPERLEAGUE_MAP_OWNER_BRIDGE_DELIVERY_20261201.json;mirrors current. Next actual preregistration/init/reset/load/hold adapter plus C06ownFM/globalPERSON/CREATE. Fullgoal incomplete.
User awards6June2008paused. User opened LM-specificGoldenBoot;PrintWindowbackgroundcapture confirms2007/08entryretained postroll,NOTgeneralEuropeanBoot. Asked GENERALawardor unabletofind;awaitreply. Do not assume generalpassed/startnewholiday/restart. Initialoccludeddesktopcaptureexcluded. Evidence JUNE6_UCL_BOOT_UI_NOT_GENERAL_BOOT.json underawardresumerun. Cold/secondcycle/weights/qualifiers/2009-10 recovery stillopen;reputationsunchanged.

## Actual master-map read checkpoint — 1 December2026

Tooling goal ACTIVE. Final superleague_group_map decoder11tests and passive existingUEFA PID24216/6June2008 mastermap61groups/51countries/nativeepoch2 PASS;602VM_READcalls13,196bytes,no calls/writes/suspend/hooks. First160byteRTTIwindow guard refused adjacent0187F8B8 outside STREAMABLE17byte NULname;logical exact-name/structure pinning fixed,writerofadjacentword unknown. Oldread_annual_inputs unchanged. Allpointerevidence belongs only to this process/epoch;notportable/newsource admission. Final live194620110325Z;delivery runs/SUPERLEAGUE_MASTER_MAP_LIVE_DELIVERY_20261201.json. Old10testpins retained,historical. Protected41/40,8legacy,16roles+matrix,userSI45 unchanged;catalog77. Separate registrationowner -d24,236checks stillnoFMhooks/globaldeactivation. Next actualhost/lifecycle/refusal adapter,converter ownFM/globalPERSON/CREATE pending.
User awards remains6June2008paused,GENERALGoldenBoot2007/08 UIhistory question pending. LMfirst2007/08andCreload PASS;second/cold/weights/qualifiers/2009-10 recovery stillopen. Do not start holiday/restart automatically.

## Registration-owner and June6 awards checkpoint — 1 December2026

Tooling goal ACTIVE. Native SuperleagueRegistrationOwner copies maps,binds world+monotonic generation,leases host callbacks and returns nonblocking DRAINING until all finish. Unknown/stale/malformed/foreign/duplicate/capacity/overflow refuse. Final -d24,236 assertions,8stressworkers/8000callbacks+1heldworker/callback,2Python output guards PASS. -a/-b /WX failures retained,-c preliminary. Registration filter unchanged. No native FM lifecycle hooks/hold transport/live map-host admission/global suppression yet;do not claim all competition activity disabled. Source41/40,8legacy,16runtime+matrix,userSI45 unchanged;catalog77. See runs/SUPERLEAGUE_REGISTRATION_OWNER_DELIVERY_20261201.json and mirrored doc.
Separate user test:6June2008 PID24216paused;native threecups2008/currentstatsreset,GeneralGoldenBootnextperiod5June2008–5June2009. Asked UIhistory2007/08,awaitreply. LM C persistence previouslyverified. No newholiday/save/restartpending except UIquestion. June6native rollover is NOT proof of generalawardlaureates. Evidence JUNE6_NATIVE_ROLLOVER_NOT_GENERAL_LAUREATE_PROOF.json in awardresumerun. Cold/secondcycle/weights/qualifiers/2009-10 recovery stillopen;reputationsunchanged.

## Awards reload and diagnostic group map checkpoint — 1 December 2026

User confirmed UEFA_AWARDS_SMALL_C reload/BOTH2007/08LM awards retained. PID24216passive readback23May2008:dates22May,historyindexes23/24,all1466 UCL tuples exact. C unchanged SHA246a63ec...;same-process persistence PASS,cold/secondcycle/weights/qualifiers/2009-10 recovery pending. GENERALGoldenBoot actualdue4June2008;useraskedholiday6June,awaitreply,do not restartFM. Evidence C_RELOAD_UI_AND_NATIVE_PASS.json under ucl-awards-deferral-resume-20261201-a.
Tooling goal ACTIVE. New superleague_group_map.snapshot bounded callback-only decoder passes10synthetic-memory tests with realEXERTTI/getter and9raw layout guards.11fixturegroups,owner/backlink/order/count/generation/refusal guards;no process opened,no live map acceptance/lifecycleowner/adapter/hooks/global suppression. Prior112bootstrapx86+12Python+9directrefusals documented separately. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue76. See runs/SUPERLEAGUE_GROUP_MAP_DECODER_DELIVERY_20261201.json. Fullgoal incomplete;next controlledmap/lifecycle plus converter ownFM/globalPERSON/CREATE. No source/reputation edits.

## D05 bootstrap ABI checkpoint — 1 December 2026

Tooling goal ACTIVE. New superleague_bootstrap.py/native owned harness authenticates original new0046DDF1 and archiveDA19B4 callers: first stack args0/1 respectively;new manager literal1B1FAB0;load second LOW BYTE version>=100,upper bytes unknown.112 x86 checks+12Python(6new)+9direct native preallocation refusals PASS. Original DA12F0 body/resolver/allocators NOT executed. No runtime group reader/map/hook/global suppression;do not overclaim caller semantics for indirect edges. First /WX signed comparison failure retained -a;corrected -b. Evidence runs/SUPERLEAGUE_BOOTSTRAP_ABI_DELIVERY_20261201.json. Protected41/40,8legacy,16roles+matrix,userSI45 unchanged;no toolingFM/save/launcher access. User awards test separately: C23May2008 verified,395financial credits;await C reload and two nativeaward UI entries. No holiday/restart without user test step. Next group map/lifecycle plus pending converter ownFM/globalPERSON/CREATE;fullgoal incomplete.

## First native LM awards checkpoint 1 December 2026

User confirms23May2008 and all three LM award screenshots. First2007/08 entries now exist. Native ends21->22May persisted;GoldenBoot Diabate10/16,Lautaro9/17,Guirassy8/10 exact native ranking. BestPlayer Diony5/6/7.50,Lautaro9/17/7.24,Thuram5/14/7.14 exact counters;selection weighting open(Kane10apps/7goals/8.00). Do not claim all rules fixed or2009/10 reconstructed. C23May save requested;next verify C/companion,reload/UI,coldpersistence/generalGoldenBoot after5June. Tooling goal ACTIVE;no game changes from tooling. D05new staticcaller evidence under runs/superleague-group-map-20261201-a:globalmanager literal1B1FAB0 in new-path caller,argument semantics still require source/raw agreement. REAobjdump unavailable;no Java session started.

## PLAYER registry revision checkpoint 1 December 2026

Tooling goal ACTIVE. identity_registry.py revise requires fresh explicit selection,expectedold/newUID,actor/reason/evidence;newregistry keeps complete old entry and revision history. Ordinary collect still refuses conflicts. Shared queue validation checks actual decision receipts/nativeNAME/reviews;all queue+registry outputs refuse inside protected source before JSON/replayCSV.54tests and BOTH full-source CLI synthetic-ID revision/reuse PASS;both134historical selected queues validate finalcode. Same5000fixture fullchecks2.69s->0.32s,forgery still refused;notFMbenchmark. See runs/IDENTITY_REGISTRY_REVISION_DELIVERY_20261201.json. Protected41/40,8legacy,16runtime+matrix,userSI45 unchanged,no toolingFM access/native writer rerun.135historical guards stay active;pair83bothNAMEheld,otherentity/globalPERSON/CREATE/directlegacy/C06-FM/D05 pending. User awards test separately awaiting23May2008 after verified20May B;do not interrupt.

## Historical135 decisions checkpoint 1 December 2026

Tooling goal ACTIVE. Imported129bulk+1Biedrzycki+4later+1Kevin=135approved pairs from exact hash-checked parent receipts,including E:/FMKopie read-only archives. Active Workbench config binds270PLAYER endpoints each source.134pairs confirmed;pair83 Johan Arath Yilmaz41001663/41005499 both HISTORICAL_IDENTITY_REVIEW because nativeNAME refs missing. No whitelist or inferred names;all PLAYER edits including retirement blocked for that pair.46tests,270actual queue refusals,both134explicit retained selections PASS. Current26-action native payload exact prior full readback;native not rerun. Protected41/40,8legacy,16runtime+matrix,userSI45 and external receipts unchanged. See runs/HISTORICAL_DUPLICATE_IMPORT_DELIVERY_20261201.json. Remaining heldNAME/otherentities/TMrevision/globalPERSON/CREATE/directlegacy/C06-FM/D05. Separate user's small awards test: B from20May2008 verified,395receipts;await23May2008 readback. Do not interfere with that holiday.

## Historical duplicate guard checkpoint 1 December 2026

Tooling goal ACTIVE. Four approved PLAYER pairs are source-bound in Workbench/config/duplicate_decisions.json. Queue selection,TM registry reuse and canonical mixed batch reject old duplicates;GUI labels retained UID without auto-selection. 40tests and actual both-source queues PASS. Fresh26action/15op pair independently reads338421PLAYERs each;four DATs exact prior26 fixture. Protected41/40,8legacy,16runtime+matrix,userSI45 unchanged. No FM access under this delivery. See runs/HISTORICAL_DUPLICATE_GUARD_DELIVERY_20261201.json and DATABASE_HISTORICAL_DUPLICATE_GUARD_20261201.md. Remaining129/Kevin receipts,other entity identities,globalPERSON/CREATE and directlegacy/native routing are pending;do not claim universal duplicate protection. Source or code/policy changes require new reports and regenerated queues/plans,never rewritten pins. User awards test on UEFA_AWARDS_SMALL_A.fm continues independently toward20May2008;do not interfere.

## Awards latest running checkpoint ? 1 December2026

Fresh f797/95 package loaded PID21768. Native1->2July2010 correct4UCLperiod ends
25Aug2010->25May2011; actual laureates/deferral nearfinal NOT yet tested. Nonempty
all3 COMP_STATS observed; native index-resolver24ownedchecks and sample3UEFAgoals
in annual combined bucket PASS (not all-phases proof). PLAYER_STATS_INFO team-specific
alternate tuples matter. NO reputation repair, NO2009/10history reconstruction.
Large-career holiday slow; user preferred small freshcareer, then asked reputation
status/other test. Choice pending: combined smallcareer vs lateMay2011 readback.
FM close NOT confirmed; do not launch another FM or cancel holiday automatically.
New test would be England PremierLeague only/Small/July2007 TEST_X54EXT; derive
final date from actual awards, not fixed25May2011. Native+EXE+DB otherwise unchanged.
Evidence runs/ucl-awards-deferral-resume-20261201-a/DELIVERY.json, docs mirror updated.
Full workshop goal active by user-side resume, not complete. Awards remain priority.

## Awards work explicitly resumed ? 1 December 2026

User resumed individual UEFA award repairs. Broader Workbench goal remains paused.
Separate AwardsDeferralFix GUI opened; source PlayerAwardsFix package remains exact.
New f797 native / unchanged95 controller pair and actual GUI manifest parser PASS.
Existing companion reads: GraTestowaFull156=1July2010/1509credits, current AwardsA=
28May2011/2013credits, A1=4June2011/2013credits. Do not reuse old AwardsA July hash.
User chose GraTestowaFull156 for pre-final test; awaits pause/readback before holiday.
D7A1E0 reads full COMP+E0 list; 3-5 appearances are not proof of qualifier-only scope.
Actual laureates/stats and missing2009/10 recovery remain OPEN. No reputation/DB/EXE
changes, no full goal completion. Evidence runs/ucl-awards-deferral-resume-20261201-a;
see UEFA_PLAYER_AWARDS_RESUME_20261201.md. Earlier stop checkpoint retained below.

## SESSION STOP requested by user - 1 December 2026

User:finish checking awards and end session. Checks complete,PAUSE active goal;no
automatic resume,FMrestart,package replacement or remote writes. FM left as it was.
Awards: actual4June2011screens last2008/09;2009/10missing. Old per-day correction
UNDOES native+1day postponement. RAW7874AD10bytes and fourlog2011/145->144 confirm;
56new+31oldcore+25hookchecks reproduce/fix outsideFM. FullNEWmodule f797bd1b...
andunchanged95controller pair83/1150/2115+managed PASS. Active6758module remains,
NOnewlauncherpackageopened. DELIVERY runs/ucl-awards-deferral-20261201-a/DELIVERY.json;
UEFA_PLAYER_AWARD_DEFERRAL_20261201.md/mirrors. Missing2009/10NOT reconstructed;
3-5appearance statscope andactualwinners remainopen. GlobalGoldenBoot ends5June2011,
dayaftercurrentdate;doNotclaim this edition skippedfromJune4 alone.
NEXT on explicit resume: separatefullpackage/oldcompanionvalidation,earlierpre-final
checkpoint FMtest (notcurrentalready-pastJune4),thenstatsscope/history recovery.
Reputationaudit severe:19sourceapprovedexactBOTH;runtimeIberia9979/Atert9899/Sabah9908,
19+7canonicalfirst/type0;grey/temporaryplayers excludedfromPERSONscan,rootcauseOPEN,
noUIDclamp/newreputationsapproved. See UEFA_NEW_CLUB_REPUTATION_AUDIT_20261201.md.
Mainworkshop checkpoint:15ops26actions BOTH338421PLAYERs,57tests+8nativeforgeries
PASS,source41/40andlegacy8/runtime16+matrix/userSI45unchanged;BASELINE_RELOAN_DELIVERY.
D05registration129checks notglobaldeactivation. C06privatepackage awaits ownconverted
FMacceptance after userreadiness. NoLAApatch/EXEmodification. Ownsessions81055/16848/
58083terminal. Fullgoal NOT complete;only pause at user request.

## Same-owner reloan and user diagnostics checkpoint - 1 December 2026

Full tooling goal ACTIVE. Canonical loan-return-loan now closes same-owner baseline
return/new-loan:26actions15ops BOTH-source independent338421PLAYER readback each,
57tests+8direct native preoutput refusals PASS. PEOPLE/CLIENT/LANG byteexact prior24,
only loan replacements new. Writer592c57ed77b4eb31cb7e21bdcae7b0209ea8dd9430c0255f9cb3d0352bc2f4c8.
Evidence FM08-Database-Workbench/runs/BASELINE_RELOAN_DELIVERY_20261201.json;oldcode/logs preserved in run.
No PERSONcreate,defaults,source/career edits;source41/40,8legacy,16roles+matrix,userSI45
unchanged. C06package awaits own converted FM acceptance,no new launch. Remaining
SI/production/freecontracts/generalPERSON/TEAM/D05 remain;129x86D05registry proof
still not global suppression. Separate latest USER reputation audit CONFIRMED current
2011Iberia9979/Atert9899/Sabah9908 versus source4000/2000/4500.19source values exact
both variants;runtime19+7canonicalfirst/type0;grey-player/growth cause still unproven.
No UIDclamp/newreputations applied. See UEFA_NEW_CLUB_REPUTATION_AUDIT_20261201.md.
USER now reports individual award history missing2009/10(at4June2011),screenshots
last2008/09and3-5appearances. Read-only award capture17168 done at runtime-20261201T134958896466Z;
continue daily-manager/stat-scope/history diagnosis,no guessed historical laureates.
No own sessions remain:81055paired and16848native-refusals completed.

## D05 registration ABI checkpoint - 1 December 2026

129 owned x86 checks execute original D64280 and DA17DD slices;6 Python and4 direct native
input refusals PASS. D63120 ECX/stack suffix RET4,DA12F0 RET8;first-stack-byte gate meaning
UNPROVEN,do not reuse decompiler prototype. New immutable-pointer registration filter only,
NO native group reader/map owner/hold transport/hooks/global suppression. EmptyXML/nullfactory
still unsafe. Evidence FM08-Database-Workbench/runs/SUPERLEAGUE_REGISTRATION_ABI_DELIVERY_20261201.json;
SUPERLEAGUE_REGISTRATION_ABI_20261201.md/ENGINE_MAP and mirrors updated,catalog71.
Protected41/40,8legacy,16roles+matrix,userSI45,C06privatepackage46DB all reverified unchanged.
No FM or current career access,EXE/LAA unchanged. Full goal ACTIVE,not complete.
NEXT coordinated creation/reset/load/seeding/callup/group-identity adapter;5/12/3 andTVsave
also pending. C07 own converted FM test awaits user readiness,never interrupt current career.
Club friendlies/training question pending;do not invent answer. Run a compile warnings
retained,b79/c123 historical,d129 is final checked source. Session82265 completed.

## Atomic baseline-return/new-owner/new-loan scope - 1 December 2026

1Dec2026 RETURN->TRANSFER->NEWLOAN PASS;GOAL ACTIVE. runs/RETURN_TRANSFER_RELOAN_DELIVERY_20261201.json. Canonical14ops/24actions retainold22+twoatomictriples UID143067(owner458->1139 borrower458) /143118(owner452->1139 borrower915). Sourceoldloanrow/UID-1 exact;all3explicitreal/FMdates;noinventedterms. Newderivedwriter765a590b:both338421fullplayerreadback,13destinationrefs each,CLIENT/LANG exactold22,onebufferread/write,noPERSONcreate. Native removesreturnsBEFOREadditions/rebasesupdateordinal;row0remove+row1updateactualchecked.51tests+8finalnativeforgeries refusepreoutput. Syntheticfixtureonly,norealpilot/networkfetch. Accepted41/40,8CORE,16roles+matrix,userSI45unchanged;noFM/save/launcheraccess. StageB04scopeCORRECTED backGUI;writermetadata A07/B06/B08;previousB04labelhistorypreserved. Sameownerreturn/newloan,freecontracts,generalsamePERSON/globalidentity/sourcecoverage,C07foreign/TEAMruntime/D05stillpending. C06packageunchangedreadyforfirstOWNconvertedFMtest whenuserconvenient(nointerruptcareer). LAAonlydiagnostic,EXEuntouched. Sessions86323/16253terminal.

Full instructions: FmLauncher/documentation/DATABASE_MOVEMENT_RETURN_TRANSFER_LOAN_20261201.md. Existing same-PERSON guard remains;do not split this atomic change into conflicting repeated UID rows or infer real contract terms.

## Current NAME-reader derived writer regression - 1 December 2026

1Dec2026 CURRENT NAME READER+WRITER REGRESSION PASS;GOAL ACTIVE. runs/CURRENT_NAME_READER_WRITER_REGRESSION_DELIVERY_20261201.json. FreshderivedWorkbenchBatch4bf3e7f5:22actions13ops,BOTH338421players/full independent readback,all4DAT identical priorpaired22;9source-first/type0dest each. Current name-readback relationindexes/TEAMmodels;freshmanager+NAMEreports aftercorrectstalepinrefusals. Original41/40andlegacy8unchanged,noPERSONcreated/noFMaccess. batch_plan invalidplayerlookupindexnowfriendlyValueError;REDKeyError reproduced,17tests+currentvalidplanrecheckPASS. Oldwrong-index/stale-report scripts preserved;initialreceiptscriptinvalidMixedWriterentryrefused,canonicalWorkbenchBatchusedwithoutchangingnativeguards. ThisclosesfreshwriterregressionafterNAMEfix,NOTSI/FM/globalPERSON/repeatedperson/universalTEAM. C06package stillreadyforfirstOWNconvertedFMtest at runs/conversion-private-package-20261201-a;newDanechild,existingnativeDaneunchanged/ownINI,neverredirect. Userreadinessquestionpending,donotinterruptcareer. RemainingC07foreignfacts/TEAMruntime/globalPERSON/chronology/D05. Sessions84885/6722/24886terminal.


## Private converter package/native data path - 1 December 2026

1Dec2026 C06 ONE PRIVATE PACKAGE PREPARED;GOAL ACTIVE. runs/CONVERSION_PRIVATE_PACKAGE_DELIVERY_20261201.json. runs/conversion-private-package-20261201-a has1206files/2.098GB,590modern+590stock,unchangedE2eb/3f174 and16roles;newDane/db/WorkbenchConvertedEXT_C06_20261201 exact46files/finalworlda3be0e4a,displaymetadataWorkbenchConvertedEXT. Actual12config/catalog checks+11recheck,65runtime/self-pair checks+5refusals,10testsPASS. OwnINI/schema1/29rules modernON,otherfeaturesOFF. IMPORTANT correction:UserDataPath is catalog/skins path,NOTnativeFMredirect;firstlocalpackage checks existing UTF16nativeDane preference,NEVERwritesit. No unsupportedCLI/nativehook. Not fullyportableINI orisolatednativeprefs. PACKAGE verify beforeFIRSTlaunch only,pinsinitialsettings,noFM/GUIlaunch. Protected41/40,8CORE,16targets+matrix,userSI45exact.70catalogue/docs mirrored. Userreadinessquestionpending(donotinterruptcareer);NEXT C07newsmallItaly/summer NEWcareer only,notoldsaves. Remainingforeignfacts/TEAMruntime/writerfresh/globalPERSON/D05. Sessions30441/9037terminal;noownlongrunningtask.

Full instructions: FmLauncher/documentation/DATABASE_CONVERTER_PRIVATE_PACKAGE_20261201.md. No current career/FM process access or automatic launch while user test is running.

## C06 assets/catalog and verified existing GUI entry - 1 December 2026

1Dec2026 C06 ASSETS+CATALOG+EXISTING GUI PASS;GOAL ACTIVE. runs/CONVERSION_ASSETS_CATALOG_GUI_DELIVERY_20261201.json. conversion_assets.py ->runs/conversion-full-game-assets-20261201-a modern/stock590files EACH,2.062GB;modernfull reviewed footprint and same paths from originalJroot,excludeworkspaceextras. StockoriginalEFAs15/7;Game157f. conversion_catalog.py ->runs/conversion-catalog-20261201-a 46filecandidate;actualE2eb GameDatabaseCatalog.Read4checks3negative ONallow/OFFdeny,notnativepickerUI. CORRECTIONec.recipeALREADY /main:Program /target:winexe;proposedalternateentryrefusedBEFOREbuild,sourcepreservedruns/conversion-gui-entrypoint-20261201-a/before. source_era_gui.py nowinspects/reusesE2eb;actualCLR5checks Program.Main staticSTA,noMain/GUI/FM invocation. NOnewcontrollerneeded.92tests;69catalogue/docs4mirrors. Protected41/40,8CORE,16target+matrix,userSI45unchanged/noFMaccess. NEXT assembleoneprivatepackage:fullassets+DB+runtime+existingapphost+deployment/catalog+isolatedINI;preflight/relocation/ON-OFF thenFMreadyquestion(neverinterruptcurrentcareer). Candidatebinding ab6395db/currentworlda3be0e4a unchanged. RemainingC07foreignfacts/TEAMruntime/writerglobalPERSON/D05. Ownsessions57248/61041/11676terminal.

## C06 final database/runtime binding - 1 December 2026

1Dec2026 C06 FINAL DB+RELATIVE RUNTIME BINDING OWNED PASS;GOAL ACTIVE. runs/CONVERSION_FINAL_DATABASE_BINDING_DELIVERY_20261201.json. conversion_database.py new46file copy(3oldrootmetadata copiedtohistoricalSI_INPUT,newmanifest),external canonicalinventory finalworlda3be0e4a...;originalSERVER9948ec2f... andpostSIworld94c46f... separate. sourcecopy untouched45files. Fresh exactpair83/1150/2115native+managedpolicy/money/barriers. conversion_binding.py copiedDB+16relativeinputs ->runs/conversion-final-binding-20261201-a;candidate targetab6395db...NOTactive matrix/catalog. Actualcompletecontroller77runtime+156bindingchecks/2crossedidentity refusals;actualcodec396fixture108club finalworld roundtrip,notFM.86tests;66catalogue/docs4mirrors. Allprotected41/40,8CORE,16targets+matrix exact/noFMsaveorlauncheraccess. NEXT fullownedgameassets/stockgameUIprereq/newtarget/catalog/private deployment/FM;foreignfacts,TEAMruntime/retention,freshwriter/globalPERSON/sameUID,D05onlysuperleague stillpending. Ownsessions62067/59107/18561/77320terminal.

## Confirmed NAME export / actual C06 SI bridge - 1 December 2026

1Dec2026 NAME EXPORT ROOT FIX +C06 ACTUAL SI BRIDGE PASS. runs/CONFIRMED_NAME_EXPORT_POST_SI_DELIVERY_20261201.json. Only native/ExportPlayers first/last unconfirmed guesses clear;1551REVIEW statuses unchanged,noUIDwhitelist/noDBedit. Current run name-readback-fix-20261201-a:338421rows each/1508displayrows(1492first69last)clearonly;all7postSI CSV exact,currentCLASSICvsEXTplayers exact.26actualcompiledchecks+76tests+4x245managed/15negative pass. Bothfresh24290TEAMmodels exactlysamefacts,newindexes/candidates/fourwireJSONseeds exactprior. Oldseedoverview binarypin correctly refused beforeoutput;regeneratednotrewritten. FullpostSI RESULT PASS at post-si-native;user existing45file ack inventory exact,noeditor repeat. World94c46f... separateoriginalSERVER. Sources41/40,8CORE,16target+matrix,oldcopies unchanged,noFM/usercopywrites.64catalogue/docs4mirrors. GOAL ACTIVE;NEXT finalmetadata/newcopy/portableinventory/runtimepair/catalog target;freshwriter/regressions/otherTEAMruntime/foreignfacts/D05 stillpending. Ownsessions54621/69169/73272/83770/46906terminal.

## C06 actual SI review - 1 December 2026

1Dec2026 C06 FRESH SOURCE-GATES +ACTUAL USER SI OPEN/SAVE/CLOSE: runs/C06_SOURCE_GATES_SI_DELIVERY_20261201.json. New normal USER copy Dane/db/WorkbenchConvertedEXT;review-normal-db/REVIEW.json,USER_SI_CONFIRMATION.json. Structural readback PASS24290TEAM/230NATION/20LANG/stages/domestic;FULL identity HELD1/338421PLAYER FirstNameUID7740741 Vugar->Elcin already missingrefs. Same352658NAMEuid/text/refcounts,reordered3259/2158/333;exact legacy heuristicoffset10698560/index46870 reproduced,no true identity-change claim/no whitelist. SixCSVs exact. Allsources41/40,8CORE,16targets+matrix,C05/privatecopy exact.24tests+4x245managedchecks pass;controller e2eb unchanged.64catalogue/docs4mirrors. NoFM/source/usercopywrites. GOAL ACTIVE;next fix untrustedNAMEcomparison/fullSIbridge thenfinalpackage/foreignfacts/TEAMruntime/D05. Sessions94172refused+diagnostic22021/25447terminal;no pending editor request.

## TEAM01 common mixed destination guard - 1 December 2026

Latest scope:Workbench/runs/TRANSFER_TEAM_SOURCE_GATE_DELIVERY_20261201.json,current runs/transfer-team-gate-20261201-b. New transfer/loan/update/compound/manager destination actions in batch_plan require BOTH --classic-teams/--ext-teams current schema2 source models;check/execute rebuild/restore transfer_team_gate evidence. NativeMixedBatch independently validates full typedCLIENT FAMILY andSERVER chain/suffix/list/knownTEAM coverage given authenticated source boundaries;new target must exactslot0/type0. Contractowner/borrower/manager roles distinct;oldownerpreflight separate;noUIDequality/nameguess/parentreplacement. Nonfirst/unknownnewtargets require realreview,notautooverride.27checks actualfinalwriter cba7fbd0,134tests,6directnative pre-output refusals;actual22actions13ops EACHownbranch with9targetrefs and338421PLAYER independentreadback;all4DATs byte-exactoldcheckedpair. Readonlyparser/model artifacts unchanged. Newdispatcher aligns former2MiB default to existing32MiB operationbound,byteguards beforeload;commonmixed JSONparsedonce. Immutable2x8MiB framecache rechecks actualsource/model/code first;bindingcold13.4s/warm1.48s,fullpairedregression279s notFM/productionbenchmark. Currentlegacy8code/source41+40/16target+matrix unchanged;noFM/save/launcheraccess. Standalone historical probes/legacyquick paths preserved butNOTnewlyadmitted bythisgate. Remainingrouting/reviewednonfirst,otherTEAMkinds,initialruntime/retention,foreignfacts,C06guardedconsumer/review/actualSI/finalpackage,D05activity remain. GoalACTIVE,incomplete.

## TEAM01 EXT compiler/seed/finalization source consumers - 1 December 2026

Latest scope:Workbench/runs/CONVERTER_TEAM_SOURCE_GATE_DELIVERY_20261201.json;doc FmLauncher/documentation/TEAM_SOURCE_CONSUMERS_20261201.md. season_inputs CLI now REQUIRES --teams(current same-source model);candidate report schema2 has7NAMED roles,not dict order. Full domestic tables retain canonical nonfirst UID/order;table membership is NOT UEFA eligibility. Titleholders and108technicalslots use separate source-only gate. source_era_seed verifies fullcompiler inputs/outputs;C06 checked_seed restores same compiler model+gate. Both ownX54/EXT candidates+4native2006/2007seedsPASS;359retention/108clubs396fixtures8256nativebytes preserved.84tests+4x245independentseedchecks/15negativeeach;3candidate+6C06actualforgeryrefusals. EXT technical slots are NEW ownsource declarations,never rewrites of frozenCLASSIC/worldbindings. Current outputs runs/converter-team-gate-20261201-a. Old schema1candidates andchangedproducer pre-SIreviews arehistorical;freshguardedconsumer/review needed before actualSI,do not rewritepins or fabricate acceptance. No DBcopies/source/launcher/FM/savewrites;41/40sources,8legacycode,16targetinputs+matrix exact. Transfer/manager/nativewriter targets,otherTEAMkinds,initialruntime/retention,foreignfacts,C06actualSI/finalpackage,D05activity remain. Fullgoal ACTIVE.

## TEAM01 shared source-model and source-gate delivery - 1 December 2026

Latest scoped evidence:Workbench/runs/TEAM_SHARED_SOURCE_MODEL_DELIVERY_20261201.json. Current schema2 models and list reports under runs/team-shared-model-20261201-b/{CLASSIC,EXT}-teams/RESULT.json andmatching*-lists/RESULT.json. SourceStructure carries exact firstslot/order/signedserializedtype separately;top-level runtime relation/type/eligibility remain unknown. Both24290TEAMs covered,23586first/704nonfirst/582emptyCLUBs.43tests,266346independent.NETchecks each,hiddenKevinGUI,8model/cache and5pilot refusalsPASS. Hash-revalidated immutable cache is bounded2x32MiB andlocked;warm~0.93s versuscold5.4-5.7s. Newsuperleague_pilot requires --teams;superleague_native restores gate before buffers;old unguardeddrafts refuse. Approved20UIDs unchanged,BOTHsources gatePASS;all3buffers matchprevious independently checkedtechnicalcopy. source_team_gate.py is SOURCEONLY,not livecareer/sportingapproval;no parent substitution/tabletruncation. Older reports retained but stalecode/schema pins refuse:regenerate,never rewritepins. Legacytools/accepted41+40sourcefiles/16targetinputs+matrix unchanged,noFMaccess/noDBwrites. Remaining transfer/target/EXT/retention consumers,otherTEAMkinds,initialruntime/retention,C06actualSI/finalpackage,D05globalactivity remainpending. Goal ACTIVE,incomplete;noautomaticpause.

## TEAM01 source structure evidence ? 1 December 2026

Latest source facts:Workbench/runs/TEAM_SOURCE_STRUCTURE_DELIVERY_20261201.json. `club_team_source.py`/`family_team_tail.py` read ALL24168ordered source CLUB lists/24290TEAM slots in EACHownX54branch,including537blank embedded names resolved by fullsuffix inverse. Currentreports runs/team-serialization-20261201-a/{CLASSIC,EXT}-lists-d/RESULT.json.23586nonempty/582emptyCLUBs,648multi-team,704nonfirstslots. NativeC7D4A0 actual135byte x86slice proves sourcebyte signextension toTEAM+3C with512mockIOcases/62468checks;CA0340/C7C6B0/C6F330/C6F8C0 static chain pinnedEXE157f484b. Independent.NET266346checks EACH+18tests/realforgeryrefusals. Source first is exact recorded listslot0,notUIDequality/sorting/typeguess. `load` rebuilds source andchecks codepins. Opaque suffix rows8/14/20bytes and17flags preserved;source parser DOES NOT alter DBs. This supersedes source-layout-unknown only;RuntimeFirstTeamUid remains null,UefaEligibilityApproved false. Do NOT join source lists with another frozen/current world or label source facts observed runtime. Shared model/index/GUI,target/EXT/superleague consumers andinitial runtime/retention checks remain PENDING. Older partial list reports retained,not current admissions. Goal ACTIVE,no current FM access.

## TEAM01 derived native integration ? 1 December 2026

User resumed the continuous tooling goal on1December;it is ACTIVE,not complete. Evidence Workbench/runs/TEAM_NATIVE_TAIL_DELIVERY_20261201.json supersedes the older native-integration-PENDING statement for NEW Workbench derived builds only. native_export.py pins/replaces only the frozen GetNativeClubContractReference body in owned compiled copies;native/TeamTail.cs parses the full bounded tail/strict strings/whole-byte inverse. Original FM08-Database-Tools files remain untouched. Both own source exports/indexes match all24290FAMILY links,206342raw owner checks each;95checks against final reader andwriter EACH,50unit/consumer tests,22action/13operation paired exact native readback andfresh hidden GUI/forgery refusals PASS. Current models/indexes:Workbench/runs/native-team-tail-integration-20261201-a/{CLASSIC,EXT}-teams/RESULT.json andmatching*-relation-index/*-player-index. Prior-a/-b models retained history;stale overview/manager/NAME producer guards refuse,regenerate rather than rewrite pins.182ownership candidate diagnostics changed(42false mismatch statuses corrected);no wage/contract/verified-owner UID changes. Source StoredKind/firstTEAM/runtime type andremaining target/converter/superleague eligibility consumers still PENDING;no universal/production/SI/FM admission. Keep complete sporting TEAMs distinct from senior eligibility. Never use a diagnostic or equalUID/StoredKind as transfer approval. No current-career access under this delivery.

## TEAM01 source-tail correction - 30 November 2026

Latest report Workbench/runs/TEAM_TAIL_READBACK_DELIVERY_20261130.json supersedes earlier700unknown FAMILY links for current ownX54sources:complete sequential tail parser/whole-byte inverse now resolvesall24290each;4legacy candidate disagreements proved independently. Use new source model reports-b. Do not treat footer-14orFFmarkersearch as general FAMILY proof;optional TEAM names shift the footer. StoredTeamKind is source data,not yet verified runtime/firstTEAM eligibility. Legacy native ExportRelations/writer has NOT been updated;do not claim end-to-end fix. Fresh GUI/forgery and native-writer integration pending. User ended session;pause continuous goal after checkpoint,no automatic resume.

## TEAM01 diagnostic implementation - 30 November 2026

Use Workbench/team_identity.py for source-bound shared CLUB/TEAM diagnostics and optional queue_view --teams. Evidence runs/TEAM_IDENTITY_DELIVERY_20261130.json:24290rows per ownsource;23590exact FAMILY fields,700legacyfallbacks unknown. DAT tag10 and equal UIDs are NOT runtime type/firstTEAM proof. Frozen-runtime model matches40855canonical rows and preserves72sporting rows. Do not apply frozen pointers/types to a different source/world,or use diagnostic display as transfer/UEFA approval. Universal DAT firstTEAM/type mapping and remaining consumers are still pending;TEAM01 is PARTIAL,not complete. Sources/current career unchanged.

## Source-era conversion world identity - technical evidence30November2026

For new conversions distinguish ORIGINAL SourceEraDatabaseSha256 (source SERVER hash) from DatabaseSourceSha256 (existing mod-world identity: SHA256 of canonical json.dumps(sorted relative Path/Sha256 list,sort_keys=True) for ALL final DB files). Preserve WindowsPath ordering/legacy registration semantics. Finalize metadata first; keep inventory artifacts outside DB to avoid self-hashing. Never rewrite paid/frozen old-world bindings. SI acceptance requires actual user open/save/close confirmation plus independent post-SI native readback,not mtime or changed hashes. Isolated review and owned protocol checks do not admit an active catalog/package. Evidence FM08-Database-Workbench/runs/CONVERSION_FINALIZATION_AND_RUNTIME_PAIR_DELIVERY_20261130.json.

## Canonical secondary teams ? generalization TODO, user30November2026

Keep CLUB identity, canonical TEAM identity, CLUB first-TEAM relation and observed native TEAM type separate. A completed domestic sporting table must retain every canonical participant; UEFA eligibility remains an independent senior-first-team gate. Never solve reserve/youth cases with hardcoded TEAM UIDs, names/suffix guesses, ReserveHeuristicOnly, silent table truncation or substitution of the parent first team. Nonzero type alone is not proof of a specific reserve/youth category. Unknown or missing senior relations require diagnostics/review, not automatic creation or promotion. Develop one source-bound classifier for runtime allocation/table retention and Workbench exports/indexes/target selection/EXT conversion/superleagues as evidence permits. This is future common work, not proof that all consumers are implemented and not permission to modify accepted DBs. Evidence and test matrix: FmLauncher/documentation/LAUNCHER_TABLE_LOAD_FIX_20261130.md. Track the common backlog and acceptance in DATABASE_WORK_PACKAGES_20261130.md / FM08-Database-Workbench/STAGES.json -> TEAM01; keep status planned until all affected consumers pass. Current two-reader fix passed fresh FM22712 load; separate passive nonunique ranking observation remains under investigation.

## Annual intake PA distribution ? approved 28 November 2026

Keep the existing FM08 PA distribution in the next release. The release scope includes the tested opt-in annual club intake profile corrections with CA and PA preserved. Keep the existing Dynamic PA setting semantics and INI compatibility. Future PA distribution tuning is a separate proposal. Work permits stay outside this release. Evidence is indexed in FmLauncher/documentation/FOUR_FEATURES_PROGRESS_20261126.md.

## Whole-module database picker - correction approved25November2026

LATEST user decision supersedes the earlier OFF allow-list: modern UEFA ON
shows ONLY explicitly compatible EXT databases, with existing strict hashes and
rules checks. OFF hides modern-UEFA-only databases and leaves ALL other entries
from the native FM enumeration available, including uncataloged classic/stock
databases. OFF must not require classic file hashes, a CLASSIC catalog entry or
any nonempty classic allow-list. Identify modern-only folders through explicit
catalog declarations/metadata (including older UEFA_EXT manifests), not display
name/suffix guesses. Preserve native order/ownership and filter before count,
dialog/automatic selection; retain the zero-result rescan guard. No database
files/folders are deleted, moved, renamed or rewritten. INI schema unchanged.

## Whole-module CLASSIC/EXT database picker - approved24November2026 (historical)

User approved BOTH-mode filtering: modern UEFA ON shows only explicitly
compatible EXT databases; OFF shows only compatible CLASSIC databases and hides
EXT. Preserve one whole-module switch, not separate cup/finance/UI switches.
Filter before count/dialog/automatic selection and also zero-result native
re-enumeration. Suffix alone is not compatibility proof. Do not delete, move or
rename database folders to filter them; maintain distinct protected sources.
Evidence: FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124/CLASSIC_EXT_FILTER_APPROVED_20261124.json.

## Domestic UEFA Rules presentation - approved24November2026

User approved domestic league Rules showing BASE places from association ranking,
with an explicit explanation that EPS and European titleholders may change the
final allocation. Actual clubs and reasons for extra places belong in completed
season summaries. The coefficients panel continues to show ACTUAL allocation
only; no forecasts. Do not label base counts as guaranteed final league positions
when domestic cup winners or playoffs can change them. Reuse the reviewed access
policy without rerunning club selection/RNG or altering a frozen sporting plan.
Evidence: UEFA_UI_20261124/DOMESTIC_RULES_POLICY_APPROVED.json.

## Minimal domestic-pair exception in league-phase draws - approved22November2026

User approved retaining entrants and coefficient/holder-based pots, seeking ZERO sameassociation games first, then only the MINIMUM total domestic fixtures when constraints are infeasible. Explicitly log and persist the exception/result; do not silently reshuffle pots or relax other constraints. Solver resource exhaustion is NOT proof of infeasibility or minimality. Applies to future CL/EL/Conference phase draws, not already frozen past draws. Existing qualifying exception approval remains separate. Evidence: FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120/UEFA_PHASE_DRAW_COUNTRY_EXCEPTION_APPROVED_20261122.json. Actual 2008CL ENG5 in pot1 requires10outside endpoints, only8 available; all208qualifier winners/routes already checked.

## Current Kryvbas first-DRAW and initial participation identity - approved22November2026

User approved modern TEAM1800010005 (Ukrainian High League) for the initial sporting participant/DRAW label Kryvbas Kryviy Rih; preserve distinct old1889 and both club histories. Apply only future separate2025/26 and2026/27 start inputs, NOT active frozen J, no merge/name/retirement/history transfer. Evidence: FmLauncher\data\research\UEFA_FIRSTDRAW_RANKING_SOURCE_20261119\DRAW_IDENTITY_DECISIONS_20261122_105916.json. Previous reviewed2025 prefix/alias had1889; corrected as a new version preserving originals.

## New multi-date first-DRAW deployments

For the approved alternate start, new multi-date UEFA packages must ship explicit schema2 season bundle: native2006->2025/26, native2007->2026/27; missing or swapped inputs must refuse. Legacy schema1 behaviour remains solely for existing frozen companion compatibility and does not prove correct alternate initialization. Source reader21ownedchecksPASS2026-11-21, not early-startFM proof. Do not silently reuse2026/27 for February2007/native2006. Earlier matches still require engine simulation.

## Modern Krasnodar DRAW identity - approved21November2026

User approved FK Krasnodar UEFA DRAW label -> TEAM1800110052, preserve distinct Krasnodar-2000 UID484768. Source-to-UID binding only for separate2025/26 and2026/27 first-draw inputs; no club merge, native history transfer or changes to active frozen career. Evidence J:\FM08dev\FmLauncher\data\research\UEFA_FIRSTDRAW_RANKING_SOURCE_20261119\DRAW_IDENTITY_DECISIONS_20261121_172343.json

## Modern Romanian first-draw identity bindings - approved21November2026

User approved UEFA coefficient/DRAW label Universitatea Craiova -> TEAM1800110007, preserve distinct old1516; Farul Constanta -> TEAM1800110011, preserve distinct old1504. This is source-to-UID binding only for first-draw data (2025/26 and2026/27 as applicable), NOT permission to merge clubs, copy historical native points, rename or retire records. New datasets preserve current frozen career inputs and require compatible future package/newcareer. Evidence FmLauncher/data/research/UEFA_FIRSTDRAW_RANKING_SOURCE_20261119/DRAW_IDENTITY_DECISIONS_20261121_163100.json.

## Alternate initial-season clubs - user approvals21November2026

For BOTH next CLASSIC and EXT copies: approved reputations Zira4000, Araz-Naxcivan3500, Vikingur3000, Spaeri Tbilisi2500. REUSE Araz Naxcivan TEAM UID59008221 preserving history; do NOT create a new Araz or repurpose distinct MKT-Araz485433. Separate Vikingur remains approved, preserve GI Gota804 and LIFLeirvik130811. Existing venues only, engine-generated squads, SugarDaddyOFF. Club changes use one common list on ownnewCLASSIC/EXTsources. NewUID collisions, Araztypedcountry/senior/activefields, venueUIDs and native readback still required; approval is NOT completed import. Evidence FmLauncher/data/research/UEFA_INITIAL_DOMESTIC_SOURCE_20261120/ALTERNATE_CLUBS_APPROVED_20261121_153734.json.

## Vikingur alternate initial season identity - approved21November2026

User approved a SEPARATE Vikingur club for the alternate initial UEFA season in BOTH next CLASSIC and EXT copies. Preserve existing GI Gota and LIF Leirvik identities and histories; do not repurpose either UID. Same new UID in both variants after collision checks, existing venue, engine squads, SugarDaddy OFF. Approval is identity/action only, not approval of an invented reputation or proof of completed import. Evidence: FmLauncher/data/research/UEFA_INITIAL_DOMESTIC_SOURCE_20261120/VIKINGUR_IDENTITY_APPROVED_20261121_150938.json.

## UEFA alternate initial season - approved21November2026

For a career starting1February2007 in native UEFA2006/07, use the corresponding modern2025/26 season's initial participants, titleholders and FIRST-DRAW coefficients. Do not reuse future2026/27 first-draw inputs for this earlier initial season. Preserve native FM08 club/association histories; later rankings still evolve from that baseline with career results. Earlier matches must be simulated by the engine, per the existing user decision. This approval does not make cached/partially reviewed source facts or pre-start simulation implemented. Approved user reply21November2026: "Tak - dane wlasciwe dla sezonu2025/26".

## Shared UEFA club reputations - approved21November2026

User approved ALL15 proposed reputations for BOTH CLASSIC and EXT: Pafos/modern FK Astana5500; Noah5000; Sabah/Ararat-Armenia/Riga4500; Iberia/Elimai4000; Hegelmann/Panevezys/Liepaja/Struga3500; UE Santa Coloma2500; Atert Bissen/Mondorf2000. Apply ONE approved common list with identical fixed UIDs to NEW TEST_X45/TEST_X45EXT copies of their OWN TEST_X44/TEST_X44EXT sources. This also fixes the existing five EXT clubs'0reputation; no duplicate CREATE. Reuse existing stadiums, no imported squads, SugarDaddyOFF. Auda485686 and Differdange1228 renames remain approved in BOTH variants, preserving history. Approved source: UEFA_INITIAL_DOMESTIC_SOURCE_20261120/SHARED_CLUB_UID_VENUE_PLAN_V2_APPROVED.json; original pending V1 preserved.

## UEFA first draw historical club identities - user decisions 19 November 2026

Keep old FC Astana TEAM UID483066 distinct from modern FK Astana: first-draw own recent points0, explicit approved country-floor coefficient2750. Do not copy modern Astana12500 or repurpose its identity. Keep MKT-Araz Imishli TEAM UID485433 distinct from Araz Nakhchivan: first-draw own recent points0, explicit approved country-floor4587; do not import Araz Nakhchivan own2000 history. These are approved DRAW-input choices, not changes to native club/federation histories or proof of historical participation. Preserve V1/V2 data and add a new reviewed V3 dataset/proof.

## UEFA initial coefficients ? user decision 19 November 2026

Keep the existing FM08 club and association coefficient HISTORIES. Do NOT import
modern five-year histories or replace the native historical association baseline.
Use current UEFA coefficients ONLY for the first season draw pots/seeding, as
a separate explicitly sourced frozen DRAW input; never label an external UEFA
total as an observed native CLUB cache FLOAT/INT or invent annual history entries.
Later seasons evolve from the retained FM08 baseline with actual career results
and the modern scoring policy. Initial current-UEFA draw data gaps must be explicit;
no silent native/zero substitution. This resolves the19November baseline question.

# FM08dev: aktualizacja baz

## Native-ranking TV model - approved20November2026

User approved the explicit project model: official2026/27 value-pillar pools
EUR853000000CL/198000000EL/57000000Conference, distributed among36league-phase
clubs using36..1shares (sum666). Rank clubs with equal50/50weight for their
association-based market-proxy position and native club-coefficient position.
Market-proxy positions: association sporting-rank order, then club coefficient
within each association. Combined-rank ties: stronger club rank, then stableUID.
Use observed native career data, NOT external first-DRAW coefficients. Do not
invent TV contracts or ten-year history. Preserve official pool totals exactly
with integer EUR floor and deterministic largest-fraction EUR1 residuals.
Freeze inputs/ranks/quotes once per season/36club field, bind to world/policy,
persist receipts and never rerank/re-pay on reload. This NEW policy REPLACES
old Q1-Q4 and25-36 deductions, not an additional multiplier on top. Legacy
paid companions remain unchanged under their original versioned policy.
This is a user-approved approximation, NOT the actual UEFA media-market model.
Source/review: UEFA_MODERN_FINANCE_20261120/NATIVE_RANKING_VALUE_PROPOSAL.json.

## Contemporary UEFA premiums - user20November2026 supersedes prototype amounts

Implement the FULL official UEFA2026/27 premium set for CL,EL,Conference,
including knockout-phase playoff awards EUR1000000/300000/200000 per club.
This supersedes earlier no-extra-playoff-award/classic-rate prototype choices.
Official source: UEFA Circular48/2026 dated13July2026, preserved/hash-bound in
FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120. Historical EL round6
EUR170000/70000 remains inactive; modern qualifying fees are distinct rules,
not reactivation of that historical record. Preserve paid older save receipts;
new policy requires explicit versioning, currency conversion once and no repeats.
The initial request for a TV proposal was subsequently resolved by the approved
NATIVE_RANK50_V1 block above. Its explicit approval supersedes this earlier
pending decision and replaces Q1-Q4/25-36 deductions for the NEW policy only.
Never treat external first-DRAW totals as native financial-history facts.
Club changes still apply to BOTH database variants;
modern competition payout/module behaviour remains EXT-specific.

## Common club data in BOTH database variants - reaffirmed20November2026

Every creation or change of club data, club names, squads, people or contracts
must use ONE common change list applied to NEW copies of BOTH corresponding
CLASSIC and EXT sources. This includes the missing initial UEFA participant
clubs, not only older shared fixes. Use identical new club UID allocations
checked for collisions against BOTH sources; preserve existing identity UID.
Do not derive CLASSIC from EXT. Verify common fields agree after both imports;
keep competition definitions/access/runtime-only changes specific to EXT.
Do not claim a common club change delivered after updating only one variant.
User approved reusing485686 as FK Auda and renaming1228 Red Boys Differdange
to FC Differdange03; preserve both existing histories, do not CREATE duplicates.

## Dwa dodatkowe watki - decyzje uzytkownika 2026-11-19

Rownolegle z glownym celem UEFA opracowac: (1) przyrostowe zbieranie
transferow i zmian kadrowych, np. Transfermarkt API, dla paczek co miesiac
lub dwa; (2) sponsorow/dochody klubow i ich relacje do plac. Uzytkownik
zatwierdzil dla finansow dwa najwyzsze poziomy Anglii, Hiszpanii, Niemiec,
Wloch, Francji, Polski, Portugalii i Holandii. Najpierw odczyt, raport i
propozycje, bez samowolnej zmiany zaakceptowanych baz i bez automatycznej
publikacji/harmonogramu. Transfery stosowac potem jako wspolna liste
do ODDZIELNYCH nowych kopii CLASSIC oraz EXT; zachowac UID i bramki dubli.
Nie utozsamiac Future Income z roczna umowa sponsorska bez dowodu okresu.
Brak odpowiedzi pojedynczego zrodla nie oznacza odejscia zawodnika.

## UEFA wyjatek krajowy losowania - decyzja 2026-11-19

W kwalifikacjach LE i Konferencji najpierw rozdzielac kluby z tej samej
federacji, z uwzglednieniem WSZYSTKICH federacji mozliwych uczestnikow
nierozstrzygnietej pary. Jesli losowanie zgodne z tym warunkiem nie zostanie
znalezione, uzytkownik zatwierdzil wariant OpenFM: dopuscic taka pare
i WYRAZNIE odnotowac wyjatek w logu. Nie traktowac tego jako domyslnego
pomijania ograniczenia. Rozstawienie i pozostale walidacje pozostaja.
Nie mylic gotowego rdzenia losowania z wdrozonym adapterem gry; odbior
flagi wyjatku, logowanie oraz utrwalanie wyniku nalezy podlaczyc razem.

## UEFA zastepstwo po Gibraltarze - doprecyzowanie 2026-11-18

Przy PELNYCH corocznych kwalifikacjach najlepszy wspolczynnik UEFA wsrod
przegranych ostatniej rundy kwalifikacyjnej Konferencji uzupelnia WYLACZNIE
faktycznie wolne miejsce. NIE jest to stala gwarantowana dzika karta35+1,
nie odbierac miejsca prawidlowo zakwalifikowanemu klubowi ani nie dodawac37.
Pierwszy test z Rangers zamiast Lincoln pozostaje historycznym zatwierdzonym
wyjatkiem. To doprecyzowanie zastepuje niejasne odczytanie starszej reguly
jako obowiazkowego dodatkowego awansu w kazdym sezonie.

## Nazwy par baz - pozniejsza decyzja uzytkownika 2026-11-18

Identyczny numer dla wspolnej poprawki: TEST_X44 (klasyczna, bez wymogu
launchera) i TEST_X44EXT (nowe puchary UEFA). Dalej TEST_X45/TEST_X45EXT itd.
Sufiks EXT ma byc zgodny w folderze, XML, nazwie SI/grze i manifeście.
To zastępuje pomysl osobnych numerow44/45 dla tej samej poprawki.
Nigdy nie wybierac wariantu EXT automatycznie jako podstawy klasycznej.
Przy zapisie wskazywac jawnie odpowiednia podstawe kazdego wariantu.

## Dwa tory baz - decyzja uzytkownika 2026-11-18

Utrzymywac OSOBNO wariant klasyczny do zwyklej gry bez launchera oraz
wariant UEFA pod nowe trzy puchary i modul launchera. Wspolne poprawki
danych (np. imiona, duble, kontrakty) przygotowywac jako wspolna liste
zmian i stosowac do NOWYCH kopii obu odpowiednich podstaw. Nie wywodzic
wariantu klasycznego z bazy z nowymi rozgrywkami ani nie kopiowac do
niego Conference, pustego Intertoto i eksperymentalnych przydzialow UEFA.
Kazdy wariant ma wlasny manifest, hashe, zakres i osobne wyniki Native/SI/
nowej kariery/sezonu. Wspolna numeracja TEST_X nadal obowiazuje; aktualnie
zarezerwowano TEST_X44 klasyczna oraz TEST_X44EXT UEFA. X38 jest zaakceptowana
klasyczna podstawa; X39 zawiera dodatkowe zatwierdzone poprawki Ronaldinho
ale jej SI/nowa kariera nadal PENDING. X43 jest podstawa prototypu UEFA.

## UEFA pelne coroczne kwalifikacje - decyzja uzytkownika 2026-11-18

Po pierwszym zakonczonym tescie faz ligowych uzytkownik wybral PELNE
coroczne kwalifikacje i przeplywy pomiedzy trzema pucharami. To jest teraz
aktywny zakres kolejnej implementacji, zamiast uproszczonego ponownego
wyboru36klubow bez kwalifikacji. Zamrozona108obowiazuje tylko pierwszy
sezon prototypu. Kolejne sezony wymagaja wynikow krajowych, zwyciezcow
pucharow, obroncow trofeow, rankingu federacji, wyrównania wakatow,
rozegranych rund kwalifikacyjnych i trwalego stanu kazdego sezonu.
Starsze odlozenie kwalifikacji na pozniej zostalo tym wyborem zastapione.

Uzupelnienie tej decyzji: rosyjskie kluby sa DOPUSZCZONE wedlug rankingu
federacji (nie kopiowac wykluczenia Rosji z domyslnej polityki OpenFM).
Najpierw czytac rzeczywiste zakonczone wyniki kariery. Dopiero przy ich
braku dopuszczony jest wariant reputacji z niewielka losowoscia OpenFM;
wynik losowania utrwalic raz dla kraju i sezonu, bez ponownego losowania
po zapisie, wczytaniu lub ponowieniu kwalifikacji. Nie przedstawiac
zastepczej tabeli jako rzeczywistych wynikow ligi.

## Aktualny ciagly cel UEFA - decyzje uzytkownika 2026-11-18

Kontynuowac do konkretnej paczki gotowej do testow; cel utworzony w narzedziu
create_goal. PIERWSZA paczka testowa ma zawierac RAZEM Lige Mistrzow, Lige Europy
i Lige Konferencji; sama LM nie realizuje celu. Osobna baza dla NOWYCH karier,
kalendarz FM08; zachowac tozsamosci LM i Pucharu UEFA, utworzyc osobna Lige
Konferencji zamiast AKTYWNYCH rozgrywek Intertoto (historie zachowac).
Pierwszy test od ustalonych uczestnikow faz ligowych wszystkich trzech pucharow;
pelne kwalifikacje i ich przeplywy miedzy pucharami dodajemy pozniej (zgoda
uzytkownika). X40 to tylko rekord Konferencji, SI otwarcie/zapis PASS;
nie jest gotowym wdrozeniem rozgrywek.
Kalendarz pierwszego testu zaakceptowany: LM/LE8kolejek wrzesien-styczen,
Konferencja6pazdziernik-grudzien, KO luty-maj; koszyki wedlug UEFA.
Stawki LM/LE zachowac; Konferencja tylko konfigurowalny prototyp przyszlych
premii, nie aktywowac nieuzgodnionych kwot. Dodac5brakujacychklubow, uzyc
ISTNIEJACYCH stadionow, NIE uzupelniac kadr: generuje je silnik. Gibraltaru
nie dodawac; przygotowac propozycje STALEGO zastepstwa do decyzji uzytkownika.
Chronione: klasyczna zaakceptowana baza X38 i stabilny launcher R23.
Decyzje, watpliwosci i niejasnosci zglaszac pytaniami do uzytkownika; niezalezne
prace kontynuowac. Regularnie raportowac konkretne wyniki i przeszkody.
Nie mylic prywatnych kontroli technicznych z gotowoscia pucharow do testow.

## Stale rozwijanie mapy silnika i bazy wiedzy - decyzja uzytkownika 2026-11-18

Przy KAZDYM wdrozeniu, edycji i analizie zapisywac nowe wnioski, korekty
i istotne wyniki w odpowiednim rozdziale bazy wiedzy oraz rozwijac wspolna
mape silnika: FmLauncher/documentation/ENGINE_MAP.md. Mapa wskazuje funkcje,
adresy, sygnatury/ABI, struktury, zaleznosci i dowody w zakresie faktycznie
zbadanego tematu. Dla zmian bez nowych ustalen silnika aktualizowac opis
wdrozenia/status i odniesienie do istniejacej mapy; nie wymyslac nowych wpisow.
Wyraznie rozrozniac HIPOTEZE/PROJEKT, odczyt STATYCZNY, probe X86 poza gra
i potwierdzenie RUNTIME w FM; nie przedstawiać samej dekompilacji jako faktu
zweryfikowanego w grze ani kodu prototypu jako wdrozonej funkcji launchera.
Dolaczac sciezki do dowodow i identyfikator/hash badanego EXE lub referencji.
Korekty zachowuja slad poprzedniego ustalenia i wskazuja, co je zastepuje.
Nie edytowac zamrozonych eksportow REA/Ghidra; indeksowac je z bazy wiedzy.
Kanoniczna baza wiedzy jest w FmLauncher/documentation; utrzymywac zgodna
kopie zmienianych dokumentow w documentation. Baza wiedzy oznacza dokumentacje,
nie automatyczne zmiany bazy danych gry. Uzupelnienie jest czescia biezacego
zadania, bez otwierania osobnego szerokiego audytu ani ponawiania badan.

## Start bez rutynowego podsumowania - 2026-11-16

GRAJ uruchamia gre bez modalnego potwierdzenia/podsumowania wlaczonych funkcji.
Okna ostrzezen/bledow tylko przy rzeczywistych problemach. Zachowac walidacje,
zapis ustawien, guardy paneli i obsluge bledow; nie mylic braku podsumowania
z pomijaniem sprawdzen. Informacje o poprawnym uruchomieniu pozostaja w logach.

## Instalacja skorek tylko z zakladki Skins - 2026-11-16

Jedyna akcja instalacji/aktualizacji paneli: Skins > Basic > Create/update Ext skins.
Przyciski w szczegolach funkcji jedynie otwieraja Skins > Basic, bez zapisu skorek.
GRAJ wykonuje tylko odczyt gotowosci/hashow/jezyka paneli; nie instaluje ani nie
aktualizuje XML. Brak lub niezgodnosc paneli blokuje uruchomienie z instrukcja.
Zmiana jezyka FM wymaga aktualizacji z Basic przy zamknietej grze. Nie przywracac
automatycznej instalacji przy GRAJ ani bocznych przyciskow instalacyjnych/CLI.

## Szybkie skrypty gotowe natywnie - 2026-11-15

Rutynowe7operacji na istniejacych osobach/klubach wykonywac przez
FM08-Database-Tools/operations/quick/01_emerytura.py ..07_klub_menedzera.py
(wspolne quick_db.py/QuickNative.cs), zamiast budowac oddzielne adaptery.
CSV oraz wieleUIDobslugiwane; --source/--outputopcjonalne(domyslnie najwyzsza
publicznaTEST_X i nastepnaTEST_X). Przy znanej zaakceptowanej podstawie
podawac --source jawnie. Zawsze nowakopia; hashe zrodla, readback, raport
i XML; przerwanie paczki przy zlymUID przed utworzeniem wynikowej bazy.
7operacji po2rekordy NativePASS;8testowCSV;inverseCA/chainingloan/
rejectUIDPASS wVALIDATION.json. SI/nowakariera/sezon technicznych probek
sa osobnymiPENDING. Runtimecachepo hashach kodu; niebuildowac dla CSV.
Nie tworzaPERSON; imiona moga dodac wspoldzielone rekordyNAME(bez dubli osob).
Known guards: menago wspieranytype1, nie konwertowacplayerstaff/nie
tworzyc kopii; niejednoznaczneTEAM/FAMILY i wielokrotneumowywypozyczen
wymagaja decyzji; nie omijacwarunkow. Przy emeryturze kontrakt/kadra/loan/
future zwalniane; loan zachowuje wlasciciela i termy;CA/PA nie zmienia pensji.
540wczesniejszychwyjatkowplacowych pozostawicBEZZMIAN - najnowsza decyzja
uzytkownika; nie wznawiac ich poprawki bez nowegozlecenia.

## Dodatkowe skalowanie pensji wedlug CA - najnowsza decyzja 2026-11-15

Uzytkownik zlecil mnozenie KONCOWEJ aktualnej pensji: CA>190 x1;
CA180..190 x0.8; CA160..179 x0.6; CA140..159 x0.4; CA<140 x0.3.
Przy nakladajacych sie granicach180i160 przyjmujemy wyzszy przedzial,
co przekazano uzytkownikowi przed migracja. GBP/tydzien, zaokraglenie do
pelnego funta(polowki w gore). Migracja na X36 zachowuje130zatwierdzonych
emerytur, nie przywraca kontraktow. Mnoznik stosowac RAZ do koncowej
stawki bazowej; nie nakladac ponownie na juz przeskalowana pensje.
Limity225000dlaCA>190 i125000dlareszty oraz nizsze krajowe nadalobowiazuja.
Nie przywracac starych CA-only stawek(CA-30)*350/150 ani limitu300000.

## Szybkie operacje zbiorcze - zlecenie 2026-11-15

Zapewnic7polecen: emerytura UID(data2007-01-01), transfer gracza UID+klubUID,
wypozyczenie UID+klubdocelowyUID+koniec, nazwa klubu UID+nazwa, imiona gracza
UID+FirstName/LastName/CommonName, CA/PA UID+CA+PA, menedzer UID+klubUID.
Kazde obsluguje wiele wierszy CSV i samodzielnie wyznacza indeksy/relacje,
przygotowuje nowa kopie bazy i niezalezny odczyt. Bez tworzenia osob,
kasowania plikow i recznego ustawiania adapterow/indeksow. Zachowac istniejace
klauzule, pensje, oceny i inne pola nieobjete operacja. Jawne jednostki dat
(kalendarz FM08,bez automatycznego podwojnego przesuwania19lat). Nie uznawac
komendy za gotowa bez rzeczywistego zapisu i sprawdzenia na nowej probce.

## Sporne zmiany i duble - najnowsza decyzja 2026-11-15

W przyszlych zmianach kazdy przypadek watpliwy (tozsamosc, duplikat lub
inna niejednoznaczna zmiana) przedstawic uzytkownikowi OSOBNO, kolejno,
z proponowana decyzja i powodem. Nie rozstrzygac ich samodzielnie ani
domyslnie tworzyc nowej osoby. Rutynowe jednoznaczne zmiany kontynuowac.
Ta pozniejsza decyzja ma pierwszenstwo nad starszymi zasadami automatycznego
rozstrzygania konfliktow. Aktualna kontrola dubli poprzedza korekte plac.
Nie scalac automatycznie kandydatow po nazwisku, +/-1 dniu DOB ani roznicy
19 lat. Wymagac kontroli kolizji przed CREATE i wewnatrz jednej paczki.
PlayerCreationGuard wdrozony w scratch/prepare_missing_squads.py; inne
adaptery NIE sa przez to automatycznie objete - przed ich uzyciem dolaczyc
te sama bramke do planowanych CREATE na aktualnym globalnym eksporcie.
Korekta samych plac nie tworzy PERSON/kontraktow i zachowuje UID/liczebnosci.

## Nowe limity pensji - pozniejsza decyzja 2026-11-15

GBP/tydzien: CA SCIŚLE >190 moze miec maksymalnie225000. Dla pozostalych
gorny limit100000..125000; obecna korekta przyjmuje125000 jako maksimum,
zachowujac nizsze limity kraju/ligi. Nie przywracac starego limitu300000.
Do100000 bez zmian; gorna czesc skali kompresowana proporcjonalnie
w obrebie aktualnego kontraktowego poziomu rozgrywek, bez zmiany CA/PA.

## Launcher INI - zgodnosc konfiguracji, decyzja 2026-11-15

Od R14 ustawienia maja plik FmLauncher.ini obok EXE. WYMAGANA trwała
kompatybilnosc kolejnych wersji: odczyt starszych ustawien, jawny numer
schematu, domyslne wartosci nowych opcjonalnych kluczy, zachowanie nieznanych
sekcji/kluczy i komentarzy przy zapisie. Nie zmieniac znaczenia kluczy ani
numerow29regul w istniejacym schemacie. Nie obcinac ani nie nadpisywac
nowszego nieobslugiwanego schematu. Przy brakuINI odczytywac staryJSON.
JSONschema1 pozostaje zgodna kopia dla wczesniejszych wersji. INI ma
pierwszenstwo, gdy oba pliki istnieja. Zapisz/GRAJ zapisuje oba formaty,
z unikalnymi backupami i bez kasowania plikow; testowac roundtrip,
migracje, brak nowych kluczy, zachowanie nieznanych oraz blad zapisu.
Kontrakt konfiguracji ma byc uwzgledniany we wszystkich przyszlych pracach.
Grafika ma osobna zakladke po lewej; funkcje dwa niezalezne obszary
przelacznikow/szczegolow, zaznaczona karta ma odmienna cala powierzchnie.

R17: reczne Save/Reload usuniete ze stopki. Zapis przez GRAJ i przy zamknieciu
launchera; zamkniecie bez zmian nie przepisuje konfiguracji. Zly/nowszy plik
po nieudanym odczycie nie moze zostac zastapiony domyslnymi ustawieniami.
Ponowienie odczytu w Ustawieniach widoczne tylko przy bledzie konfiguracji.
Detekcja zmian musi obejmowac opcje tylko INI (np. TeamTalkReactionsEnabled),
mimo JsonIgnore w zgodnej kopii JSON. Schemat/29regul pozostaja bez zmian.

R18 UI wedlug korekty uzytkownika: neutralny lewy panel zgodny z motywem,
podwojna ramka zamiast granatowego wypelnienia. Kolejnosc: Ustawienia ze
sciezkami/trybem zaawansowanym (otwarte przy starcie), Grafika, Skorki,
Funkcje, Spolecznosc/linki. GRAJ po lewej pod nawigacja; mniejsza stopka
zachowuje stale zwijane logi i wsparcie. Szczegoly musza przeliczac szerokosc
opisow przy zmianie funkcji i rozmiaru okna, bez waskiej kolumny160px.

R20 Skins: Basic wykrywa oryginalne FM08/Steklo/Steklo Black i tworzy
warianty Ext Left/Right; katalog rozszerzony z4do6 o steklo_ext_left/right.
Noche/NocheExt nadal poza wsparciem. Advanced sluzy recznej integracji innych
ukladow, z mapa plikow/ID i7przykladami XML. Kanoniczny katalog ExtSkinCatalog
steruje tworzeniem i kontrola gotowosci; tworzyc dzieci oryginalnych rodzicow,
zachowac ich ustawienia fontow i autorstwo, nie kopiowac calej grafiki.
SkinPanelInstaller R20 obejmuje tez Frtt i nowy domyslny lewy/prawy uklad.
Instalacja tylko przy zamknietym FM, backup/readback/ochrona recznych edycji.
Skin installer/rollback nie kasuja plikow: nowe override przy rollbacku
otrzymuja odziedziczony bazowy XML; katalogi i pending zostaja zachowane.
Uninstall zablokowany. Nie uruchamiac starych instalatorow zawierajacych Delete.

## Korekta wynagrodzen importowanych graczy - decyzje 2026-11-15

Po potwierdzeniu wadliwego kraju-niezaleznego modelu(CA-30)*350/150
uzytkownik zlecil szeroki audyt, nastepnie JAWNIE go uproscil: zebrac
wszystkie IMPORTOWANE UID(nowi i reuse) i opracowac szybki wzor ligowy,
zmieniajac tylko pensje. Nie kontynuowac kosztownego audytu calego swiata,
staff/residualplayer ani pobierania rzeczywistych pensji kazdejosoby.
Kraje/poziomy musza miec jawne stawki i jednostki; przedimportem pokazac
efekt old->new i sumy plac. Czytac prawdziwy kontrakt poUID i sprawdzic
expectedoldwage/owner; nie uzywac slabych ownerfallbackow do zapisu.
Wypozyczenia zachowuja udzialy wplacach; brak kontraktu nie oznacza
zlecenia utworzeniaumowy. Korygowac nowakopie, zachowac SI/zrodla.
GBPtygodniowo - podane przez uzytkownika przyklady widelek najwyzszejligi:
Polska dobrzy1000-3000/gwiazdy3000-5000; Top5ENG/ITA/ESP/GER/FRA
dobrzy50000-100000/gwiazdy>100000; Argentyna dobrzy2000-7000/
gwiazdy8000-12000; Brazylia dobrzy5000-10000/gwiazdy>10000;
Holandia dobrzy10000-20000/gwiazdy20000-30000+. Pozostale kraje,
szczeble i gorne limity otwartych przedzialow musza byc jawnie oznaczone
jako propozycjeprojektowe, nie fakty zrodlowe ani zaakceptowane decyzje.

Pozniejsza decyzja tego dnia: uzytkownik po przegladzie widelek Serbia,
Singapur,MLS,Chorwacja,Czechy polecil "dobrze wdrazaj to do bazy".
Zaakceptowano wdrozenie przygotowanegomodelur2 jako szacunkuprojektowego,
co nie czyni stawek rzeczywistymi udokumentowanymi kontraktami.
WdrozonewX34:75629zmian,81juzzgodnych,540modelreviewbez zmian.
Nie powtarzac importu ani nie nadpisywac X34/SI. Nastepne korekty pensji
reuse operations/apply_verified_wages.py + hash-bound typedledger;
sam CSVzgenericexportem niejestdowodembezpiecznychadresowzapisu.

## NocheExt - wstrzymanie i wycofanie wsparcia R13 (2026-11-15)

Najnowsza decyzja uzytkownika: po bledzie czcionki i czarnym ekranie NIE
prowadzic dalszych prac ani zmian w Noche/NocheExt. Wycofac wsparcie NocheExt
z launchera R13: katalogu, listy obslugiwanych skorek, instalacji/regeneracji
i kontroli gotowosci. Pozostaja cztery warianty bazowe Ext i Steklo Black Ext.
Nie usuwac, nie przenosic ani nie zmieniac istniejacych plikow skorek/cache
lub ustawien gry. R12 i oryginalna Noche pozostaja chronione.
Ta pozniejsza decyzja ma pierwszenstwo nad starsza regula NocheExt z 13 XI.


## Zakaz usuwania - decyzja uzytkownika 2026-11-15

Doprecyzowanie uzytkownika 2026-11-15: zakaz dotyczy kasowania PLIKOW
i FOLDEROW oraz skryptow/komend, ktore moga je kasowac, takze temp/cleanup.
Uzgodnione zmiany rekordow WEWNATRZ NOWEJ KOPII BAZY (np. zastapienie
starego kontraktu lub wylaczenie emerytury przyszlego menedzera) sa dozwolone.
Nie jest to zgoda na kasowanie plikow zrodlowych ani zaakceptowanych baz.

Nie kasowac zadnych plikow, katalogow ani innych zasobow plikowych.
Nie tworzyc, nie generowac ani nie uruchamiac skryptow lub komend, ktore
moga kasowac pliki lub foldery. Nie rozszerzac istniejacych skryptow o takie operacje.
Zakaz obejmuje rowniez pliki tymczasowe, katalogi robocze, backupy,
automatyczne sprzatanie oraz kasowanie po bledzie. Nie obchodzic zakazu
przez inna powloke, biblioteke, narzedzie ani proces potomny.
Etapy wymagajace usuwania pozostawic niewykonane i jawnie opisac.
Ta decyzja ma pierwszenstwo nad starszymi procedurami sprzatania/usuwania.

Przed praca sprawdz wznowienie.md i wskazany aktualny checkpoint.
Dla modernizacji baz stosuj [reguly decyzji](FM08-Database-Tools/docs/DATABASE_UPDATE_RULES.md)
oraz [procedure importu](FMExt/IMPORT_LIG_KROK_PO_KROKU.md).
Wczesniejsze konkretne decyzje uzytkownika maja pierwszenstwo nad domyslnymi.
Typowe konflikty i kaskady liczebnosci rozstrzygaj bez ponownego pytania;
slad decyzji i jawne luki zapisz w raporcie. Nie oslabiaj technicznych walidacji.
Nie nadpisuj zaakceptowanej bazy ani zapisu SI. Native/SI/nowa kariera/sezon
maja osobne statusy. Zmiana samych danych nie wymaga ponownego pelnego builda.
Polska:90minut ma pierwszenstwo nad API. Wspolny cache zachowuje surowe odpowiedzi.
Reguly i JSON polityki nie oznaczaja gotowego uniwersalnego importera.

Nowe kluby: Sugar Daddy zawsze OFF. Przy najbliższym imporcie wyłączyć odziedziczone flagi we wszystkich wcześniej dodanych klubach; jawny zapis i niezależny odczyt, bez zaufania do szablonu. Decyzja użytkownika2026-11-09.

Nazwy nowych baz testowych: TEST_X1, TEST_X2, TEST_X3, itd. Ten sam krotki identyfikator dla folderu, nazwy w SI/grze i pliku XML. Opis krajow i zmian tylko w raporcie/manifescie. Numeracja wspolna dla kolejnych paczek; nie nadpisywac istniejacych wersji. Decyzja uzytkownika 2026-11-09; od nastepnej bazy, obecna B1 zachowuje nazwe.

Kadry niepelne: Nie szukamy na sile brakujacych zawodnikow. Importujemy potwierdzone profile; jawne luki zostawiamy silnikowi do uzupelnienia generowanymi graczami. Niedobor osob lub GK sam nie blokuje importu. Nie tworzymy fikcyjnych profili ani dat i nie oslabiamy technicznych walidacji. Decyzja uzytkownika 2026-11-10.

Launcher i skórki dev: użytkownik2026-11-11 zlecił agentowi samodzielne aktualizowanie naszych wersji dev. Rutynową instalację/aktualizację czterech skórek Ext w Dane/skins wykonuje agent przez sprawdzony instalator z backupem/readback; nie przerzuca tego kroku na użytkownika. Dopuszczony bezpieczny restart wyłącznie naszego launchera dev (grzeczne zamknięcie/zapis ustawień, kopia config, ponowne otwarcie); nie zabijać ani samodzielnie zamykać gry FM. Oryginalne skórki, stabilny launcher i zaakceptowane bazy/SI pozostają chronione. Systemowe ograniczenia uprawnień nadal obowiązują.

Kolejność następnych paczek: przed masowym pobieraniem kadr ustalić pełną obsadę klasycznych lig, kaskady według końcowych tabel poprzedniego sezonu oraz tożsamości klubów i rodziców rezerw. Zamknąć jedną listę klubów, w tym kandydatów koniecznych do uzupełnienia miejsc, i dopiero dla niej zbierać zawodników. Późniejsze braki uzupełniać wyłącznie jako przyrostową listę konkretnych klubów, z użyciem cache; nie pobierać ponownie kraju ani całej paczki. Nieweryfikowalne dane osób pozostawić jako jawne luki dla silnika. Nie osłabiać walidacji technicznych. Decyzja użytkownika 2026-11-13.

NocheExt: decyzja użytkownika 2026-11-13. NocheExt jest wspieranym wariantem Ext dziedziczącym oryginalną Noche. Każda przyszła zmiana wspólnych paneli i katalogu instalatora ma obejmować także NocheExt, z tymi samymi opcjami i językiem gry (polski -> PL, pozostałe -> EN). Oryginalna Noche i jej zasoby są chronione; nie kopiować masowo grafiki do dziecka. Instalację wykonuje agent transakcyjnie z backupem/readback. Aktywna gra nadal blokuje instalację; nie obchodzić guardu ani nie zamykać FM.


Aktualizacje dla uzytkownika: podczas pracy informowac regularnie, przy dluzszych etapach mniej wiecej co minute, o konkretnej czynnosci, wyniku lub blokadzie. Decyzja uzytkownika 2026-11-15.


## Styl pracy i zglaszanie blokad - decyzja uzytkownika 2026-11-15

1. Blokade dostarczenia wyniku zglaszac natychmiast po wykryciu: co nie dziala,
   jaki etap zatrzymuje, czy zmieniono pliki/dane oraz proponowany nastepny krok.
   Nie czekac na pytanie uzytkownika i nie ukrywac blokady pod statusem "pracuje".
2. Samodzielnie wykonac krotka diagnoze oczywistych przyczyn. Jesli rozwiazanie
   wymaga nowego narzedzia, duzej analizy lub zmiany podejscia, najpierw pokazac
   wyniki i warianty uzytkownikowi, zanim rozszerzy sie zakres prac.
3. Jeden glowny cel: obecnie paczka sztabu. Zadania rownolegle maja zamkniety
   uzgodniony zakres; nie otwierac kolejnych analiz bez uzgodnienia.
4. Podczas aktywnej pracy aktualizacja mniej wiecej co minute: konkretny wynik,
   aktualna czynnosc i przeszkoda. Jesli nic nie dziala w tle, napisac to wprost.
5. Oddzielac statusy: dane zebrane -> import wykonany -> kontrola techniczna ->
   paczka do testu uzytkownika. SI, nowa kariera i sezon maja osobne wyniki.
   Gotowe narzedzie lub plan nie oznacza gotowej bazy.
6. Bez nieuzasadnionych terminow. Podawac pozostale kroki i niepewnosci.
   Nie obiecywac bliskiego konca przed usunieciem znanej blokady.


## Zakres aktualizacji sztabu - decyzja uzytkownika 2026-11-15

Aktualizujemy WYLACZNIE glownego menedzera / pierwszego trenera pierwszego
zespolu seniorow. Wykluczone sa asystenci i pozostaly sztab oraz druzyny
rezerw, B/II, Next Gen i zespoly mlodziezowe/U18/U19/U21/U23.
Przynaleznosc do rezerw/mlodziezy ustalac po potwierdzonym rodzaju TEAM,
rodzicu i udziale w rozgrywkach; sama nazwa nie przesadza o wykluczeniu.
Uzgodniony zakres dotyczy kolejnych pobran, planow i importow. Nie prowadzi
sie dalszych prac nad asystentami ani poprawkami ich rol. Nie usuwa sie juz
zebranych danych ani samowolnie nie cofa zmian w zaakceptowanych kopiach.
Literalne 'Manager' dyrektora klubowego nie oznacza glownego trenera.
Bledy laczenia klubow z ID zrodla zglaszac jako brak pokrycia, a nie jako
brak trenera w rzeczywistosci. Aktualizacje sa przyrostowe i uzywaja cache.


## Priorytet paczki glownych trenerow - decyzja uzytkownika 2026-11-15

Najpierw WSZYSCY glowni trenerzy pierwszych zespolow seniorow w dwoch
najwyzszych poziomach naszej klasycznej bazy dla krajow, w kolejnosci:
Anglia, Argentyna, Brazylia, Chile, Holandia, Francja, Hiszpania, Grecja,
Polska, Niemcy, Wlochy, Belgia, Portugalia.
Asystenci, pozostaly sztab, rezerwy i mlodziez pozostaja poza zakresem.
Zamknac kanoniczna liste klubow wedlug aktualnych przydzialow w bazie,
zweryfikowac wszystkie laczenia ID zrodel (w tym brakujace Italy TMID),
nastepnie uzyc cache i pobierac tylko konkretne braki. Raport pokrycia
wedlug kraju/ligi musi odroznic importowanych trenerow, przygotowane dane,
luki i wykluczone zespoly. Nie przedstawia sie czesciowej paczki jako pelnej.


## Pomoc uzytkownika w tozsamosciach trenerow - 2026-11-15
Uzytkownik dostarcza WYLACZNIE nazwisko z listy oraz UID znalezione w8.0.2,
albo wynik nie znalazlem. Nie wymagac od niego dat, typu osoby, narodowosci,
klubu ani pozostalych kolumn. Te fakty agent odczytuje i weryfikuje sam po UID.
Uproszczenie dotyczy pracy recznej uzytkownika, nie usuwa technicznych guardow
importera. Nie uzalezniac paczki od recznego uzupelnienia reszty arkusza.


## Trenerzy jako NOWE OSOBY - nadrzedna decyzja uzytkownika2026-11-15

ZAKONCZYC dopasowywanie tozsamosci, deduplikacje, badanie czy stary profil
istnieje i reczne kolejkiUID. Dla wszystkich potwierdzonych wybranych glow-
nych trenerow tworzyc NOWE profile i przypisywac je do pierwszych zespolow.
Uzytkownik jawnie zaakceptowal istnienie starszych profili tej samej osoby.
NoweUID alokowac sprawdzonym mechanizmem bez kolizji technicznych.
Zachowac scope13krajow/dwa poziomy/seniorzy; bezasystentow/rezerw/mlodziezy.
Nie wymyslac osoby przy potwierdzonym wakacie lub braku nazwiska trenera.
BrakDOB2osob jest jawna luka i nie blokuje476kompletnych profili.
Pozostaja walidacje struktury i zakresu zapisu; nie wracac do identityQA.
Nie tworzyc dalszych arkuszy/pomocniczych formatow dla uzytkownika bez zlecenia.
Kolejna paczka ma tez poprawic stadionJuventusu i wylaczyc niemiecka blokade
FAKE_NATIONAL_TEAM771 w NOWEJ kopii, bez nadpisywaniazaakceptowanejX30/SI.

## Korekta duplikatow znanych trenerow - pozniejsza decyzja 2026-11-15

Uzytkownik zakwestionowal tworzenie nowych kopii jednoznacznie znanych
trenerow (Mourinho, Spalletti). Ta korekta ma pierwszenstwo nad powyzszym
bezwzglednym CREATE AS NEW: wykorzystac juz zapisane, zweryfikowane
dopasowania istniejacych menedzerow typu1 zamiast ich nowych kopii.
Nie wracac do masowego szukania tozsamosci, konwersji zawodnikow ani kolejek
recznego UID. PlanV7 ma86takich dopasowan dla476utworzonychprofili.
Mourinho4211801, Spalletti705161 sa juz potwierdzeni; nie pytac ponownie.
Zachowac wartosciowe istniejace oceny i preferencje tych trenerow; nie
zastepowac ich domyslnymi zerami. PublicznaX32/SI sa chronione; korekta
nie zostala jeszcze wykonana i wymaga nowej kopii, nie nadpisaniaX32.

## UEFA Gibraltar replacement - approved18November2026
First three-cup test: Rangers replaces Lincoln Red Imps. Permanent project rule:
additional Conference place to highest UEFA-coefficient club eliminated in the
last Conference qualifying round. Not a fixed Rangers berth or fair-play access.
Five new clubs reuse venues and have NO imported squads (engine generation).

## UEFA discipline - user decision18November2026
First package MUST implement exact disciplinary points including second-yellow
dismissals. Aggregate approximation rejected. Native per-player distinction is
now statically mapped/owned-tested; this alone is not live-game confirmation.


## UEFA historic EL round6 money - decision19November2026
User rejected moving the old proper UEFA Cup round6 appearance EUR170000 / winner EUR70000 to the modern Europa League qualifying playoff. Keep that historical award INACTIVE; modern ELQ3/ELQ4 and league-phase playoff carry no such invented premium. Other approved classic rates and full TV remain in scope. Conference money stays a disabled configurable prototype until separately agreed.

## Modern CL TV policy - approved19November2026

Use full TV multiplier for final league-phase positions1..24, including clubs
eliminated in the extra playoff; positions25..36 receive half. Separately,
direct league-phase entry has no qualifying deduction; entry at Q4 uses5/6,
Q3 uses5/7, Q2 uses5/8, Q1 uses5/9. These four modern entry-round factors
are the user's explicit project rule, NOT a claim that FM08 had a Q4/type7.
Convert the base amount first, multiply/truncate, apply the league-position
half, then preserve the existing native NATION+F4 conditional half. Capture
exact entry round, final league position, prices and credit receipts in the
same season/world so reload cannot change or repeat the payment. Do not
restore the earlier proposed clamp where Q3 and Q4 shared the same factor.

## First fixed-cohort CL TV origins - decision19November2026

The user REJECTED treating every first-season Champions League participant
as a direct entrant. Reconstruct each retained participant's historical
qualifying ENTRY round (direct/Q1/Q2/Q3/Q4) from the source season of the
frozen cohort, preserve evidence and apply the approved modern TV factors.
Do not invent or replay match results to supply that origin. Missing or
ambiguous origins require an explicit user decision, not an implicit direct
entry fallback. Later seasons use the actually played career qualifiers.
No InitialLeagueOnly/direct-entry financial exception is approved.

## Full qualifying from the FIRST career season - decision19November2026

The user explicitly superseded the initial fixed108 league-phase shortcut:
FULL qualifying and cross-cup flows are required from the FIRST season of a
new career as well as all following seasons. Historical fixed108 tests remain
evidence for phase/bracket/save mechanics, not the production initial field.
TV origins must follow the actual qualifying entry routes; no all-direct
first-year exception. Historical source-cohort origins remain reference data.
Initialization must explicitly handle different career start dates, including
01February2007. Determine the active UEFA season and treatment of rounds
before the chosen start date; do not silently hardcode July2007, skip rounds,
reuse future participants, or replay already completed stages after load.

## Career starts after past UEFA rounds - decision19November2026

The user chose ENGINE SIMULATION of UEFA matches before the selected career
start date, including a1February2007 start. Reconstruct the ongoing season's
qualification, results, progression, coefficients and payouts consistently
through that date; do not import actual historical match results instead.
This does not authorize postponing all past rounds until after the start or
skipping them. Calendar/source-season identity and simulation ordering must
be explicit; a save/load must not simulate or pay those rounds a second time.

## Unassigned qualifying units: coefficient byes - decision19November2026

The user chose coefficient-based byes, NOT OpenFM's low-reputation global
club pool, for the actual native53-association access shortfall: one CL and
two Conference initial qualifying units. Advance already-qualified clubs
from the corresponding earliest round by the frozen UEFA club coefficient
order; retain explicit source/target entry receipts. No extra club/country,
invented match/win/coefficient/payment or guaranteed37th phase participant.
Rebalance entry counts and the supported qualifying shape so every actual
club has one route and each league phase remains36. The permanent Gibraltar
replacement for an ACTUAL vacant Conference phase place remains separate.


## Current UEFA competition names in NEXT EXT database - user20November2026

Update the existing1301394/1301396/99000001display names to UEFA Champions League / UEFA Europa League / UEFA Conference League. Polish language18uses Liga Mistrzow UEFA / Liga Europy UEFA / Liga Konferencji UEFA with proper Polish spelling; other language blocks use EN. Full/short/abbreviated names are staged by operations/stage_uefa_competition_names.py with typed record readback and exact inverse. Preserve UID/native COMP/history/suffix bytes. Integrate into a NEW EXT copy alongside corrected initial allocation; never modify accepted X44EXT/SI or derive/edit CLASSIC through it. A staged LANG requires its bound source hash; if another data edit changes LANG, rerun the transformation instead of applying stale bytes. Staging is not SI/game acceptance.


## Actual UEFA allocation display ? user decision 23 November 2026

The federation coefficient panel must show ONLY the actual allocated places for the displayed season, matching that season's frozen modern access plan. Do not add a next-season forecast. Explain additional places, titleholder routes, cup-winner effects and reseating in the allocation summary, with an explicit season and source. The panel totals and summary must agree with the same persisted plan; never mix stock FM08 quota numbers with modern allocations. Evidence: FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120/UEFA_ALLOCATION_UI_ACTUAL_ONLY_APPROVED_20261123.json.


## Database Workbench and deferred transfer pilot - 30 November 2026

Superleague match/TV requirements - approved30November2026: use current UEFA Champions League2026/27 normal-time rules (5substitutions,12bench,3in-play stoppages;half-time free). Full stoppage enforcement is a NEW required adapter,not delivered by existing MatchRulePatch5/12 getters. Do not silently downgrade to3from7 or5unlimited windows. No lineup nationality limit;preserve club/player nationalities. No per-match win/draw bonuses. User chose CONTEMPORARY REAL PremierLeague GBP,not FM08-era amounts,and explicitly approved proposal runs/superleague-tv-proposal-20261130-a: TV poolGBP2917700000 per20club league,excludeGBP224000000centralcommercial; equalTV+equal-facility allocationGBP106405000perclub plus final-position merit20..1sharesGBP3760000each. Annual totals GBP181605000first/110165000last. Facility distribution equally is the APPROVED PROJECT APPROXIMATION,not actual PL match selections. Published2025/26table rounded toGBP100000;model does not claim undisclosed exact contract sums. Preserve original proposal,freeze a new approval artifact;no cash credits until unit conversion,schedule/receipts and no-double-payment checks are implemented. Existing sponsors preserved. Future multiple-league pool scaling undecided. Evidence config/superleague_match_policy_20261130.json and config/superleague_tv_approved_20261130.json. Earlier proposals3from7/zeroTV were rejected and must not be installed.

Superleague TV schedule - approved30November2026: user approved12monthly equal installments plus final-position merit once at completion. Separate policy FM08-Database-Workbench/config/superleague_tv_schedule_20261130.json preserves the immutable annual model. Technical dates July1..June1; exact integer rounding conserves106405000GBP perclub. Pure obligation/event IDs are NOT native paid receipts. Earlier simulated season obligations require verified bootstrap and persisted receipts before any credit; no blind arrears replay. Final merit requires completed matching full20club table,not reputation/current places or approved member order. Native money units,atomic credits,receipt serialization and FM acceptance remain required. No current career changes.

Latest superleague direction - user30November2026: NO promotion or relegation also in the expanded design. Leagues are parallel closed competitions, not tiers. User suggested a possible4x20/common80-club-pool layout, fixed membership or a draw from the pool (method/cadence still undecided). Later a separate CUSTOM cup may qualify clubs by finishing places; this is not UEFA and is not enabled in the initial one-league pilot. Exact league count,cup places/format and draw timing remain decisions, not invented defaults. User APPROVED the proposed20 pilot club UIDs, frozen in config/superleague_pilot_policy.json against the source proposal/overview; do not rerank/reselect after approval. Preserve each season's roster/draw/table/history if future redistribution is implemented; native support for parallel same-level groups still needs feasibility proof.

Superleague first pilot format - approved30November2026: one league,20 clubs,double round robin,38 matchdays,no promotion/relegation. Club selection was subsequently approved and frozen by UID in the same policy; technical host,registration/transfer rules,finances and friendlies/training policy still need resolution. Only-superleagues/no UEFA/no national competitions remains approved. Preserve club identities/nationalities/history; no shortcut via changing all nationalities. Decision: FM08-Database-Workbench/config/superleague_pilot_policy.json.

Foreign EXT converter era decision - approved30November2026: preserve the source database's era and club identities. Do NOT automatically import the current modern UEFA cohort into foreign/historical databases. Source-season initial participants/titleholders/seeding require an explicit source-bound input review and compatible target revision; neither required_version8.0.2 nor a folder year establishes the sporting era. Existing own X54 modern multi-date inputs remain unchanged. Decision: FM08-Database-Workbench/config/conversion_era_policy.json. Continue independent tooling while any concrete missing historical identity/data decisions are pending.

New tools live in FM08-Database-Workbench; preserve old tools/files. Read its OPERATOR_RULES.md and STAGES.json, with full plan FmLauncher/documentation/DATABASE_WORK_PACKAGES_20261130.md. batch_plan prepare/check and batch_execute currently admit TECHNICAL FIXTURES ONLY, not production updates; keep Native/SI/FM statuses separate and own CLASSIC/EXT sources. Do not interpret snapshot release/return dates as scheduled native events. User deferred the real transfer pilot: earliest intended cycle after the winter transfer window, exact date/leagues unset. No live pilot collection/import or automatic schedule now; archived/offline and fictional fixture work may continue. Decision file FM08-Database-Workbench/config/transfer_cycle_policy.json. Preserve the running career and launcher.
