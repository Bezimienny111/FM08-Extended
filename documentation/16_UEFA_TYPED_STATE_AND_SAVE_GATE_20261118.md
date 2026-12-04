# Typed UEFA state and the pre-save gate

18 November 2026. The user selected a separate companion file. This milestone implements the state contract and isolated pre-save gating code. It does not implement modern competitions in FM08 or enable companion commits in the launcher.

## Five state families

`UefaDomainState.cs` replaces opaque diagnostic bodies with concrete version-1 payloads. `UefaDomainCodec.cs` writes and reads the existing five mandatory envelope sections:

| Section | Persistent contents |
|---|---|
| 1: progression | Verified world key; competition/season/stage keys; entrants; built/playing/completed status; completed chain operations. |
| 2: draws | Frozen slot-to-club maps and signed opponent matrices; dated fixtures/results; resolved and pending qualifier bindings; extra-draw selections. |
| 3: discipline | Separate yellow/second-yellow/direct-red counts and already-processed fixture keys. Policy weights are not inferred from raw FM07 counters. |
| 4: seeding | Frozen association/club ranking windows; held/released stage sizes; seated entrants and titleholders. Access and draw windows remain distinct. |
| 5: accounting | Club/association coefficients, association denominators, and semantic keys for processed match points, stage bonuses, season storage and payments. Currency units are explicit. |

No pointer, FILE handle or native allocation bookkeeping is a persistent identity. Match coordinates are currently mod-owned: a concrete mapping to native FM08 fixture objects is still required. A postponed match keeps its identity while its date can change. Dates use the engine calendar without an implicit 19-year conversion. Test payment values are fixture data, not approved UEFA prize amounts.

Schema wrappers and identity keys reject unknown fields/versions that could silently alter identity. Optional nested extension data and unknown positive envelope sections are retained. Collection bounds, reciprocal pair matrices, cross-stage references, duplicate fixture/ledger keys, denominator and currency invariants are checked.

## Atomic publication and immutable snapshots

`UefaStatePublisher.cs` applies a complete ordered event to all five families and publishes a privately owned encoded revision. Partial or invalid updates do not replace the previous version. Caller-retained objects and returned byte arrays cannot mutate a published or earlier frozen revision. A no-op event advances the observation watermark without allocating a different revision for identical state. Season changes are explicit. A new loaded world requires a fresh runtime epoch/publisher.

`FreezeAtCheckpoint` only succeeds for the exact processed event watermark and world epoch. This is a **managed-state guarantee**, not proof that all native match/competition events have been captured. The native producer must supply a complete ordered event stream and reach the same save boundary before native serialization proceeds.

Result: **55 isolated checks PASS**, including a 36-club/8-matchday reference matrix, 144 league-phase fixtures, two qualifier fixtures, mid-season results, five-family publication, blocked partial publication, rollback, rollover and unknown/malformed data cases. Club IDs are synthetic. The matrix comes from the pinned OpenFM source template, not a live native competition. Evidence: `COMPANION/domain-publisher-20261118-085906089/samples/RESULT.json`.

## Native gate: ABI correction and fixture result

The pinned binary caller at `0x00466BFF` pushes two arguments. Prepare at `0x00F9F450` ends in `ret 8` on both paths. Its native failure sets receiver `+0x44=6` and returns AL=0. The decompiler's one-argument signature is incomplete; a proposed `ret 4` rejection path must not be used. No earlier test installed that proposed rejection path.

`UefaSaveBarrierPatch.cs` waits before executing the original prepare prefix. It captures native token/date/load generation/thread and the mod's 64-bit event watermark. An acknowledgement must contain the current monotonically increasing request ID; a late old acknowledgement cannot approve a later request. Rejection, invalid decision, exhausted ID or bounded timeout returns native failure before backup rename, file open or archive allocation. Disabled and unrelated-receiver paths replay the original prefix. The normal path preserves registers/flags; failure preserves the native call/stack convention.

The gate uses at most 1,000 calls to remote stdcall `Sleep(10)`. This is a bounded polling count, **not** a guaranteed exact ten-second deadline. The fixture substitutes an owned Sleep stub to test machine code without waiting or invoking FM. A runtime installer must resolve/verify the target process's Sleep address; it must not reuse a local-process address.

Result: **13 actual x86 fixture cases PASS**: approval; late approval; rejection; invalid decision; stale acknowledgement; stale then valid acknowledgement; absent-host timeout; disabled; unrelated receiver; busy lock; exhausted request ID; wrong phase; active load. Checks include stack cleanup, preserved registers/flags, error code, captured watermark and thread. Evidence: `COMPANION/save-barrier-20261118-090438261` and `SAVE_BARRIER_ABI_20261118.json`.

## Remaining runtime work

### Later 18 November milestone: managed transaction coordinator

`UefaSaveSession.cs` connects the typed publisher, flushed/read-back pre-save journal, ordered native save tracker and content-bound companion store. The coordinator only commits the previously frozen revision after the matching native close event. New requests are refused while an earlier save is unresolved. An old loaded-world session is retired; delayed observations cannot activate it again. Managed restore validates exact native bytes, career/rules/EXE and the supplied verified world before creating a fresh runtime epoch.

The store now reports native SHA256/length **while its read lock is held**. The completion journal records that fingerprint with the snapshot and receipt before companion publication. Retrying a failed publication requires those same bytes. If the native file could not be fingerprinted at all, a receipt path alone cannot authorize an automatic retry. Journals are retained; automatic restart recovery and native fixture-object reconstruction are not implemented.

**26 additional coordinator checks PASS (81 combined)**: pre-save journal, no early publication, frozen revision despite later updates, older/newer native-byte revisions, fresh restore epoch, wrong-world refusal, retirement, publication failure/retry, changed-file refusal, inaccessible native file, failed close and stale events. The tests replay the recorded F lifecycle order with synthetic files and rebound world/date/path fields. **23 existing companion-store checks also PASS** after the fingerprint callback addition. Evidence: `COMPANION/session-20261118-091904579/samples/RESULT.json` and its `storage-regression/samples/RESULT.json`.

The user confirmed the delivery scope: the first gameplay-test package must include **CL, EL and Conference together**. A CL-only internal milestone does not satisfy that goal. Use a separate new-career database, FM08 calendar, retained CL/UEFA Cup identities and a separate Conference competition replacing active Intertoto scheduling. Keep historical records.

1. Connect the private gate to a verified loaded-world session and complete UEFA event producer. Gate tests do not establish that the current native save thread is the future competition-event producer.
2. Freeze and retain/journal the matching revision before acknowledging; keep it until the exact observed native close is paired and the companion committed. A later save must not overwrite an unresolved target first.
3. Restore only the exact native-byte-bound companion after successful full load and UID/world verification. Header probes and failed loads must not activate state.
4. Run the integrated path in FM. Existing F/G observations prove native close/load-path observation, not this new handshake or domain-state restore.
5. Build the separate enhanced database and the actual 36-team competition pilot. There is no automatic conversion of a classic mid-season career.

R23 binary/configuration, skins, accepted X38 and user saves are unchanged. The separate Ronaldinho candidate X39 still has native/readback PASS and SI/new-career PENDING. No files were deleted. Map entry: [ENGINE_MAP.md](ENGINE_MAP.md).
