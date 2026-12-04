# New players, CA/PA and attribute budgets

## Three distinct systems

1. The game's own permanent-player generation and population maintenance.
2. Temporary VIRTUAL_PLAYER representations and their materialization.
3. Our offline imported-profile estimate model and optional dynamic-PA launcher extension.

An importer JSON policy does not control native youth intake. Changing an existing player's PA does not directly dictate his replacement's potential.

## Permanent-player creation

The traced startup path is46AE00 ->882570 ->881BC0; the seasonal path isD6A7C0 ->883770 ->881BC0. The common factory allocates a new full player, obtains a new UID, generates age/identity/ability and inserts the person. The constructor/finalizer chain includes CB9FF0, CB1B90, CB1840, CB1350 and CB3000.

Startup counts under19 players and position categories. Sixteen is an entry gate in a branch, not a universal target squad size. Eight category targets remain unresolved runtime globals. Seasonal generation depends on country population/baseline counters, clubs and context; there is no verified one-date youth intake for all countries. [NEWGEN](SOURCES.md#newgen)

Club-quality reads use first-TEAM reputation and CLUB+E1/E0. Numerical dependencies are static evidence; mapping every field to an editor control and safe DAT writer is a separate task. No direct balance/budget read was established on the closed CA/PA path. There is no proven global rule that a retiring star returns as the same person or with identical potential.

## Virtual players

The separate match-fill path passes through870560,90B7C0,90B010 and90AD10. VIRTUAL_PLAYER is a76-byte class. Materialization uses a rotating pool of200 full objects, context/seed-driven attributes and sometimes a donor template. The pool size is not a world-population limit.

A contract path through90D570 can turn a pooled representation into an independently registered person. Not every virtual player was proved to be a grey emergency player; UI colour, lifetime and every conversion case remain unverified. Empty confirmed squads can be left to the engine, but the research does not guarantee a particular generated count, CA or PA for every club.

## Native PA categories

C80440 expands negative categories. For sufficiently low CA, the upper endpoint is excluded:

| Category | Basic interval |
|---|---|
|-10|[170,200)|
|-9|[150,180)|
|-8|[130,160)|
|-7|[110,140)|
|-6|[90,120)|
|-5|[70,100)|
|-4|[50,80)|
|-3|[30,60)|
|-2|[10,40)|
|-1|[1,20)|

The lower endpoint may be raised by valid CA; the interval helper sorts its endpoints, so unusual input requires final normalization. For-10, a first result>=190 triggers exactly one reroll, not reroll-until-below190. With CA<=170, the conditional chance of190..199 is1/9. That is not the probability of an elite player across all youth intakes.

CB3000 eventually enforces PA>=CA and1..200; some mode-dependent2x/3xCA limits have unresolved option labels. PA is not a resource spent as CA rises.

### Follow-up: population gates and shaping prototype, 16 November2026

The [new static follow-up](../FmLauncher/data/research/NEWGEN_POLICY_AND_PA_LIMITS_20261116/REPORT.md) distinguishes probability from quotas. No high-PA histogram cap was found in the inspected permanent generation/PA-selection paths; this is not an exhaustive absence proof. The country+11B==0/no-club branch reads current population n and country byteF7: its scale is clamp(trunc(n/450)*10/F7,1,10) for positiveF7, or clamp(trunc(n/450)*5,1,10) otherwise. The first high-result random gate uses approximately300 times that scale. This is only one gate/context, not the full probability of an elite newgen and not the ordinary club-intake formula. Native instruction/constants evidence is preserved.

The2x/3xCA limits are conditional **PA repair** rules. Valid PA>=CA bypasses the repair block; the condition also includes a game-date comparison and a flag. F48DC0 in that condition compares dates, not population counts. It is incorrect to impose2xCA on every new youngster.

An offline experiment using the recovered nonlinear Q tested352 synthetic profiles across11 Genie roles:231 accepted bounded +5/+10 raw bonuses with compensation;121 returned the entire original profile. Positions/feet and hidden/personality fields were preserved. These are arithmetic-model results, not an in-game acceptance rate or a validated native-normalizer replay. No hook was installed. Next step: a scoped diagnostic generation observer and a later native recalculation test on a separate career, before enabling mutations.

## CA is not the sum of visible attributes

CA and PA are signed16 at PLAYER+0x14/+0x16. The runtime80-element attribute array is behind *(PLAYER+0xCC), starting at data+0x1C. Positions/sides0..24 use the position scale; later attributes use internal1..100. This is not the89-byte DAT record or the47-entry UI enum.

Visible scaled attributes use `clamp(trunc((clamp(raw,0,100)+2)*float32(0.2)),1,20)`. A raw+1 is usually invisible. A raw+5 has lower-bound exceptions; setting a visible target can discard the original rounding remainder.

**Erratum:** AD2630 only scales generation values25..79 by5. It does not normalize to CA, despite the earlier new-generation report. The actual later normalizer is A7A860. [ABILITY](SOURCES.md#ability)

## Position-dependent weighting

D23AE0 mixes15 positional rows across80 attributes. In the recovered static equations:

```text
t_r = max(position_familiarity_r - 10, 0)
w_j = sum(t_r * B_rj) / max(10, sum(t_r))
v_j = w_j*(w_j+1)/2 if w_j>1, else 0
u_j = w_j*w_j if w_j>1, else 0
```

Mix base weights before transforming them. Several familiar positions can contribute. A single natural position20 is not the universal whole model. On15November2026 the complete numerical15x80 table B was captured from the user's compatible paused game using read-only process access. The complete default/resource initializer remains unresolved; Genie Scout weights are not a replacement. See the continuation below.

D23F00's standard weighted mean is `sum(v*x)/sum(v)`. The normalizer target is mathematically `T=30+clamp(CA,1,200)/4`. The recovered correction also uses:

```text
W = sum(v); n = count(nonzero v)
h = 3.75*W/n
q_j = 0.2*v_j*(x_j-T)
soft(q,h) = max(q-h,0)+min(q+h,0)
Q = [sum(v*x)+3.75*sum(soft(q_j,h))]/W
```

Preserving the simple weighted sum does not preserve Q. Rounding, clamps, a maximum1000 iterations, oscillation handling and selected half-steps mean the iterator need not finish exactly atQ=T. This is recovered static arithmetic, not a complete validated emulator.

Personality is a different payload. Lowering Professionalism does not pay for higher Finishing; it changes development behaviour. Hidden attributes are not automatically cost-free. Feet and additional positions can change weights and should initially stay fixed in a bonus experiment.

## Proposed randomized role bonuses

The user proposed Genie role importance as a choice of attributes to favour, random+1/+2 adjustments and compensating reductions. This is a design, not an installed generator patch. A safe design would:

- apply only once to a proved newly created full player;
- use an independent stable random seed and varied eligibility, avoiding identical profiles;
- preserve CA/PA, feet and positions;
- check raw units, native weighted/nonlinear balance and the subsequent normalizer;
- reject proposals with no acceptable integer compensation.

Candidate882523 lies after initial training in the traced factory. Hooking every setter or common finalizer would also affect existing players or repeat bonuses. The original goalkeeper-only Positioning/Jumping proposal was feasibility work; it has no accepted gameplay patch.

## Imported estimates and dynamic PA

Our offline v2 model adds stable individual CA spread and age-sensitive development margins only for justified estimates; credible native/EA profiles and prior talent awards are protected. Country/real-level calibration is a project policy, not an engine formula. X23 includes479 documented legacy estimate repairs and10 talent awards.

The optional dynamic-PA launcher has its own gate: valid CA/PA, PA<200 and remaining gap0..4; successful eligible training-epoch rolls increase PA by1. Current mentality weights are Professionalism60%, Ambition25%, Determination15%; age multipliers vary. The code uses its own xorshift/rejection sampling rather than consuming the match RNG. This extension is separate from native generation and normal training. [PA-POLICY](SOURCES.md#pa-policy), [PA-PATCH](SOURCES.md#pa-patch)

## Numerical weights and highlighting continuation:15November2026

The complete native B[15][80] matrix was captured with QUERY_INFORMATION|VM_READ,
stable double reads and original accessor-byte checks. Matrix SHA256:
`9b41248ba32f274f6b47c2c31d94f59dbd2ed6ec0d58983440754fffe70becc9`.
No target memory writes, game function calls or injection occurred. The R14 DLL
contains exactly the audited Genie CSV. The15 native budget positions include
one ST row, separate MR/ML versus AMR/AML, and wing-back rows13/14.

[Full analysis and conditional CA-cost examples](../FmLauncher/data/research/PLAYER_ABILITY_POSITION_AUDIT_20261115/REPORT.md)
and [564 Genie/native comparisons](../FmLauncher/data/research/PLAYER_ABILITY_POSITION_AUDIT_20261115/comparison-r2/genie-vs-native-ca.csv)
show clear differences. For example DC acceleration/pace and marking/tackling
share native B4/v10, while the current Genie highlights differ. GK jumping has
zero weight in this budget function despite Genie key emphasis. **CA cost is not
match effectiveness**; neither a zero budget weight nor a high cost establishes
the tactical importance of that attribute in every match action.

The read-only model solves the recovered score equations for a mathematical
equivalent CA, not the stored CA field or the complete normalizer iterator.
552 conditional+1 reference examples were checked; full native execution/iterator
comparison remains pending. No highlighting or generator policy was changed.

PA-distribution controls are feasible at scoped new-permanent-player creation:
probabilities give expected counts; exact seasonal quotas require persisted
counting/identity and sufficient intake. The actual factory calls initial CA
selection before PA reconciliation, so a coherent policy must consider that order.
CA/PA above200 is not a one-field edit: finalization, PA repair, attribute-target
clamping and development assume the stock range. Attributes also retain1–100
raw/1–20 visible caps. No uncapped-player feature is implemented.


## 25 November 2026: seasonal-only shaping approved; original x86 arithmetic probe

User approved random1-2 Genie key attributes +1/+2 visible, native-cost compensation, CA/PA unchanged, whole-profile fallback on failed balance. Later approval restricts the first stage to SEASONAL intake only; startup fill/existing/imported/virtual/unresolved donor profiles excluded. Approval records: NEWGEN_POSITIONAL_SHAPING_20261125/APPROVED_SCOPE_20261125.json and APPROVED_SEASONAL_SCOPE_20261125.json.

NEW evidence supersedes the earlier statement that no native iterator has executed ONLY for an OWNED arithmetic fixture: original157f PE D23AE0/A7A860 and helpers run with synthetic player virtuals, captured nativeB15x80 container and explicit x87 precision53.352 synthetic cases/11roles/CA40-165:231 proposals unchanged after TWO original-native normalizer calls;121 return the full original. Zero accepted candidates change in this corpus. Real-player side effects, current game FPU state, actual factory eligibility and save/once-only lifecycle are NOT validated by this fixture.

Prior candidate GK/CA165 crossed T-Q=-0.5 despite Q drift0.0041513 and caused21 native raw changes including weaker foot. A new experimental abs(T-Q)<0.49 guard rejects rounding-unstable proposals; limits4donors/-10raw/.01Q/.49band are disclosed prototype tuning, not separately approved final UI defaults. Native/model mixed-position costs agree <1e-10 in the checked corpus. Seeded SHA256 variety and invalid/non-natural guards checked separately, not a once-only proof.

Factory tail882523 original8B46048B4804 ->882529 still has PLAYER inESI before PERSON conversion88252F. Pinned startup8 and seasonal5 direct callsites recovered; proposed tailESP+3C caller slot still needs runtime validation. PLAYER VT015AB414+168 ->CBA2A0 ->CAE280(0,1,0), CA slot0 ->CBA270(+14), PERSON ageVT015AB12C+88 ->CBA5B0 ->C80B80. Current work is a prototype and static observer boundary, NOT a shipped launcher feature or live-player edit. Source/exact fixture limits/failures: data/research/NEWGEN_POSITIONAL_SHAPING_20261125/REPORT.md; latest native differential comparison-20261125_085858309810/RESULT.json and EXAMPLES.csv. No FM process opened by these probes, no hooks installed, no files deleted.


## 25 November 2026: integrated D restore and newgen observer collector

UEFA_LAUNCHER_D.fm and V2 companion authenticated, then ACTUAL native D reload
passed at4July2008, phase7/active0/result1, generation2/epoch3. Finance, qualifiers
and cards are byte-identical to the explicit pre-save capture; all502 credits
and36/36/36 TV receipts remain unchanged. Ordinary load receiver/thread/generation
also match without dropped events. Evidence: UEFA_MODERN_FINANCE_20261120/
annual-progress-retry-20261125-092854-889249/EXACT_D_LOAD_ACCEPTED.json;
UEFA_LAUNCHER_INTEGRATION_20261124/LAUNCHER_D_AUTH_20261125_0920/RESULT.json.
User holiday to4September2008 is pending. No new live module/DB/source changes.

Newgen observation-only collector source FactoryObserver.h/.c now exists under
native/NewgenRoleShaping, with4096 bounded entries, explicit busy/invalid/overwrite
counters, typed snapshot and13 static startup/seasonal caller tags. Owned x86
fixture passed42 checks including raw copying, PLAYER/attribute immutability,
invalid-pointer containment and bounded overflow. It is NOT installed: no live
factory/trampoline/ABI proof, donor eligibility or once-only mutation acceptance.
Actual callback x87 control is recorded when invoked, but no real FM callback
has run. Evidence NEWGEN_POSITIONAL_SHAPING_20261125/observer-checks-20261125_093124_3918/RESULT.json.
Current game remains GUI15936/FM7908, managed7226/nativeadf65. See checkpoint
UEFA_LAUNCHER_INTEGRATION_20261124/PROGRESS_20261125_0933_D_RELOAD_AND_NEWGEN.md.


### 09:34 continuation: owned trampoline preserves machine state

`native/NewgenRoleShaping/FactoryObserverTrampoline.c` is now implemented as
UNINSTALLED source. It saves GPRs/flags and aligned512-byte FXSAVE state, clears
DF for C, passes original-tail ESP (saved PUSHFD/PUSHAD frame+36), restores the
entire saved state, executes exactly original882523 bytes8B46048B4804 once,
and resumes through an explicit bound continuation. Binding alone never patches
a process or installs a hook. The real factory's +3C return slot remains a
STATIC hypothesis, despite testing the trampoline's own +36 stack adjustment.

An owned x86 fixture passed19 checks, including a successful typed collector
call, disabled and rejected-read branches, all relevant preserved GPRs/flags,
x87 precision/rounding and live x87 values, XMM0 data and the complete512-byte
saved FPU/SSE image. The original two MOV instructions produce the expected
EAX/ECX results. A synthetic frame records the proposed seasonal tag and seven
arguments. Evidence: NEWGEN_POSITIONAL_SHAPING_20261125/
trampoline-checks-20261125_093425_9142/RESULT.json. This is synthetic owned
execution, not a live FM factory observation, concurrent capture, allocator/
readback proof, donor exclusion or save/once-only acceptance. No hook is installed
in FM7908. Next independent step is a fresh-process observation-only deployment
AFTER the current integrated UEFA holiday, not a hotpatch or youth-profile edit.
