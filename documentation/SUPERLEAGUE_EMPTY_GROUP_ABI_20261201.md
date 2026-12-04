# Superleague: original empty-group initialization ABI

1December2026. Scope: owned process only; no FM/source/EXE changes.

The full original 510-byte D68CB0 body is pinned to executable SHA157f484b... and independently SHA256-checked by both Python and the compiled C harness before executable allocation. All nine direct calls are relocated to owned stubs;the original SEH handler operand is replaced with an owned handler. No exception is induced. Source:superleague_creation.py,native/SuperleagueEmptyGroupChecks.c.

For the tested inactive byte at+14=0 and signed empty count+8=0,the original function does not call creation/resolver/setup routines. It still constructs/destructs its local string object and may obtain country-continent metadata. Twenty-six cases cover kinds0?10,country metadata variations and null/non-null output argument. Group bytes are unchanged,stack and nonvolatile registers and FS:[0] restored. The original thiscall consumes ONE argument (RET4). Success is in AL;owned destructor value1234AB00 becomes1234AB01. Do not treat the whole EAX as a normalized boolean.

225 native assertions,5Python guards and7direct compiled malformed-body refusals pass. Refusals cover truncation,trailing data,active-guard/call target/RET/AL mutations and occur before VirtualAlloc. The first receipt attempt expected the wrong failure-message spelling;its files are preserved under direct-refusals. Corrected receipt is direct-refusals-b;native refusal worked in both.

Original direct caller evidence from executable Capstone disassembly and frozen R5 sources:

| Caller | Active guard | Call | Next step |
|---|---|---|---|
| D9D1B0 | D9D42C reads group+14;zero jumps over call | D9D43A?D68CB0 | Iterate;no AL check |
| D9DAF0 | D9DB8C reads group+14;zero jumps over call | D9DB9A?D68CB0 | Iterate;no AL check |

Consequently this is not an implemented deactivation policy. Ordinary callers skip the initializer entirely when inactive. No live flag was written,no populated group transformed,no archived group skipped. D69770 must still consume archive input;D69A90 reset and D69200 settings/backlinks need coherent handling. Keeping the host country registration is insufficient because its native callback could create its old domestic cups. Per-COMP host XML selection remains required.

Full evidence:runs/SUPERLEAGUE_EMPTY_GROUP_ABI_DELIVERY_20261201.json. Only-superleague admission,host selection,actual lifecycle hooks,5/12/3 match rules,national callup suppression and TV cash/save integration remain pending.
