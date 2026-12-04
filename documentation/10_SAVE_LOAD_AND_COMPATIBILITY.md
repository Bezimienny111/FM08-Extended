# Save/load, companion files and compatibility
## Launcher settings, R17 update (16 November 2026)

R17 removes manual Save/Reload from the footer. PLAY persists validated settings before starting FM; closing persists only changed valid settings. Changes to optional INI-only fields count even if excluded from JSON. An unchanged close does not create another backup. A failed read never overwrites the original with defaults; Settings provides a recovery reread only in that state. A failed write is reported and closure is cancelled so edits remain available.

The existing INI schema1,29rule numbers, unknown section/key/comment preservation and compatible JSON mirror remain mandatory. The optional team-talk flag stays INI-only for strict earlier JSON readers. Unsupported newer schemas are preserved. R17 passed20 focused UI/configuration checks, including actual FormClosing and a fake PLAY start callback; no FM was started for these checks. This concerns launcher settings, not FM save transactions described below.


## A database folder is not an existing career

DAT updates affect a newly created world. An existing save already has teams, stages, fixtures, contracts and histories. Changing its source folder does not migrate that world or repair a generated invalid playoff stage.

Memory hooks vanish with the process, but some resulting data can persist when FM saves: earned PA and changed reputations are examples. Turning a feature off is not a rollback. Rule changes may affect newly built fixtures and leave existing caches untouched.

## Existing career identity

CareerIdentity reads a bounded structure at0x01911160 and verifies markers/build. Its token is constrained to fewer than10 million possibilities. A user test retained the token after Save As and restart; another career had a different token.

