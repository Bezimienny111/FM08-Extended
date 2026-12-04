# Session checkpoint ? 26 November 2026 ? paused by user

This checkpoint supersedes earlier same-day pending/import statements. The user requested saving the session and stopping. The four-feature continuous goal is paused, not complete.

## Databases delivered on disk

TEST_X51 was created from its OWN TEST_X50 CLASSIC source; TEST_X51EXT from its OWN TEST_X50EXT source. Both are in J:\FM08dev\Dane\db. Sources remain unchanged. Exactly three approved aggregate sponsor amounts were applied identically to both variants: Manchester United UID680 GBP34,400,000/year; Juventus UID1139 GBP27,900,000/year; Legia UID1456 GBP544,000/year. These are combined nominal sponsor totals, not additional cash payments. Only the primary sponsor TOTAL word for each club changed; other sponsor terms, dates, names, renewal flags, balances, people, player employment contracts, wages and competition definitions were preserved.

Disk typed readback, whole SERVER inverse and DAT roundtrip passed. SI opening/saving, original native game loader, new career, actual payments/renewal and season tests remain PENDING. X51EXT is NOT yet re-pinned/catalogued as compatible by the launcher; perform SI and independent readback before preparing its new strict runtime catalogue.

Evidence: FmLauncher/data/research/CLUB_SPONSOR_PREPARATION_20261126/paired-pilot-20261126T172651264078Z/{RESULT.json,COMMON_CHANGE_LIST.json,TEST_X51_VERIFIED.json,TEST_X51EXT_VERIFIED.json}. Script: apply_approved_pilot.py in the same research parent. In RESULT.json, NoPeopleOrContractEdits means no PERSON/player employment contract edits; the THREE SPONSORSHIP agreements were intentionally edited. See accompanying RESULT_CLARIFICATION.json.

## Full sponsorship proposals

The full scope is 308 club rows, 306 financial families, 16 leagues: the top two tiers of England, Spain, Germany, Italy, France, Poland, Portugal and Netherlands. Both X50 variants have been read: 267 source agreements per variant. Current base-player payroll covers 9,627 contracts, GBP4,800,727,256/year; it excludes staff, bonuses, tax and complete loan contributions.

Readable review file: FmLauncher/data/research/CLUB_SPONSOR_PREPARATION_20261126/full-club-proposals-v1/PROPOZYCJE_KLUBY_PL.csv. Detailed club, family and league CSVs are adjacent. The remaining 305 club rows are REVIEW ONLY, not individually approved or imported. Generic proposals use 50% of source player payroll; German tier proxies are 66.56%/72.92%, with higher existing nominal sponsor amounts preserved as floors. These are explicit project estimates, not individually sourced real sponsorship deals. 246 families have unknown engine-generated primary sponsorship baselines; missing source terms do not mean zero runtime income. Do not silently import these remaining proposals.

Static pinned-executable findings: source TOTAL divided by native duration reaches the MONEY formatter without FX; display then applies preference FX. GBP/rate1 therefore needs no second FX. Positive primary TYPE1 prevents the observed default-primary branch; types3/4 alone do not. Legia's old expiry of 30 June 2007 remains unchanged. Initialization of renewable expired agreements does not prove first-year cash: renewal/payment gates, including the >90-day condition, still require runtime checks. Source raw reputation99 is preserved.

## Prepared private trial ? NOT RUN

J:\FM08dev\Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653\FeatureTrial_DEV_20261126_171701_678671\FmLauncher.exe

This package was prepared without launching or altering the active game. All 16 runtime input pins checked; public INI/configuration is unchanged. The private host enables AI/permit admission only after an authenticated enhanced test save finishes loading. New-career admission is not enabled in this trial. This temporary shared host is not a requirement that future independent features depend on UEFA.

Youth: positional C model produced 352 owned profiles (233 accepted,119 unchanged); the original x86 normalizer left all 352 proposed results stable. CA/PA and protected fields are preserved. This is OFFLINE evidence only. The prepared factory hook observes seasonal/startup creation, but applies NO attribute changes. Actual intake eligibility, once-only persistence, later normalization and runtime shaping remain pending. PA distribution is a separate unapproved design, not a world quota or implemented modification.

