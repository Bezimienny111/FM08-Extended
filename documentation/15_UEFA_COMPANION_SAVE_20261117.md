# UEFA companion files: selected storage design

**18 November update:** the dated milestones below remain historical evidence. Concrete typed state, atomic publication and a private pre-save gate now exist with 55 managed checks and 13 actual x86 fixture cases. The gate is not installed in FM; automatic companion commit/restore and modern competitions remain pending. See [chapter 16](16_UEFA_TYPED_STATE_AND_SAVE_GATE_20261118.md) and the living [engine map](ENGINE_MAP.md).

Date:17 November2026. User decision: store the mod's UEFA data in a separate file. This supersedes the native-archive insertion proposal in the earlier port plan and P0 progress notes. Do not add an openfm-style stream to .fm. The classic X38 database and existing saved careers remain protected.

Status: companion storage code and23 synthetic-file checks PASS. Real FM save/load timing and concrete UEFA state serializers remain PENDING. The existing envelope's26 checks are recorded separately in P0; no runtime completion is inferred from either set. Current launcherR23 executable/configuration were not rebuilt or changed.

## File layout

Normal play:

    games/Career.fm
    games/.fm08-uefa/<full-native-save-sha256>.uefa
    games/.fm08-uefa/<older-native-save-sha256>.uefa

Each committed companion is immutable. A new revision adds a file; it does not replace the old revision. Names, timestamps, career token and game date are not revision keys. The exact native .fm SHA256 plus length selects the companion. A file path is a locator only.

Portable export:

    SharedCareer.fm
    SharedCareer.uefa

Both files must travel together. Load first checks the exact hash entry in .fm08-uefa beside the native save, then the same-basename portable file if the cache entry is absent. A corrupt existing cache entry is an error, not permission to silently select a different snapshot. A portable file must pass the same byte-binding, envelope, career, engine and rules checks as cached data. Import still needs the runtime's native-world identity resolver; the isolated tests supply a known career GUID and do not prove that resolver.

## Implemented code

- FmLauncher/src/FmLauncher/UefaStateEnvelope.cs: unchanged inner schema1, five mandatory but currently opaque state families, revision identity, engine/rules hashes, bounded sizes and checksum. Caller must freeze the snapshot and validate the domain schema of each family.
- FmLauncher/src/FmLauncher/UefaCompanionStore.cs: read-only .fm fingerprint, bound companion encoding, exclusive staged creation, flush/readback, same-directory publish without overwrite, exact lookup, explicit portable export. No native game calls, file deletion, cleanup, pruning or automatic installation.
- FmLauncher/tests/UefaStateEnvelope.Checks/CompanionChecks.cs: retained synthetic test fixtures; not a simulation of native completion callbacks.

The existing LeagueCareerProfile.Save helper was deliberately not reused: it contains a legacy File.Delete cleanup. This task did not run that method or broaden into unrelated legacy refactoring.

## Binding format, schema1

The external wrapper has magic FMUEFAC1, version1, native save length(int64), full native SHA256(32bytes), inner envelope length(int32), envelope bytes and SHA256 over the entire preceding wrapper. The fixed header is56bytes and the final digest32bytes. Enclosing and enclosed bounds are checked before accepting payloads. Hashes detect byte mismatch/corruption; they are not digital signatures or an authenticity guarantee.

The inner FM08UEFA envelope remains schema1. Unknown positive section IDs are retained. Unsupported versions are refused without modifying either file. New optional domains must not silently change the meaning of existing section IDs. Launcher INI schema/29rule semantics remain unchanged.

The career GUID identifies the mod profile, not a proven unique native world. The runtime must also verify the native career identity and competition graph before applying state. The separate native-save hash binds the packet to its actual disk revision. No raw pointers or process handles may be serialized.

## Save sequence required before connecting the store

1. At a verified beginning of full native serialization, freeze an immutable UEFA snapshot and tie it to the current process/world generation, save transaction and intended target. Do not collect current state later from a running simulation.
2. Optionally persist that frozen packet as a uniquely named staged file for crash recovery. The current low-level store stages its bound file during commit; this is not yet a pre-native-save snapshot journal.
3. Observe the true successful native write, compression completion, close and final target publication. Resolve the final path for manual Save, Save As and each autosave slot. Associate the event with exactly the frozen transaction, including any background writer.
4. Only then call CommitCompletedSave(finalPath,frozenSnapshot). It holds the native file read-only with FileShare.Read while hashing and publishing. This prevents writes/replacement during the operation, but acquiring that handle or seeing a stable file is NOT evidence that FM finished.
5. Write the complete bound packet to a new .pending file, flush and read back; move to the exact content-addressed .uefa filename without overwriting. Never replace the last usable revision on failure. Pending files remain and are ignored by normal load.
6. A failed or cancelled native save must not call commit. If the native save succeeds but publication fails, preserve the staged packet, report the missing partner and block enhanced continuation until the exact pair is recovered. No guessed points, redrawn fixtures or silent stock fallback.

