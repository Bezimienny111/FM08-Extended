# Superleague reset/seeding call ABI

1December2026. Owned x86 execution only;no live FM access or hooks.

The full original E47D20 dispatcher is157bytes. Together with D63370(12bytes),DAEB50(7bytes) and D69D74 reset-caller edge(19bytes),the195-byte input SHA256 is d5f0a45b7de32dc202ed925e5f40d7ae4365ccf22b568fb73ea473e7023cdb5c. Both Python whole-EXE/body pins and independent compiled SHA256 verification apply before executable allocation.

## Calling convention

Original D69D74 loads ECX from native global01B1FAB8,then pushes EDI(group),calls DAEB50 and sets ECX=EAX before E47D20. DAEB50 reads owner pointer at manager+5F4. E47D20 therefore receives an owner in ECX and group as its first stack argument;it returns RET4. It does NOT receive the rule group as ECX. D63370 receives the group in ECX and checks group+15==2. E47390 callouts receive owner ECX plus group,selector,and flag on stack;original RET12 is pinned. Frozen decompiler signatures alone are insufficient here.

## Original dispatch behavior

If mode==2,the dispatcher exits before dereferencing group settings. Otherwise it reads the optional mask through group+28/settings+40. Even with group COMP count+8=0,it may issue the following callouts:

| Mask | Selector |
|---|---|
|0x81|0|
|0x10|2|
|0x40|4|
|0x08|1|
|0x20|3|

Selector0 receives flag0. A separate low-byte flag starts at1;selector2 receives1 and clears it,then selectors4/1/3 receive the current flag. Selector0 does not clear that flag. Its semantic name is not established by this harness;upper bytes are not interpreted. Do not invent category names or clearing semantics from the numeric values.

## Verification and limits

4,096cases cover all256masks,mode0/1/2/255,missing/present mask,direct dispatcher and original reset-caller edge.20,749native assertions validate call order,actual owner/group arguments,low-byte flag,stack cleanup and preserved registers. Mode2 uses poisoned settings to prove that path does not dereference them.5Python guards and8direct compiled raw-input refusals pass. Native E47390 is replaced with an owned recorder:its real allocation and seeding lists are not executed. No general manager/reset body is executed,no mode field is written in FM,no native hook installed.

This closes a calling-convention uncertainty before a scoped adapter. It does not make empty XML/null factories safe and does not authorize an early return from D69A90. Discipline/fixture setup,archive consumption,host COMP selection,national callups and TV/save still need their own coherent implementation.

Delivery:runs/SUPERLEAGUE_SEEDING_ABI_DELIVERY_20261201.json. Source:superleague_seeding.py,native/SuperleagueSeedingChecks.c.