AI: prepared observer preserves native verdicts and records bounded typed attempts. Owned collector43/wrapper146/installer58 and loader integration34 checks passed. No actual offer/renewal decision trace has yet been collected in FM. A positive screening result does not prove an offer; pending continuation does not prove a completed renewal.

England permits: the only gameplay trial in this package is the scoped permanent English-rules-to-English-rules purchase decision. It checks typed active MAIN OWNER, destination, actual English rules and the transfer context; Welsh clubs using English rules are included. Unresolved cases use native behavior. The original native finalizer must still grant the real permit after transfer completion. Policy25/resolver21/wrapper33/installer34 owned checks passed. Actual grant, registration, playing eligibility, cancellation and save/reload tests remain pending. Scout/AI preflight and a public independent ON/OFF feature are not completed.

## Active programs left untouched

Last process check before this checkpoint: launcher PID3928 at AutosaveFix_X50_20261126_145904_429385 under Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653; FM PID16272 at that portable runtime/game/fm.exe. The user last reported the holiday was still running. Current date/pause/holiday completion is NOT newly verified. Do not close, restart, hotpatch or replace this game merely to run the prepared trial.

Earlier native autosave crash was not reproduced in two subsequent weekly saves, but its root cause is NOT fixed. Preserve the original 9 November backup and the recorded crash evidence. CRASH_SAFE_A was later updated by user autosaves; it is no longer the original immutable 9 November file.

## Resume order

1. Read this checkpoint and wznowienie.md; obtain the user's holiday outcome/current state before changing any process.
2. When convenient, have both X51 variants saved by SI; independently read back the approved amounts and unchanged fields. Prepare new strict EXT compatibility pins only afterwards. Check real sponsorship cash, expiry/renewal and reload in a separate test career.
3. Review the full remaining club proposal set with the user before wider imports. Use one approved list on new copies of each variant's OWN source.
4. Once the existing game is closed by the user, run the prepared private trial on a separate authenticated test save. First verify generation/load gates, then observe annual intake and AI decisions; test a controlled English domestic purchase through real grant/eligibility/persistence.
5. Only after runtime evidence integrate actual youth corrections, public independent feature controls and separately approved PA policy. Preserve all source/evidence files; no cleanup/deletion, release, merge or publication is authorized by this checkpoint.


## Post-SI verification ? 26 November 2026

The user confirmed successful SI opening/saving of TEST_X51 and TEST_X51EXT. Read-only post-SI verification passed in BOTH: Manchester United680 GBP34,400,000/year, Juventus1139 GBP27,900,000/year, Legia1456 GBP544,000/year. All16 source agreements across these three clubs match each variant's OWN X50 source with only the three approved primary TOTAL changes; dates, names, types, renewal flags and raw reputation are equal. Common sponsorship terms agree between variants; source X50 gameplay file pins are preserved and all inputs were unchanged during verification. This is a scoped source sponsorship check, not a whole-person/database audit or proof of actual cash. Native game/new career/payments/renewals remain pending. X51EXT strict post-SI launcher catalogue remains pending. The four-feature goal is still paused; this follow-up only verifies the user's SI result.

Evidence: FmLauncher/data/research/CLUB_SPONSOR_PREPARATION_20261126/post-si-20261126T194645960931Z/RESULT.json and both *_POST_SI.json. Reader: CLUB_SPONSOR_PREPARATION_20261126/verify_post_si_pilot.py, reusing the existing typed codec; no game or database writes. Source format/formatter findings continue to use the documented original executable SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d; no new engine mapping claim.


## X51 pilot: initial CLASSIC runtime source readback, 26 November 2026