This is a useful career identity component, not a unique save-file revision. Copies/branches can share the token, and collisions are possible. Path, filename, PID and modification time alone are insufficient as a transactional binding. [CAREER](SOURCES.md#career), [COMPANION](SOURCES.md#companion)

## Existing lifecycle hooks and the important correction

The recorded loader entry is465210, with a normal return at466978. A loader entry invalidates old maps and a return result helps track generations, but preliminary/header reads and incomplete world setup still need distinction.

The existing hook labelled SaveCompleted at467F23 is not proved to mean durable archive completion. The exported4669A0 procedure reaches a common success-looking epilogue during intermediate phases and even a refusal path. Therefore the name is stronger than the evidence. Do not commit a companion just because this hook fired.

A custom unrelated member added to a controlled FM archive could be read, then disappeared on native resave. Simply inserting our JSON into the archive is not an accepted persistence mechanism.

## Proposed companion contract

The user proposed a separate file for additional UEFA state. This remains a design. It should include a schema/mod version, rules version, career identity, source/save-revision binding, season identity and integrity information.

The state must cover at least:
- current-season coefficient points and already-awarded bonuses;
- access-list inputs, fixed round sizes and titleholder/vacancy decisions;
- unresolved winner/loser-of-tie bindings and stage identities;
- bracket routes, draw decisions, dates and one-time prizes;
- lifecycle/reset information sufficient to rebuild UID-based maps.

Do not serialize raw pointers as durable identifiers. Reset global state before loading another world, then rebuild against verified UID/type objects when the world is ready.

The write protocol needs a snapshot aligned to the actual game serialization, temporary file creation/flush, a proved final save outcome, and final matching to the particular completed FM save. A standalone atomic JSON rename does not create a transaction with FM's archive. Failed/cancelled saves, autosave rotation and Save As require explicit handling.

On load, an exact compatible companion may restore state; reconstructible state may be rebuilt only from sufficient native evidence. Missing/ambiguous state must not silently invent coefficients or replay prizes. A companion cannot correct a wrong qualification algorithm by itself.

## Updating during an existing European campaign

Default new formats to new careers. A running old tournament already has a stage layout, entrant lists, draw bindings and results. Installing a new host midway can leave incompatible shapes or attach new logic to old data.

A separately approved migration would need a verified season boundary, no conflicting active stages, compatible histories and rules versions, a full mapping of affected competitions, and rollback to the untouched save if validation fails. Mid-tie conversion is not automatically supported.

A sane future test matrix includes two careers in the same process, two seasons each, save before/after draws, unresolved ties, points/prizes, rollover, failed writes, Save As and reload without the companion. These requirements arise from observed reference lifecycle gaps, not from hypothetical certainty that every save is broken.

## Current project status

The native save and data import paths are useful foundations. The complete UEFA companion transaction and old-career migration are not implemented. The private team-talk provider also still needs same-process reload/session invalidation before a continuous display.

TEST_X22 has user acceptance through2011. TEST_X23 now has separately confirmed SI save and new-career creation; its season test remains pending. X24 retirement cleanup is separately requested and must use a fresh protected X23-after-SI copy. None of those statuses proves a new companion mechanism.


19November classic/private resource separation: actual X44 client competition table1332/noConference matches X39 SHA6cf45a0f; ordinary root update802comps.efa SHA d5aed6f0 has noConference member, private84473ad0 includes it. Choosing classic X44 inside the old UEFA_Private game caused the missing competition warning; user confirmed wrong executable and restarted J:/FM08dev/fm.exe. No database repair performed. Evidence UEFA_MODERN_PORT_20261117/classic-resource-mismatch-20261119-121910984387. Whole DB file hashes changed since stored manifest (editor save); competition semantic table was independently re-read. Older empty process observation was not reliable no-process proof: private4084 actually remained alive until user restarted ordinaryFM16812. No automatic close/kill/hotpatch.


### 2026-11-20T19:25:13+01:00 - Finance2 / World4 format and exact owned x86-to-managed transport

The approved modern financial policy now has a separate compiled C Finance2 archive and a typed managed reader. Legacy FinanceState ABI1 and World3 retain their original lengths and meaning; existing paid saves are not repriced. Finance2 stores 301 bounded years, a VARIABLE initial cohort (108..512), canonical108 earned phase clubs, ten immutable fact-hash groups (qualification plus entry/TV/rank for each cup), original EUR, once-converted native base amounts and returned-credit flags. State length8163136, year length27120. A production-planner diagnostic with different titleholders yields233 rather than the approved initial234, proving that annual money must not hardcode234. Those altered-holder files are fixtures, not changed production participants.

Direct compiled x86 C checks passed450 MOCK credits (108TV recipients), partial return/failure/resume without repeats, guarded repricing/reentrancy, exact counters and consecutive234->233 initial fields. The managed reader independently decoded the ACTUAL C images. These are OWNED tests, not evidence of native FM credits, price conversion or sporting eligibility.

World4 is a separate ABI4/policy2 transport: header32 + unchanged sporting Full2(64372) + Finance2(8163136) =8227540bytes; finance offset64404. The shared bounded Full2 envelope checker was exposed for both financial versions without changing World3 validation behavior. Native World4 additionally checks the current earned108, actual annual direct cohort when available, completed routes before qualifying fees, and completed league phase before rank awards. Managed World4 binds retained annual allocation, route/results and historical phase fields. It does not replace the future owner replay of approved prices/facts or native sporting restore validation.

This raw frame fits the existing8MiB section limit, but base64 in run-book JSON does not. Schema4 therefore requires binary envelope section6; section1 retains checkpoint identity/hash and an explicit empty image reference only ON DISK. Decode reconstructs the complete image BEFORE semantic validation. The in-memory domain keeps all bytes. No envelope size limits were raised. Legacy schemas1..3 still retain arbitrary opaque section6. Missing/ambiguous/truncated/tampered binary sections and older restore/publication channels cannot omit modern financial receipts. Explicit World4 publication/restore functions were added; no implicit upgrade/repricing of World3 is allowed.

Native World4 x86 checks27PASS; actual C producer -> managed codec/envelope checks33PASS, exact native frame8227540bytes, envelope8228468bytes, run JSON428bytes. Bootstrap sample only: no claim that paid World4/native owner or next-year handoff has been integrated. Private controller rebuilt successfully, NOT deployed or started. The actual load/save shared-memory channels, native financial owner, policy quote capture/replay and money settlement still use legacy production behavior and require explicit integration; modern resource deployment guard remains closed.

Evidence (all under FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120): ACTIVE_LEDGER2_OWNED.txt, ACTIVE_LEDGER2_MANAGED_CHECK.txt, ACTIVE_WORLD4_NATIVE_CHECK.txt, ACTIVE_WORLD4_CODEC_CHECK.txt. The last pointer binds source hashes and actual native producer evidence; failed preliminary compiles and earlier fixed234 draft are retained, superseded by these active proofs. Source files: native/UefaModern/Fm08UefaFinance2.[ch], Fm08UefaWorld4.[ch], shared Fm08UefaWorld.[ch]; managed UefaNativeFinance2Image.cs, UefaNativeWorld4Image.cs, UefaDomainCodec.cs and explicit checkpoint bridge. Both managed build lists include the new readers and already implemented initial-domestic source. No new EXE address, foreign ABI, live read, FM launch, accepted DB/save edit, source history replacement, deletion, Git or release operation.

Remaining before the combined game test: native policy2 quote/payment owner and both transport barriers, corrected source-driven new club/base pair and exact participant retention, native2006 source facts and past-round engine simulation, new-career/phase/payment/load/annual tests. The15club reputation proposal is still PENDING USER; no TEST_X45/TEST_X45EXT has been created. The goal remains ACTIVE.