The existing event named SaveCompleted at0x00467F23 is a common epilogue and MUST NOT invoke the commit method as currently implemented. The0x00F9F230 helper's return1 is also not final disk-commit proof. The prior module-writer mapping may help observe serialization, but no new native archive stream is needed. Final save target/completion and snapshot timing remain the next engine work, including a real save/reload trial.

## Repeated saves and branching

- Same .fm bytes plus the same frozen snapshot: idempotent; reuse the committed companion.
- Same name but different .fm bytes: a different hash file; older companion retained.
- Older save restored: load its older matching hash, never the latest snapshot by career/date.
- Exact copy/rename within the directory: the existing hash entry still matches.
- Save As elsewhere: commit the correct frozen state beside the new target; source and its companion are retained.
- External copy to another machine: export/copy .fm and matching portable .uefa together.
- Same native bytes but DIFFERENT UEFA snapshot: reject as ambiguous; a native-byte hash cannot distinguish those states. Do not choose by highest sequence or newest GUID. Reuse a frozen revision for unchanged UEFA state; allocate a new one only for a real state change. If genuine mod-only changes can produce the same .fm bytes, resolve the policy before supporting that case.

Autosave history consumes additional storage because revision files are preserved under the no-delete rule. No automatic pruning is implemented. A future explicit export action should present a two-file pair without exposing internal hash names in the routine player UI.

## Load sequence

Resolve and lock the actual source .fm, compute its hash/length, then find an exact committed packet. Reset prior-world caches at full-load entry. Validate wrapper, inner schema, engine/rules, native-world identity and competition UID/phase relations before activating any restored state. Treat header probes and failed loads separately from a successfully loaded world.

No companion is normal for a classic career, whose modern UEFA feature remains off. For an enhanced career it is a compatibility failure unless all required state can be reconstructed uniquely and verified. Do not create an empty ledger, choose another career's file or reinterpret an already converted world as classic. A newer schema is not an invitation to overwrite defaults.

## Verification and next deliverable

23 checks passed: separate-file roundtrip; native bytes untouched; identical retry; conflicting same-native-byte state refused and old packet preserved; autosave revisions and rollback; same-directory copy; missing partner; portable pair in another directory; export retry; wrong career; mismatched native bytes; corrupt packet; corrupt export preservation; Save As; locked native writer; empty source; ignored pending data and a subsequent clean commit. Test fixtures are labelled synthetic and are not real FM careers.

No .fm was modified outside the private synthetic test directory. Test files/logs/pending files were retained. No hooks were installed, actual game completion was not tested and no new database was produced. Current R23 remains usable as before.

Next deliverable: verify and instrument native full-save begin/completion/target paths and full-load identity, then run a controlled real .fm + .uefa roundtrip. Only after that add real stage/pairing/discipline/seeding/coefficient serializers and the36-club competition pilot. The future enhanced database remains a separate X38-derived variant; the companion decision does not remove that requirement.

## Later native observation update ? 17 November 2026

The initial no-hooks status above describes the storage-only milestone. A private diagnostic observer has since been run on two fresh FM processes; the user completed A/B new-file and overwrite tests. No UEFA companion was written and the production R23 package remains unchanged. Read `FmLauncher/data/research/UEFA_MODERN_PORT_20261117/COMPANION/NATIVE_SAVE_OBSERVATION.md` for evidence and corrections: the old proposed publication vcall is actually native Backup deletion and is removed from current source; the filename is context+0x30, while +0x80 is a namespace identifier. Latest 11 x86 checks PASS. Full native completion, path resolution, load binding and concrete serializers remain pending. Do not execute retained older observer builds.

## Corrected capture and private paired-file result

The third private run used only kinds1/2/4. User created `UEFA_P0_C.fm` from B and saved C again. All six observations captured the correct filename synchronously; archive release was observed for both saves. No dropped entries or read errors occurred. The corrected filename field is now live-tested. Full namespace/path resolution and automatic completion are still pending. Evidence: `NATIVE_SAVE_C_VERIFICATION.json`.