RUNTIME, original FM08 EXE SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d, PID18380, J:\FM08dev\fm.exe without launcher. User created the requested CLASSIC X51 career and opened Juventus finance summary. Observed date30June2007, display currencyID0/GBP with active rate1.0 stable across the passive read. Canonical TEAM/CLUB, pinned original getters, bounded byte-count source arrays and full CLUB_FINANCE classes verified for United680/Juventus1139/Legia1456. All16 agreement type/TOTAL/end/renewal fields match the saved X51 source, all three approved nominal sponsor sums pass:34,400,000/27,900,000/544,000GBP/year. Three changed sponsorship TOTALs therefore survive SI and native game initialization. This closes the initial source-loader check for CLASSIC, not EXT runtime or actual payment acceptance. Exact full database identity was not independently read; scope is the three unique source lists plus user-confirmed career selection.

Timing matters: on30June Juventus's type4 NewHolland annual2,528,735 starts1July2007, while Nike annual25,371,265 is already current. Sum27,900,000 includes both. United all-date34,400,000 includes future6,812,500, including annual5m starting26January2008; current-date analytical sum27,587,500. Legia annual544,000 expires30June2007 and remains renewable. Preserve all original dates; do not force future cash or interpret missing source records as no income. Source rawrep99 becomes observed club reps9250/8500/6000 during initialization, consistent with prior evidence. Type6 start-date initialization can differ; original snapshot preserves individual comparisons.

All three full-finance last seasonal-processing DATE fields (+2FC) are sentinel1900/day0. Net opening cash or actual recurring credits have NOT been proved by these nominal terms. Baseline raw finance prefixes and bank fields are preserved in the snapshot; later day-to-day balance differences alone include unrelated receipts/costs and cannot identify an isolated sponsorship credit. Planned single career test: preserve a separate SPONSOR_X51_A.fm before holiday through16July2008, then capture terms, processing dates and ledgers. This covers later existing starts and another normal season window, but does not guarantee every renewal is exercised. No game calls/writes/injection/suspension or source edits. Four-feature continuous goal remains paused; this is the requested sponsor test follow-up.

Evidence: FmLauncher/data/research/CLUB_SPONSOR_PREPARATION_20261126/runtime-pilot-20261126T195359938499Z/SNAPSHOT.json; reader CLUB_SPONSOR_PREPARATION_20261126/read_pilot_runtime.py reuses native/UefaModern/read_annual_inputs.py Reader. This readback updates status of existing CLUB+140/source contract/CLUB_FINANCE+2FC map entries; it introduces no unverified function address.


## X51 annual sponsorship pilot: 16 July 2008 runtime result

RUNTIME scoped CLASSIC X51, ordinary FM18380/original EXE SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d, user holiday reached16July2008. Actual agreement sums: United34,400,000GBP/year unchanged, Juventus27,900,000unchanged, Legia renewed544,000->517,655. Legia type1 now15June2008..15June2012,total2,070,620, saved reputation6000->5926; trunc(544000*(5926/6000)^4)=517655 matches. Stock renewal is not a permanent configured floor. Juventus expired type6Other/FutureIncome removed (5terms->4), both sponsor terms and two TVtype5 terms preserved. Original source pins and stable finance/contract re-reads confirmed.

All three full-finance last seasonal-processing DATEs advanced from1900sentinels: United/Legia15June2008, Juventus22June2008. Original/live CC7B00 exact bytes independently checked: credit adds cash4 and sponsoringA4/170/250. Captured accumulator250=United34,400,000/Juventus27,989,524/Legia517,655, positive booked category amounts after the holiday. Juventus surplus89,524 over its nominal sponsor sum remains UNATTRIBUTED. Initial mode1 offsets cash before category credit; monthly/other sponsorship can share the ledger. These aggregates and bank growth do NOT isolate each annual cash event or prove duplicates. Individual call cash deltas and after-cycle reload deduplication remain pending.

Shared runtime currencyID7/EUR rate1.4500000476837158, disk preferenceGBP0/SHAaf6a693514d7eec513d2c0e0f8f000aa9b665315c7c3483eee1dfb58d7d79761. No Preferences UI observed; no currency-preference defect newly proved. Amounts above use stored base units. No live writes/calls/injection/process control, database/save/preference changes or deletion. User asked to preserve A and saveSPONSOR_X51_B.fm, thenpause/no reload/no holiday; B completion pending. Four-feature goal remains paused; other305 club proposals and EXT runtime/catalogue stay separate.

