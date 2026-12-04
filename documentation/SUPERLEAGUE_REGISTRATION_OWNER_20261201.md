# Superleague registration map ownership — 1 December 2026

The new owner core connects immutable pointer-map publication with world generations and callback lifetime. It is an owned-process prototype. It is not installed into FM and does not yet disable every other competition.

## State and handoff

Initialize `sg_registration_owner` once on zeroed caller-owned storage before exposing it to threads. Modern-superleague mode and the registration resolver-key identity are fixed at initialization. A world is represented by an explicit nonzero32-byte digest and an owner-generated monotonic generation.

`begin_world` immediately blocks new matching registration acquisitions. If an old host registration callback is still leased,it returns DRAINING without advancing the generation or overwriting that map. The same pending world must be retried after every lease has returned; a conflicting pending world is refused. There is no spinning wait. The future FM lifecycle adapter MUST honor DRAINING before destroying native world objects. The core cannot enforce that on an unhooked FM caller.

Once drained,begin advances the generation,clears the old pointer map and enters PREPARING. Publication requires the same world digest and generation,1–127 unique nonnull pointers and exactly one host pointer. The vector is copied first,validated and stored under a critical section;subsequent mutations of the caller's vector cannot change the active map. Malformed publication holds the owner. Publication authenticates these ownership invariants;it does NOT replace the master decoder's source/type/backlink checks or establish that a specific host is approved.

Matching registration acquisitions reuse the existing unchanged `sg_registration_filter`. Known host invokes its original callback;known other groups are suppressed;unknown/stale groups refuse. A host callback obtains a bounded lease containing owner identity,generation,slot and serial. The caller must retain it through the callback and release it on EVERY exit. Foreign-owner,old-generation,wrong-slot,wrong-serial and duplicate releases refuse. Exhausted slots or serial/generation counters refuse instead of wrapping or falling back. There are64 slots,not an unbounded allocation. Explicit HOLD rejects new matching acquisitions while allowing old leases to finish.

OFF and unrelated resolver keys retain original behavior. This is intentionally registration scope only. Setup/transfer rules are not globally nulled. Existing native world serialization/locks and the future refusal transport remain necessary;do not present this core as protection for every native callback. Storage/critical-section lifetime belongs to the caller;destroy only after all users have joined.

## Verification

Final build `runs/superleague-registration-owner-20261201-d` compiles with MSVC x86 /O2 /MT /W4 /WX. Its24,236 native assertions include8 stress workers executing8000 callbacks,plus a separate ninth worker holding one callback while the main thread requests a new world. The tests verify delayed generation advance,new-call refusal during draining,exact pending target,old-pointer-address reuse under a new generation,immutable input vectors,hold/release,OFF/unrelated behavior,all publication refusals,token forgeries and capacity/overflow refusal. Two Python tests verify owned output restrictions before compiler/source access. No FM process is opened or started.

The first two build attempts are preserved: -a refused MSVC's nested-const memcpy diagnostics;typed pointer assignment loops keep the qualifiers intact. -b refused the equivalent test-vector copy and a constant conditional assertion;typed test assignments and a compile-time x86 typedef fixed those without disabling warnings. -c was the first passing owned run. -d adds wrong-slot/wrong-serial checks and reports the separate held worker explicitly. Do not combine counts from these builds.

Protected CLASSIC41/EXT40,8legacy sources,16runtime roles+target matrix and userSI45 files rehash unchanged. The earlier registration filter is byte-exact and reused. The master-map decoder has separate10 synthetic-memory tests;neither proof is live FM admission. No database or career writes.

Evidence: `FM08-Database-Workbench/runs/SUPERLEAGUE_REGISTRATION_OWNER_DELIVERY_20261201.json`.

## Next

Bind a verified master snapshot to an approved host and the actual native new/reset/load boundaries. Prove refusal/hold transport and callback cleanup using the original ABI before installing hooks. Coordinate actual competition creation,archive consumption,seeding and national callups;the registration-only core does not solve those paths. The actual host season,5/12/3 substitutions,TV/save persistence and C06 converted-source FM acceptance remain open. The user's current awards test must not be interrupted.


## Master map observed in existing UEFA career — 1 December2026

A bounded passive read of paused PID24216 on6June2008 now validates the decoder against the actual master RULE_GROUP_MANAGER:61 ordered groups,51 country groups,native world_epoch2. The snapshot rechecks every captured region and generation. It makes602 ReadProcessMemory calls for13,196bytes;no native functions,injection,suspension,hooks or writes. The existing pinned f797 module and its matching build map locate the native runtime epoch. The world tag combines previously authenticated C career context and deployment world hash;this is diagnostic context,not new source/package admission. All pointers belong ONLY to this process/epoch and must never be copied into another source/world or persisted as reusable policy pointers.

The first real capture correctly refused an overly broad160-byte RTTI window comparison. Root evidence shows the exact `.?AVSTREAMABLE@@` name is17bytes including NUL;differences are at offsets80..83,absolute0187F8B8,OUTSIDE that name. Their writer/meaning is unproven;do not invent a type_info-cache repair. The current decoder validates each exact NUL-terminated name and structural RTTI fields against the pinned EXE without comparing neighboring mutable image data. Getter and name tampering still refuse. The synthetic reader now overlays partial image patches correctly;11tests pass including the actual overlapping-window pattern. The original shared read_annual_inputs.py remains unchanged. One initial new test had an incomplete four-byte name fixture and refused as unreadable;the complete name-tamper fixture and overlap behavior are checked in final3448ab.

Final live evidence: runs/superleague-master-live-diagnostic-20261201T194620110325Z/RESULT.json. Earlier refusal and preliminary live read retained. New delivery: runs/SUPERLEAGUE_MASTER_MAP_LIVE_DELIVERY_20261201.json. Old10-test decoder delivery retains its original source pins and is historical;do not rewrite those pins to current code.

This accepts decoder behavior on ONE existing UEFA world. It does NOT accept the separate superleague source/host,create/reset/load/seeding/callup hooks or native hold transport. The registration owner remains an owned-process core. Protected source41/40,8legacy,16runtime+matrix,userSI45 rehash exact. The user's awards UI test remains paused/pending;no career controls were changed.


## Shared group lifetime for scoped activity adapters - 1 December2026

The existing native registration owner now exposes sg_owner_enter_group for identity/lifetime leases used by initializer/seeding adapters. It returns OFF/HOST/OTHER only after current immutable map/generation checks. It does NOT classify a TEAM kind or mutate a native group. HOST and OTHER both obtain a serial/lease with callback=NULL:release is mandatory whenever serial is nonzero,even without a callback. Registration and group scopes share one64-slot lease pool and world drain;OFF/unrelated resolver behavior remains unchanged. One private locked allocator serves both.

Final owner48,399assertions with8stressworkers holding mixed registration/group tickets plus1heldworker;captured61numeric groups tested under all51hypothetical hosts:16,954assertions/3,111scoped group leases. NinePython guards and12direct compiled malformed captured-input refusals PASS. Existing owner sources and harnesses preserved under runs/superleague-group-scope-20261201-a/before. Previous owner/bridge reports retain their original code pins and are historical;do not rewrite them. Current delivery:runs/SUPERLEAGUE_GROUP_SCOPE_DELIVERY_20261201.json.

No actual init/reset/load/seeding/callup hooks or native hold transport installed. Every future adapter must honor DRAINING and release on every normal/error/exception exit;classification alone never authorizes mode/active writes or COMP removal. Captured pointers remain numeric test data,never dereferenced. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue remains80,full goal ACTIVE.