A user-confirmed completed C save was copied into a **private research folder**, then paired using unchanged companion-store code. Cached encode/load and a portable `.fm` + `.uefa` load with no cache both PASS. Original C remained byte-identical: 741667211 bytes, SHA256 `1A29C0818B62BCCFC9E63E9E40FD0DE7E4039A0B8A4F12FF9DF922DC37BCC8A6`. The packet is498bytes and contains explicitly diagnostic, non-playable bodies and a private rules hash/GUID. This is a transport test using real native bytes, not actual UEFA state or an automatic save/load lifecycle test. No companion was added to `Dane/games`. The two private native copies are retained under the no-delete rule. `ACTIVE_PAIR_CHECK.txt` locates the result.

Later17November update: full native path and successful CRT close were observed for F(new+overwrite), after archive release.37x86 checks and17receipt checksPASS. Existing R23 load hooks then observed F->C, initialization/header mode1 versus full-world mode0, rb source paths and pending-save resets. Post-load G emitted a live managed native-save receipt. See research COMPANION/NATIVE_IO_COMPLETION.md andNATIVE_LOAD_BINDING.md. Companion snapshot/restore and real UEFA domain state remain pending; no production binary change.


## Independent native TV rank receipt - 20261122_205114

TV ranking correction SOURCE/OWNED PASS, NOT FM retry yet. Only managed production UefaModernFinancePolicy.cs changed: native TV facts now retain optional NativeAssociationRanking receiptSchema1 (captured native date/sourceSHA and ALL53 nation/rank/FLOAT-bit rows). Validate contiguous1..53/uniquecountries/finite descending nativecoefficients/cohortrank/source/date-season. Replay requires exact same federationregistry as frozenannualplan AND eachclubcountry unchanged, but compares rank to OWN frozenTVreceipt instead of earlierannualrank. Old receipt-free paidfacts keep exact old replay guard/byte representation. Money algorithmMODERN_FINANCE2_NATIVE_RANK50_V1_REV2, policySHAf4696e6f, rates/50-50/EURpools unchanged; no reranking/repricing of old facts. Newreceipt saved with existingfinancialfactarchive; oldercontrollerswithoutreceipt support will not replay newfacts (requires matchingnewmodule/controller package), currentcontroller readslegacyfacts. Not a .uefa envelope format change.

Actualcase fixture: authenticate X48_A, decode real Aug30 moneyfull, derive earned slot matrices from actual PlansOffset exactly as activationbridge, use actual read12904 snapshot. Tests reproduce old MNE52-vs53CF401748 rejection; newreceipt bytes replay/JSONroundtrip/57m exact/currentapprovedquotes unchanged; reject wrongsource/date/schema/missing/duplicate/rank/coefforder/registry/country; actualoldW1795paidarchive successfully decoded.19checksPASS in tv-ranking-receipt-checks-20261122-2050/result/RESULT.json, SOURCES.json pins. Firstfixtureattempt failed missingfullprojectiontables, preserved in204708; correctedONLYfixture actualmatrices, no productionguardweakening/fullworldsaveclaim. Newcontrollerprivate-controller-20261122-204447985 SHAa407e897f5e5d64d65df1f0e7e13bfc420226bb54be71ff894592bf3049ecbd9. Native9e0unchanged, no native rebuildneeded.

READY_NOT_STARTED packageUEFA_Private_20261122_205025501347/native9e0/controllera407. Explicit codecorrection compatibility preserves authenticatedA rules e4ac2d36 and world/data/policy; no inputXML/rates/allocationchange, no migration of paidfacts. Newcompiledsources LoadMatchedSave+DecodeA PASS and legacyW1795PASS. ManifestRetryCompatibility binds exactA SHA4183840e and originalmanifest; runtimeproof updatednewcontrollerhash/sources/19checks. Never modifyA/its .uefa. User CLOSE12904WITHOUTsave askedPENDING; currentFM12904/controller17024/native9e0/old916 remainsHELD30Aug2007. Leave untouched, nohotpatch/secondFM. Afterclosure launch205025, LOADexistingA/pause/verifyarchive thenretry1Sep andfullmenus. Noeditor/newcareer. FullgoalACTIVE; UIinitial3screens/save-loadPASS, all210qualifiers/108phasefieldsPASS, currentTVblocked untilretry. Earlier36retention/prestartsimulation stillOPEN. NoJava/delete/Git/release/stablechange.