Evidence: CLUB_SPONSOR_PREPARATION_20261126/X51_YEAR_CYCLE_2008_REPORT.md; runtime-pilot-20261126T205634772126Z/SNAPSHOT.json and rollover-review-20261126T210146119687Z/REVIEW.json. Existing C5F870/A42420/CC7B00/source CL140 and finance2FC mappings reused; no unsupported new getter/period/cash semantics. Reader review_pilot_rollover_2008.py verifies source/live original credit bytes and scoped state without target effects.


## X51 pilot B saved; pre-reload state secured

26 November2026, user confirmed save; filesystem independently verifies SPONSOR_X51_B.fm216,768,794bytes/SHA25617605e077d236a5f4e3878cc2ab42ebc2b6de161d7a0745c77f401f5570b8f97, stable throughout hashing. Separate A exists213,233,969bytes/SHA2568253b0e3d9ea329583c225d692346c62130e9bbdfff6a962ed88d662aee5954a. No agent write to either save. File hashes/presence alone do not prove the serialized financial content is valid.

Fresh passive FM18380 read still16July2008: every semantic agreement field, bank balance, last annual-processing date and sponsorship accumulatorsA4/170/1E0/250/2C0 equal the prior observation for all3clubs. Pre-load reference secured in CLUB_SPONSOR_PREPARATION_20261126/pilot-B-save-20261126T210521821266Z/PRE_RELOAD_CHECK.json, with SAVE_FILES.json and runtime-pilot-20261126T210520749761Z/SNAPSHOT.json. Shared conversion stillEUR7/rate1.45, base amounts unchanged. Next user action is load B in the same process andpause/no save/no holiday; actual load/persistence and no extra credits remain PENDING. Existing engine/source mappings reused; no new static claim, remote call, game/save/database modification or resumed four-feature goal.


## X51 B actual user reload: scoped finances preserved

26 November2026: user reports SPONSOR_X51_B.fm loaded in the same ordinary CLASSIC FM18380, paused. Independent VM_READ at16July2008, pinned original EXE157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d, confirms ALL semantic agreement fields and all5sponsor accumulatorsA4/170/1E0/250/2C0 identical to secured pre-load state for United680, Juventus1139 and Legia1456. Bank deltas are0/0/0; last annual-processing dates are identical. BaseGBP annual agreements remain34,400,000/27,900,000/517,655. Legia renewal15June2008..15June2012 remains preserved. Juventus pre-existing89,524category excess is unchanged, not created by this reload. No extra sponsoring credit observed in this paused reload comparison.

A and B were independently rehashed and remain byte-identical to their pre-load fingerprints (A8253b0e3...,B17605e07...). Actual load completion is the user's report; no new native I/O hook was installed. Evidence: CLUB_SPONSOR_PREPARATION_20261126/runtime-pilot-20261126T210734353199Z/SNAPSHOT.json and its reload-review RESULT.json referenced by X51_B_RELOAD_DELIVERY.json. This closes the targeted save/reload preservation control, not every annual cash event or the unexplained Juventus surplus. No further sponsor holiday/repeated checkpoint is required for this control. No source/database/save/preferences/game writes, remote calls, injection, deletion or four-feature goal status change. Existing engine/source mappings reused; broader305club numerical approvals, EXT runtime and isolated annual cash attribution remain separate.


## Final user stop: no further additional-income investigation

26 November2026: the user explicitly ended the session and requested saving the summary, without investigating additional income further. The full latest handoff is SESSION_CHECKPOINT_20261126_FINAL.md. All work stops; the four-feature continuous goal remains paused, not complete. Juventus's89,524GBP surplus is retained as an unattributed historical observation, investigation deferred by user. Do not reopen it, request more holiday/checkpoints or use it as a blocker unless newly instructed. This supersedes earlier same-day statements that it is the next required investigation. The X51 B paused reload control is complete: all3club semantic terms, five sponsorship accumulators, bank balances and annual dates equal the pre-load state; no extra sponsoring credit observed. No new engine claim, runtime read or game/save/database change was made for this documentation-only handoff. Match-engine slices23/24 and remaining four-feature status are detailed in the final checkpoint; no work resumes automatically.
