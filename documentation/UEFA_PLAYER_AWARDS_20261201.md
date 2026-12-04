# Individual UEFA player awards — 1 December 2026

Status updated: old daily date repair resets native postponement; corrected separate full module passes owned checks, not installed. Actual award selection, missing historical seasons and statistic scope remain pending. See UEFA_PLAYER_AWARD_DEFERRAL_20261201.md; earlier date-only evidence below is historical.

## Scope and confirmed evidence

The user clarified that the reported LM awards problem concerns individual player awards, and also requested verification of annual awards including European Golden Boot. This is separate from the earlier cash/TV QA task. No cash, database, CA/PA or previous paid policy was changed.

Read-only capture of the user-opened awards screen in FM PID 4844 found all four LM awards linked to the correct canonical competition, but with an inverted window: 16 September 2010 through 25 August 2010. The current native date was 1 July 2010. EXE SHA256: `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

Source readback walked all 1498 AWARD records in both own TEST_X54 sources, validating complete records and their index/UID footers against the language table. The selected twelve award definitions agree across CLASSIC/EXT. This does not establish that global award candidates or winners are correct.

## Static cause and private correction

Frozen disassembly: `D6F9D0` derives XML stage count from the maximum index; generic `D75F50` resolves a whole-competition end-date query (`stage=-1`) using the last XML index. In the modern layout that index is a qualifying stage; the final remains stable stage 5. `AA2220` uses competition start/end virtual methods when initializing period-4 award dates. Selected original CL and generic award/stat virtuals otherwise match; no evidence supports replacing every award filter.

The derived private module routes the generic end-date query to the existing native final-stage getter only for the three modern cups. Its native AWARD_MANAGER daily wrapper additionally corrects an existing current-season period-4 AwardData end date after validating competition UID/type, typed data, source ownership, season and the native final date. It then invokes the original daily handler exactly once. Historical laureates and candidate lists are not rewritten; no retrospective winners are reconstructed.

ABI: generic ACTUAL_COMP vtable `015F6D4C`, end getter slot `015F701C` (+2D0); original getter `D75F50`. Daily AWARD_MANAGER handler `7870D0` uses thiscall with one date argument, RET4; detour preserves its first seven complete instruction bytes. AwardData dates are 8-byte DATE objects at +14/+1C; DATE vtable `0154E4C0`. Existing sources and frozen native installer remain unchanged; derived sources live only in the evidence run.

## Verification completed outside FM

- 31 x86 period-core checks and 21 x86 installation/ABI checks passed. The ABI fixture mocks the native final-date getter; it is not FM runtime confirmation.
- The new native/unchanged-controller pair passed 83 stage-payment, 1150 scope/fallback and 2115 Finance2 lifecycle checks, plus actual policy, five managed money scenarios and fourteen save/load barriers.
- The copied GUI assembly read its actual new package, seed/native pair, two initial-season inputs and financial policy successfully. This check launched no FM and loaded no native DLL.
- Private sibling package prepared; old TableReadFix package unchanged. Native SHA256 `6758f2f32ef91cf2fefc41edf016dc76e727e5c96fe4ae6c86c855fc2d1fef8d`; unchanged controller `95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148`.

Package: `Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/FM08-Extended-Launcher-X54-PlayerAwardsFix/FmLauncher.exe`.

## Next acceptance steps

1. User closes current FM and old launcher without saving this inspection state; open the prepared sibling launcher in a fresh process.
2. Load the protected existing completed-season save and capture awards before advancing time. Confirm installed code, source/world compatibility and unchanged sporting/financial state.
3. Advance only as needed for a native daily award update; verify the four LM end dates now use the native final in May 2011, with no candidate/history edits or repeated payments. New-career initialization must also be checked before declaring general delivery.
4. Verify actual award candidates and eventual laureates. European Golden Boot and general annual awards remain separate unfinished checks; their plausible calendar does not establish their statistic eligibility. Do not assume UEFA goals should count for Golden Boot without verifying its specific policy and implementation.

## Evidence

All new files: `FM08-Database-Workbench/runs/ucl-awards-audit-20261201-a/`.

- `runtime-20261201T082414520647Z/RESULT.json`: corrected competition-cache decoding and runtime award windows. Earlier capture has valid award dates but obsolete competition-cache field offsets.
- `SOURCE_PLAYER_AWARDS.json`, `COMP_VIRTUAL_AWARD_DIFF.json`, `STATIC_AWARD_REFS.json`, `REA_UCL_UID_SEARCH.json`.
- `PlayerAwardPeriod.*`, `PlayerAwardInstall.inc`, `PrivateInstallPlayerAwards.c`, owned check sources and retained logs.
- `native-period-candidate-a/BUILD.json`, `pair-checks-a/RESULT.json`, `pair-checks-a/runtime-binding-proof.json`.
- `PACKAGE.json`, `PACKAGE_READBACK.json`, `package-parser-check-a/run.log`.

No production database edits, release, merge, live hotpatch or automatic process termination occurred.

## Fresh-process test handoff

User confirmed launcher closed; scoped process check found neither FM nor launcher running. Rechecked outer manifest, eighteen file pins, historical inventory binding and exact native/controller proof. Opened the prepared sibling launcher (PID11544); awaiting user load of the same protected save. No FM runtime correction has yet been confirmed. Evidence: `LAUNCHER_OPENED.json`.

## Fresh-process load readback

FM25100 loaded the authenticated existing companion and released gameplay. Passive reads confirm the daily detour and replaced generic end-date slot are present. On 1 July 2010 the four LM award windows still contain the original archived dates, before any daily update. This is not a successful runtime repair yet. Next test is only one native day, through 2 July 2010. Evidence: `FRESH_LOAD.json`, `runtime-20261201T084846618293Z/RESULT.json` and `HOOKS.json`. No remote writes or calls were made by the diagnostic reader.

## Runtime correction confirmed, persistence pending

After the user advanced one day to 2 July 2010 in FM25100, all four LM periods read 16 September 2010 through 25 May 2011. Native log records exactly these four repairs. Across all twelve selected awards, the full captured AWARD source-object bytes are unchanged; in the four LM AwardData 0x28-byte headers only the end DATE changed, and the other eight headers are byte-identical. Candidate arrays and historical recipients were not part of this capture, so no independent candidate/winner correctness claim follows. Next: new save UEFA_AWARDS_FIX_A.fm, authenticate it, then reload and check persistence. Evidence: `DAILY_REPAIR_RUNTIME_PASS.json`, `runtime-20261201T085101514773Z/RESULT.json`.

## New save authenticated

UEFA_AWARDS_FIX_A.fm is complete,851187322bytes,SHA256 b3f4b1534de27e3f5cdab1d12eda28f0cf9ce31057330e2804deb4690a3c35d2. Actual unchanged controller95 decoded the hash-matched companion successfully; same career/world, all1509 financial credits and full financial archive exactly equal the protected checkpoint, watermark2912. Reader did not modify the save. Native player-award serialization is NOT inferred from this companion: the next acceptance step is user reload of A, then passive award date capture before any daily tick. Evidence `SAVE_A_AUTHENTICATED.json`, `saved-awards-fix-a/`, `saved-awards-fix-a.log`.

## Native save/reload persistence confirmed

User reloaded UEFA_AWARDS_FIX_A.fm in the same process, still on2July2010. Passive read found all twelve periods and award policy bytes equal to the pre-save capture; the four canonical LM periods remain16Sep2010..25May2011. Generation2 restore completed, with no subsequent daily repair log. Thus current corrected award dates persist through native FM serialization; candidates and laureates remain unverified. Next sporting test: user holiday through27May2011, before the June competition reset. Evidence `SAVE_RELOAD_RUNTIME_PASS.json`, `runtime-20261201T090002049795Z/RESULT.json`.


## User-reported missing seasons: native deferral reset - 1 December 2026

Screenshots at4June2011 confirm UCL best-player/golden-boot history ends2008/09;
2009/10missing. Passive17168capture12awards shows fourCL2010periods16Sep2010..25May2011.
Allcupstage counts13/13,11/11,13/13 andE4complete;missing-stage hypothesis not supported.
Native7870D0/783820 waits for exact date AND completed cup;on failure7874AD executes
push1,LEA ECX[ESI+1C],CALL F4AD50. Our old daily repair undoes native postponement.
Actualownerlog13:30:13Z four2011/145->144 lines confirms26May->25May reset. Oldcore
bug reproduced against copied10byte native edge;corrected separate core preserves
forward date.56new+31oldcore+25actualhook checks PASS outsideFM. Full separateDLL
f797bd1b94937973c746aead2025a0d34e9867ef7a57cced6dd7f99aaba9cdb2 compiled,
83stage/1150scope/2115finance plus managedpolicy/money/save barriers PASS. No active
package/EXE/save/DB change,no newlauncher opened. Actualwinners and3-5appearance scope
NOT yet validated;2009/10NOT reconstructed. GlobalEuropeanGoldenBoot150967 ends5June,
so4June alone cannot prove its current edition skipped. See UEFA_PLAYER_AWARD_DEFERRAL_20261201.md
and FM08-Database-Workbench/runs/ucl-awards-deferral-20261201-a/DELIVERY.json.
User ended session after checks;pause continuous goal,no automatic FM test/resume.
Next separatepackage+oldcompanioncompatibility,earlierpre-finalcheckpoint native-award
test,stats/history investigation. CurrentJune4is already past missed deadline.
