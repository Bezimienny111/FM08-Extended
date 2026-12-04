# Superleague bootstrap callers — 1 December 2026

The two original direct call paths into DA12F0 now have executable x86 evidence. This narrows the registration flag's meaning on those paths; it does not implement global competition deactivation.

## Original bytes and arguments

The new-career edge at 0046DDF1 passes ECX=01B1FAB0, stack argument 1=0 and argument 2=1. The preceding 0046DBB1 `xor edi,edi` is the sole EDI write on the inspected entry-to-call range. The registration gate at DA17DD therefore calls the original dispatcher on this path.

The archive edge at DA19B4 passes the current RULE_GROUP_MANAGER this pointer in ECX, stack argument 1=1, and a second argument whose LOW BYTE is archive-version>=100. Its upper EAX bytes are preserved; their meaning has not been established. Entry DA185F captures ECX in EDI. A separate EDI restore belongs to an early-return block ending DA18E2 RET4, not the bootstrap path. The original DA17DD gate skips registration on this archive edge.

These are two checked direct callers. They do not prove the semantics of every indirect call or other bits in the arguments. Earlier decompiler signatures omit stack arguments and remain unsuitable as the hook ABI.

## Verification

`superleague_bootstrap.py` first authenticates the unchanged 157f484b EXE, original registration ABI, both exact caller slices, relative call targets, and EDI provenance. It then builds `native/SuperleagueBootstrapChecks.c` in a new Workbench run. The owned x86 process executes only the 13/22-byte caller edges and 17-byte registration gate. Owned callbacks capture arguments and test stack/nonvolatile-register preservation; the actual DA12F0 body, resolver, group allocators and FM process are not executed.

112 native checks cover 3 EAX seeds and archive versions 0,99,100,101,65535. Twelve Python tests (six new bootstrap tests and six existing registration tests) pass. Nine direct compiled input refusals reject truncated, changed and trailing bytes before executable allocation. The initial /W4 /WX build refused a signed/unsigned comparison; its log is retained in run -a. Run -b uses an explicit unsigned cast, keeping warnings as errors.

Protected CLASSIC41/EXT40 source files,8 legacy source files,16 runtime roles and target matrix, plus the user's45-file SI review copy rehash unchanged. No tooling access to FM, launcher, career, source writes or hooks.

## Remaining D05 work

A complete, bounded current-world group inventory and lifecycle owner are still needed. The source suggests an inline manager array at +0C with signed-byte count at +14; this is not yet a tested master-map reader. Group kind +2D and nation/continent owners +0C/+10 must be independently validated with their backlinks. Existing generation-aware registration filtering alone does not coordinate creation, reset, archive consumption, continental seeding, national callups or safe refusal transport. Empty XML and null factories remain unsafe substitutes.

Next implement and test the group map before installing any hook. Host league, modern 5/12/3 substitutions and actual TV/save acceptance remain separate pending work. Do not interrupt the user's awards test or label these owned edge tests as FM acceptance.

Evidence: `FM08-Database-Workbench/runs/SUPERLEAGUE_BOOTSTRAP_ABI_DELIVERY_20261201.json`; full native result and refused inputs in `runs/superleague-bootstrap-x86-20261201-b`.


## Bounded master group decoder — 1 December 2026

`superleague_group_map.snapshot` now decodes the complete master BYTE-list through a caller-owned reader. It opens no process and installs no hooks. It authenticates the unchanged executable plus nine exact original layout instructions, checks the BYTE getter and all accessed RTTI against the pinned image, bounds count/regions/bytes, preserves original list order, verifies group vtable/kind/ordinal, typed NATION/CONTINENT owners and their separate backlinks, and rejects duplicate pointers/owners/shared kinds or incomplete initial shared groups. A country's continent reference is checked against NATION+C8;it must not replace the continent's own group backlink. All captured regions and the caller-owned world generation are checked again before returning. There is no persistent cache or automatic native callback invocation.

Ten tests pass on a synthetic 11-group memory fixture using the original EXE's real RTTI/getter bytes. Tests reject stale/changing generations, zero/negative counts,null/duplicate pointers,bad vtables/ordinals/kinds,wrong owner types/backlinks/UIDs,changed memory,image tampering and incomplete shared groups. Nine guarded native field operands are independently authenticated,not inferred solely from decompiler signatures. These are decoder tests,NOT observation of a live FM master map. The generation source remains the caller's responsibility;no lifecycle owner/refusal transport/policy adapter or global suppression is installed. No FM access under this delivery. Protected source41/40,legacy8,runtime16+matrix,userSI45 unchanged.

Evidence: `FM08-Database-Workbench/runs/SUPERLEAGUE_GROUP_MAP_DECODER_DELIVERY_20261201.json`. Next controlled group-map acceptance and coherent creation/reset/load/seeding/callup adaptation;do not claim a ready superleague runtime.


## Master map observed in existing UEFA career — 1 December2026

A bounded passive read of paused PID24216 on6June2008 now validates the decoder against the actual master RULE_GROUP_MANAGER:61 ordered groups,51 country groups,native world_epoch2. The snapshot rechecks every captured region and generation. It makes602 ReadProcessMemory calls for13,196bytes;no native functions,injection,suspension,hooks or writes. The existing pinned f797 module and its matching build map locate the native runtime epoch. The world tag combines previously authenticated C career context and deployment world hash;this is diagnostic context,not new source/package admission. All pointers belong ONLY to this process/epoch and must never be copied into another source/world or persisted as reusable policy pointers.

The first real capture correctly refused an overly broad160-byte RTTI window comparison. Root evidence shows the exact `.?AVSTREAMABLE@@` name is17bytes including NUL;differences are at offsets80..83,absolute0187F8B8,OUTSIDE that name. Their writer/meaning is unproven;do not invent a type_info-cache repair. The current decoder validates each exact NUL-terminated name and structural RTTI fields against the pinned EXE without comparing neighboring mutable image data. Getter and name tampering still refuse. The synthetic reader now overlays partial image patches correctly;11tests pass including the actual overlapping-window pattern. The original shared read_annual_inputs.py remains unchanged. One initial new test had an incomplete four-byte name fixture and refused as unreadable;the complete name-tamper fixture and overlap behavior are checked in final3448ab.

Final live evidence: runs/superleague-master-live-diagnostic-20261201T194620110325Z/RESULT.json. Earlier refusal and preliminary live read retained. New delivery: runs/SUPERLEAGUE_MASTER_MAP_LIVE_DELIVERY_20261201.json. Old10-test decoder delivery retains its original source pins and is historical;do not rewrite those pins to current code.

This accepts decoder behavior on ONE existing UEFA world. It does NOT accept the separate superleague source/host,create/reset/load/seeding/callup hooks or native hold transport. The registration owner remains an owned-process core. Protected source41/40,8legacy,16runtime+matrix,userSI45 rehash exact. The user's awards UI test remains paused/pending;no career controls were changed.
