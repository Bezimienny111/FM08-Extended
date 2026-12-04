# FM08 match engine and faithful 3D research

Updated26November2026. Independent, sustained research requested as the foundation for a faithful3D view. **The native engine has sampled ball XYZ and timed player movement data, and the2D presentation consumes them through a distinct boundary. A concrete on-ball selector, an attribute/RNG-dependent dribble branch, bicycle/header technique decisions, scratch-to-active shot/pass contact boundaries, goalkeeper/goal outcomes a receiver-dependent crossing leaf, and native player movement/effort consumption are now mapped.** Complete decision scoring, all mechanics and3D animation remain open.

This work does not modify UEFA, database records, savegames, launchers, skins, the executable or a live FM process. The canonical knowledge base is English; communication with the project owner may remain Polish.

## Artifact identity and evidence levels

Exact input: `J:/FM08dev/UEFA_Private_20261122_193210239106/game/fm.exe`, SHA256`157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`. Addresses below are static VA for that image; offsets are relative to the stated runtime object, never general DAT offsets.

- **STATIC/BYTES:** offline PE reads, x86 instruction/RET checks and bounded span hashes.
- **STATIC/R5:** existing frozen `data/research/GHIDRA_ENGINE_20261107_R5/decompiled`. R5`body=` hashes pseudocode, not machine code. Warnings and unresolved implicit arguments remain material.
- **PRIOR RUNTIME, LIMITED:** existing team-talk H1/H2 and subsequent display/lifecycle evidence. It does not validate new movement reads, complete decision formulas or a3D renderer.
- **INFERENCE/DESIGN:** proposed field meaning or renderer architecture, explicitly identified.

Evidence folder: `FmLauncher/data/research/MATCH_ENGINE_3D_20261123`. No Java/Ghidra launch, new decompilation, game execution/emulation, process read/write, injection or native engine invocation was performed. No files were deleted. REA workflow reused local frozen evidence; its session had no active native target.

## Inventory and version boundaries

Existing R5 has91,123C files including3supplemental entries; that is whole-EXE export coverage, not91,123understood match mechanics. The new bounded literal inventory retained359matches, including218`ME_*`names. PUSH/MOV-immediate xrefs are candidates with bounded coverage; an absent candidate is not absent use.

`0xB2BDC0` maps218action codes to exact debug names. `events.cfg` supplies999distinct commentary IDs in0..1005with gaps. Commentary IDs and player-action codes are separate namespaces. Names alone do not establish decision probabilities, execution frequency, animation availability or a complete callchain.

Initial evidence preserves44selected R5copies and12linear x86spans; `onball_01` adds a separate45-function source set,16spans,47attribute-enum conversions and6exact instruction anchors. The sets overlap; do not sum them as unique functions. Linear spans run to the next exported entry and are not complete-CFG proofs.

`reference/OpenFM2007` and `_20261117` provide useful squad, tactics, match-rule and UI reference work for **FM07 7.0.2**. Their addresses/sizes are not evidence for this FM08. No ready FM08decision or skeletal animation implementation was established by that bounded review.

## Simulation, selection, execution and display

```text
match update0xAEF770
  → player decision0xBA9FE0
    → eligible on-ball selection0xBF75D0
      → action recordP+BDC / targetP+BCC,+BD0
  → execution0xBC1180
    ├ pass/cross/headed pass →0xBBED80 →ball builder0xB61A10
    ├ shot →0xBB5E50 →0xB61A10
    ├ dribble0xCD →0xBBFA60 →ball trajectory + player movement
    └ off-ball/GK movement →specific executors →0xB4BB20
  → timed player/ball buffers
  → player reader0xB48050 / ball reader0xB5E640
  → controller0x6E9580 /0x6F39B0 →PITCH0xFB6C10 →2Dicons
```

These are branch-specific connections, not one unconditional callchain. The controller can also advance simulation through0x6F2CF0→0xAEF770; the whole UI method must not be mistaken for a passive getter. Indirect dispatch remains separate from known direct calls.

## Exact entry points and ABI

| VA | Established role | ABI boundary |
|---|---|---|
|0xBC1180|`MATCH_PLAYER::action()` execution/dispatch, readsP+BDC|ECX=player, plainRET, no stack arguments|
|0xBF75D0|on-ball context and candidate selection|STATIC/R5+bytes; local stack layout corrected below|
|0xB2BDC0|action code→debug name|RET8; full text-object return convention not declared|
|0xB48050|player sample at requested tick|ECX=player,7stack words,RET28|
|0xB5E640|ballXYZ/aux at tick or possessor-relative position|ECX=ball,5words(outX,outY,outZ,outAux,tick),RET20|
|0xB61A10|build ball trajectory/segments/bounces|ECX=ball,11words,RET44; not every argument named|
|0xB5FB80|`MATCH_BALL::plot_bounce()` and sample writes|ECX=ball,15words,RET60|
|0xBB47D0|copy BALL including1000×16Bsamples|STATIC/R5, ABI not separately closed|
|0xB5EF30|retain at most8ball history samples|STATIC/R5; tick/window dependent|
|0x6E9580 /0x6F39B0|controller sample-to-display boundary|ECX=controller, plainRET; latter has R5stack warning|
|0xFB6C10|PITCH icon lookup and point/direction dispatch|ECX=PITCH,**3stack words**,RET12|
|0xB48B90 /0xB48BA0|match RNG / normalized interval RNG|mutate MATCH+C4C generator; never call as display reads|

**Correction to frozen pseudocode:**0xFB6C10 shows only2stack arguments in R5. Native stack reads and RET12 prove3: icon index, point pointer, direction. Preserve this correction when designing bindings. Evidence0xFB6C1D and0xFB6C5F..6F in`simulation_render_boundary_asm.txt`. No binding/native call was created.

## Runtime structures available to presentation

| Object/offset | Established use | Remaining limit |
|---|---|---|
|MATCH+5F2FC|absolute simulation counter|separate phase-gated5F2F8 clock policy; physical seconds/FPS remain uncalibrated|
|MATCH+5F2D4/+5F2D8|both MATCH_TEAM pointers|previous team-talk reader also validates this context|
|MATCH+5F2B4/+5F2B8|BALL and second/working BALL on execution paths|complete copy lifecycle unresolved|
|MATCH+804|ball player used by position reader|not a universal possession assertion across a whole tick|
|MATCH+7E4|B7A780 acquisition stamp in absolute ticks; initial-1|not every type of contact or a unique event ID|
|MATCH+824 / actor+BB1|prospective/running actor in mapped paths|candidate assignment can precede physical contact|
|MATCH+83C|shared actor marker used by self-context|not universally paired with7E4/current possession|
|PLAYER+BE4|BC1180 dispatch-attempt tick|later gates can still prevent action execution|
|PLAYER+C98|conditional acquisition-context tick|not every subsequent self-touch|
|PLAYER+74|MATCH pointer|class/context dependent|
|PLAYER+44/+48|currentx/y|axes/metre conversion uncalibrated|
|PLAYER+5C|direction, debug label`dfac`|not a skeletal pose|
|PLAYER+BDC/+C04|current/previous action, debug`dact`/`lact`|not commentary IDs|
|PLAYER+BCC..BF3 /BF4..C1B|current/previous10-word action record|targetx/y atBCC/BD0; several other words partially typed|
|PLAYER+14,+20,+30|sample buffer and window start/end in reader|bounded validated reads required|
|player sample stride18HEX|x+0,y+4,aux+8,aux+10,direction16+14,state8+16|aux/body-state semantics still partial|
|PLAYER+368|8-slot recent-history sample buffer, tick modulo8|branch depends on ME version and sample age|

All offsets are hexadecimal. `0xB48050` selects the appropriate timed sample or historical slot and includes older-version behavior. Currentx/y alone cannot reconstruct past movement.

### BALL has native sampled height

| BALL offset | Established data |
|---|---|
|+58|MATCH pointer|
|+08,+0C|trajectory start/end tick|
|+5C+i*10|int32x|
|+60+i*10|int32y|
|+64+i*10|int32z/height|
|+68+i*10|auxiliary kinematic value; not identified as spin or action|
|+3EDC|20time-marker slots copied separately|
|+3F2C|8recent16Bsamples, tick modulo8|
|+3FAC|short marker count|
|+3FCA,+3FCB|boundary/termination-related flags, full meaning open|

The1000×16Barray from+5C ends exactly at+3EDC. Plotter0xB5FB80, copier0xBB47D0 and reader0xB5E640 corroborate the layout. Exact XYZwrites start at0xB61557.

0xB5E640 does not always return the raw trajectory sample: with a ball player it uses the player's timed position, direction and a small relative offset. Special actions0x1C2/0x1C3 use MATCH+5FC70/+5FC74. Reading the first rawXYZfor every state would misplace controlled touches/set pieces.

Native2D0x6E9580/0x6F39B0 reads max(0,tick−1), writes displayx/y as double, and multiplies ball height by0.02. **That display multiplier is not evidence of metres.** Player icon height is selected from0/0.5/1using a state byte; this is not a complete physical body/foot/head trajectory.

## Concrete on-ball branch and named attributes

Detailed source/conditions/formulas: `data/research/MATCH_ENGINE_3D_20261123/onball_01/REPORT.md`.

Selector0xBF75D0 uses a0x88-byte context. Native stack checks establish scores+00pass/play-ball,+04hold,+08dribble,+0Cshot,+10turn; targetx/y+44/+48. Early methods can force a result; contextual modifiers then change scores. After those gates, a positive unique maximum selects its corresponding branch; ties have additional rules. This is not a uniform random action choice.

Crossing shares the play-ball candidate:0xBD5470 ultimately copies descriptorMATCH+5F3C8 toP+BDC; subtype0x69/0x6A routes to the separate cross executor. Treating it as an independent sixth score would misdescribe this layer.

UI0..46 enums must be translated with **0xAD1730** before reading match bytesP+964.0xAD04C0provides captions;0xB658D0uses that raw block through0xAD1990, then state-adjusts the attribute. The block starts with position indices; direct UI-enum indexing is wrong.

| Named input | UI→raw enum | Effective field | Current use/roll |
|---|---|---|---|
|Dribbling|12→1A|10B8|1160=R(effective+2)|
|Technique|22→31|1090|1130=R(effective+5)|
|Flair|31→34|1060|1154, morale/version-dependent bound|
|Teamwork|35→36|10C0|112C=R(effective+2)|
|Composure|37→4E|109C|115C, conditional nested roll|
|Decisions|29→2C|1050|1144, conditional nested roll|
|Creativity|28→23|1068|1138=R(effective+2)|
|Anticipation|26→2B|104C|1140, state-dependent roll|
|Strength|44→3E|1078|1184=R(effective+2)|
|Balance|41→44|430|117C=R(effective+2)|

Offsets/raw enums are HEX, UI enums decimal. These are effective rolls, not direct database values. Stamina is raw3F; Determination raw4D. The collector caught and corrected initial alternate assumptions before accepting the47-row enum report.

**Traced dribble leaf:** after pre-gates/modifiers, score+08>max(other4,0) leads through0xBF80D0→0xBD1300. It writes target+44/+48 toP+BCC/+BD0 and action0xCD.0xBC1180dispatches it to0xBBFA60. On the preserved continuation, with nonnegative RNGbounds, it computes pressure/control-relatedq clamped1..45. If the Dribbling roll is belowq, heading receives a random error from[-(q−roll),q−roll), wrapped360. A separate Technique-roll test againstR(pressure/3+3) can add distance error in[-distance/5,distance/5). The resulting point drives actualBALLbuilder0xB61A10 and player mover0xB4BB20. Prior challenge/miscontrol exits remain explicit conditions; see the report for all terms and constraints.

The producer is also located:0xBDE3A0evaluates path-search0xB7E4A0at native length parameters120/90/60/45/30/20. In one current-version on-ball path, angular step starts30−DribblingRoll/2, is clamped to at least5then increased until it divides360; an RNGoffset shifts the search lattice. Rolls0/20/30/40give steps30/20/15/10before exclusions. This is ability-dependent spatial search. Full candidate scoring/geometric exclusions and laterBCB390modifiers remain partial; no complete `attributes→action probability` formula is claimed.

R(n)for small positive n yields0..n−1. NativeR(0)still advances generator state and returns0. Interval helper0xB48BA0normalizes endpoints and excludes the upper endpoint. Presentation must never sample these getters to discover an already-computed value.

### Dribble target producer, first-touch lattice and two tie policies

[dribble_11/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/dribble_11/REPORT.md) closes a bounded producer slice with nine frozen copies/nine exact native spans. **STATIC only**, same pinned157f484b EXE; no FM/process/native invocation. BDE3A0 has ECX=P and **two stack words/RET8** `(E,F)`; B7E4A0 has ten/RET40; BCB390 also has two/RET8 despite R5's missing argument. `unaff_retaddr` in those recovered prototypes is not a usable ABI declaration.

BDE3A0 searches lengths120/90/60/45/30/20, with conditional retries and score changes. Native BE005E..BE0296 chooses the **shortest length sharing a positive maximum** among the final six scores. Inside each search, B81F78/B81F80 instead rejects candidate<=best, preserving the **first accepted angular candidate on a tie**. CandidateE+08/+44/+48 differs from later action commit BD13BA..BD13CE toP+BCC/BD0/BDC=CD and the existing BBFA60 execution.

The holder search input normally uses DribblingRoll1160, but at P+C98==absoluteTick it uses **FirstTouchRoll1164 for V>=264** (B7E962..B7E98B). V>=270 can replace that input withR(input) ifR(pressureBC0)>StrengthRoll1184. For V>=280, step=max(5,30-trunc(input/2)), increased to divide360; oneR(step) shifts the facing-relative lattice. Thus the earlier Dribbling-only description applies to the ordinary continuation, not every initial-contact tick. Search RNG must never be called as a display getter.

BCB390 changes merit with ordered ability/context rules. With TeamworkRoll112C==0, one leaf adds DribblingRoll cubed/(R(signedByteBC8)+3), using integer arithmetic, before further shaping. E.byte4E plus nonzero Decisions can reduce the score to1 or max(1,score/10), depending on1174. **1174 is independently produced as signExtend8(R(signExtend8(P+9CC)))**, B67887..B678A8; its semantic name remains unknown. Final BCCF19..BCCF8D compresses excess as threshold+(score-threshold)/20, sometimes twice; these are soft thresholds, not hard caps or normalized probabilities. Complete per-angle geometry/scoring and preceding threshold formulas remain partial.

Evidence: dribble_manifest_v2.json, dribble_native_asm_v2.txt, REPORT.md and VERIFICATION_DRIBBLE_11.json. No3D provider/animation or runtime acceptance is claimed. The separate incomplete first_contact10 branches remain open.

### Running miscontrol and separate native holder/runner fields

[dribble_miscontrol_12/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/dribble_miscontrol_12/REPORT.md) adds eleven frozen copies/eleven exact native spans, **STATIC only**. BBFA60 first calls BB4AB0; its speed-ratio/RNG gate can call BB4190 and a separately gated state handler B46AE0, then return before ordinary dribbling. No opposing tackle winner is established by that branch.

A separate early BBFE4D..BBFE8D leaf requires DribblingRoll1160==0, effectiveDribbling10B8<currentSpeed/10, effectiveTechnique1090<local targetDistance and **fresh Concentration B2D460(P,-1)==0**. Converter UI38/raw4F/effective10A0 is independently established. B2D460 actual ABI ECX=P,one limit word/RET4; -1 disables its minimum1 guard. This is not a comparison of another cached Dribbling roll. Failure of the gate continues ordinary execution.

BB4190 actual ABI ECX=P,one word/RET4. It resets the **active** BALL, clears oldBB0/M804 at BB41B2/BB41B9, sets M83C=P, and at BB430E/BB4316 builds active outgoing actionCF (`ME_MISCONTROL_BALL_WHILE_RUNNING`) with midpoint-facing error[-10,10), native distance speed/10+10 and force-like speed+100. BB4332/BB4339 sets PBB1/M824=P and BB4349 writes PBDC=CF. The Concentration-failure caller sets CE0=tick+3/CE4=0, records native event AD44E0 and returns before ordinary mover execution.

**Ordinary dribbling also clears holder804.** BC0227/BC0242 builds activeBALL, BC026B plans player motion; BC0284/BC028B sets BB1/824 and BC02AA/BC02B0 clears oldBB0/804. Therefore804==0 is not proof that a rival won possession and does not alone distinguish miscontrol from normal running onto the next touch. Keep directHolder804, native runner824/BB1, marker83C, action/history, trajectory and contact timing separate in the proposed3Dframe. Full actor-field lifecycles and animation/skeleton remain open; no capture/provider/runtime implemented.

AD44E0 ECX=MATCH,2words/RET8 writes tick810/actor808/action80C and actorF1C; it is separate from physical trajectory construction. B5EAF0 returns a next marker>=currentTick or currentTick, not a universal fixed delay. B37100 can mutate/clamp P9CC in local feedback, reinforcing dribble11's unresolved mutable1174-derived state. Evidence: miscontrol_manifest.json,miscontrol_native_asm.txt,REPORT.md and root VERIFICATION_DRIBBLE_MISCONTROL_12.json. Full opposing tackle/slide arbitration, self-touch/reception and injury consequences remain open.

### Self-touch reacquisition and the executed-contact tick

[self_touch_13/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/self_touch_13/REPORT.md) closes BB33E0's acquisition/redispatch boundary with thirteen frozen copies/thirteen exact native spans. **STATIC only**, same157f484b EXE. BC174D→BC03E0→B2A5E0(true) tail-jumps at BC04A8 to BB33E0. Self-context requires previous action CD/D2/D3/D5/C8/C9/CF/CA plus either M83C==P or P.EC8==P; it does not test824 or prove present contact. Both BB33E0 endings call B7A780, then BF75D0, then tail-JMP BC1180 at BB3769/BB3792. Renewed execution is synchronous, before a tick increment on that chain.

B7A780 ECX=P,two words/RET8 skips acquisition when PBB0==1. On the traced physical continuation it resets **active BALL** through B5E880; B7C033/B7C0EF stores holder804=P, **B7C042/B7C0FE stores M7E4=currentAbsoluteTick5F2FC**, then clears prior runnerBB1/824 and resets5F454=-1. B5E880 also writes currentXYZ into the tick-mod8 recent-history slot and resets BALL08/0C/10 to that tick. ADBF20 initializes7E4=-1; bounded R5 b*/ad*/ae*/af* text search found initialization and these two direct stores, not a proof against aliases/all writers.

**C98 is not every-touch time:** B7C17F/B7C186 skips its update when B2A5E0 is true; only the false continuation writes C98=currentTick at B7C198. B7C5AA later sets83C=P, but83C also changes on miscontrol/deflection/reset paths and is not universally paired with7E4. Conversely AD4530 can set824/BB1/5F454 at candidate selection B8AD51 before contact. BC1180 writes PBE4=tick at BC11B5 before later rejection gates, so BE4 is a dispatch-attempt stamp, not guaranteed contact.

A self-touch followed immediately by another dribble can temporarily acquire804=P/clear824, then finish the same tick with804=0/824=P again. That conditional static composition explains why snapshot pointer changes alone can miss contact. M7E4 supplies acquisition timing on the mapped path but no unique per-contact serial or universally paired actor. Proposed3D capture should retain proven actor/tick/XYZ at the commit boundary with generation/event serial; sampled frames report uncertainty and cannot invent missed same-tick events. No runtime hook/provider, atomicity, physical seconds or skeletal pose is established. Evidence: self_touch_manifest.json,self_touch_native_asm.txt,two bounded field-search receipts,REPORT.md and root VERIFICATION_SELF_TOUCH_13.json. Full contact arbitration/opposing tackles, all field lifecycles/serialization and remaining reception exits stay open.

### Opponent contest: block tackle merit and physical outcome

[block_tackle_14/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/block_tackle_14/REPORT.md) follows one admitted opposing contact into901/385 BLOCK_TACKLE. **STATIC/R5+exact bytes only**, same157f484b EXE; sixteen copies/sixteen spans. B68BA0 caches native actorEC8, taking actual holder804 directly on its nonnull leaf; null804 has separate824/7E8/840 candidates, not inferred rival possession. B721CB persists opposing actor9E4 index toBEE. Selection/admission remains broader than this bounded continuation.

Native B71A5F..B71ACF gives Mcore=20*(R(Tackling10A4+2)-Q)+M0-100-trunc(R(Q)*opponentStrength1184*opponentBalance117C/max(1,opponent70)). Q is local[ESP14], with preceding context formula partial. B71BAE..BC3 selects **Q==0 block385; Q!=0 slide384** at this checkpoint. Thus the stated opponentStrength×Balance penalty is **zero on this particular blockQ0 leaf**. R0 still consumes generator state: B48B90 ECX=P/one bound word tail-JMPs via MATCH+C4C toF56800/RET4; F566F5 consumes state before bound multiplication. Do not skip R0 or generalize this cancellation to every tackle branch. Further merit/admission modifiers can change Mcore or refuse the action.

Before dispatch BAD5F0→BAC0A0 can replace the action. Native BADA31/36/38 proves BAC0A0 receiver is contextM5F2C4, six words/RET24; R5's one-argument prototype is incomplete. Full rules/foul rewriting remains open. Actual BC17F2→BB25E0 (ECX=P,one context word/RET4) reaches sequential **R500<M, else R300<M, else R100<M** using final meritBD8. Success routes B7A780 acquisition, with Technique/facing/pressure gates choosing timing or immediate BF75D0→BC1180. M>=100 routes acquisition by the third test at this checkpoint; this is not an overall tackle probability.

Successful committed B7A780 assigns holder804 and stamps7E4 as in self-touch13. If all three tests fail, BB29CC calls AE6570(ECX=MATCH,P,0,1,0): clears old holderBB0/804, marks83C and builds **active BALL** at AE7036/AE703C; it does not award a rival possession. Action/counters/commentary do not replace these physical outcomes. Generic state-helper integers are not recovered3D poses. Evidence: block_tackle_manifest_v3.json,block_tackle_native_asm_v3.txt,REPORT.md and root VERIFICATION_BLOCK_TACKLE_14.json; older12/13-copy manifests preserved. Full target/Q/final merit, sibling slide900 execution, rules adjudication, later loose-ball acquisition and runtime capture remain open.

### Slide tackle: physical release and two actors' recovery

[slide_tackle_15/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/slide_tackle_15/REPORT.md) closes sibling900/384 execution, **STATIC/R5+exact bytes only**, same157f484b EXE; fifteen unchanged copies/fifteen spans. Actual **BC17DF calls BB20A0, ECX=P, one contact-context word/RET4**. It first uses actual holder804, else validates BEE through the team actor array. On the context500..599 valid-opponent branch, B299C0(P,O) places the tackler's sample halfway toward O; B29870(P,2) later places it halfway toward the ball and stamps currentTick. These are native movement/contact samples, not recovered bones or sub-tick collision timing.

Valid O core: **R(P.Strength1078+P.Tackling10A4)** versus O.StrengthRoll1184 requests **B46760(O,4 if draw<O.roll else8,1)**; native BB243E explicitly sets ECX=O. It then anchors P, draws **q=R(P.Tackling10A4+2)**, and invokes **AE6570(ECX=MATCH,P,0,1,q)**. q is consumed as signed low byte, not a normalized win percentage. After outgoing-ball construction it calls fresh **B2D1F0(P,-1)**; own requested recovery is8, or6 when result>15, or4 when additionally P.AgilityRoll1180>5. The final **BB25B8 B46760(P,duration,3)** affects P. No-valid-O continuation skips opponent comparison/fresh Determination and requests own8 after the same ball helper. No total RNG-call count is claimed across preceding context and deflection callbacks.

Determination is independently typed **UI30/raw4D -> effective1058**, native B2E2C4/C8/D6. B2D1F0 is ECX=P, one limit word/RET4: r=R(max(2,D+2)), f=trunc((P1038*D+5)/10), if unequal resample normalized upper-exclusive Range(min(r,f),max(r,f)); nonnegative limit<=D floors r<=1 to1. Caller-1 disables floor. P1038 meaning remains open. This is fresh, not cached114C. Strength/Tackling/Agility naming is bound to the retained AD1730 conversion and native producers.

B46760 is ECX=affected actor, (duration,flags)/RET8 with a protected-state guard. Normal flags1 physically stop/update movement through B466E0/B4BA30; flags2 also set actor3C=FF; CE0=currentTick+duration, CE4=0. Native ticks and state bytes are not calibrated animation durations/poses. The slide executor has no direct BD8 merit comparison, B7A780 acquisition, or new7E4 store. Both physical continuations build **released/deflected active BALL** through AE6570, clearing old holderBB0/804 and recording83C; immediate possession is not awarded. A short loose ball or longer clearance still needs later owner resolution; unknown callees/full trajectory retries remain open. Block14's Q-nonzero slide selection and prior BAC0A0 rewrite remain separate admission evidence, not proof that every900 comes from that merit checkpoint. Evidence: slide_tackle_manifest.json, slide_tackle_native_asm.txt, REPORT.md and root VERIFICATION_SLIDE_TACKLE_15.json. No FM runtime/capture or renderer implementation.

### Loose ball: pairwise candidate arbitration and a conditional control commit

[loose_ball_16/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/loose_ball_16/REPORT.md) adds **STATIC/R5+exact bytes only**, same157f484b EXE; nineteen unchanged copies/nineteen spans. One conditional chain: actual **BC1614->BAFF00 run19E** inserts planned candidate7E8/7EC; later B68BA0 chooses contextualEC8 against runner824; admitted **2C3 BC1800->BB68B0->B7A780** commits holder. This is not the complete scheduler or a guaranteed winner after every slide/clearance.

BAFF00 ECX=P/no word/RET first admits BAF1B0 and builds movement, with possible independent XY errors[-10,10) when R(trunc(P70/50))>AnticipationRoll1140+PositioningRoll1158. For incumbent I=M7E8, **BB0067 B29080 receiver is I**, not P. True plus I.Decisions1144*I.Anticipation1140+P.Decisions1144*P.Anticipation1140>=6 preserves I at that gate. Otherwise earlier PBE0 replaces; a DD8/824 relationship override can also replace even with later PBE0. Remaining tie-break **BB00F7/BB00F9 ECX=P then BB00FE/BB010A ECX=I** calls AD4270 on the same targetXY, requiring dP<dI, PBE0<=M7EC and P30<=PBE0. Equal tick and equal facing-adjusted distance retains incumbent when earlier gates/override do not intervene. No UID/global actor-order tie policy is proved. AD4270 is ECX=actor,two XY words/RET8,EAX distance; R5's two identical-looking calls/void return hide these distinct receivers.

B68BA0's null804 refresh has actual runner-vs-candidate time leaves: V>=280 with R=M824 distance70<10 and ballZ<25 selects R; otherwise eligible O=M7E8 with O70<K and **max(O30,M7EC)+4<max(R30,M5F454)** selects O. A second leaf uses O70<R70 and endpoint/planned-tick inequalities. K, subsequent alternatives, cache invalidation and whole actor order remain partial. EC8 remains context, not owner. BA9D1A B68BA0 precedes BA9D30 B8AA70 with another intervening priority predicate. B8AA70 admits contact only after height/distance/self-context/runner gates; B8ACE3 B6DE00 output is persisted toBDC. Selected2C3 may defer to0 at B8AD23; B8AD51->AD4530 can assign824/BB1/currentTick before contact. Actual BC1180 can refuse/rewrite and clears own7E8/7EC when leaving the run-action set, before contact dispatch.

BB68B0 ECX=P/no word/RET has a Strength1184+Balance117C versus distance70 mode comparison with contextual O; **BB690B B2A5E0 receiver is O**. Both physical endings anchor **B29870(P,2)** and call **B7A780(P,BD8-1000,4000 or1000/5000)** at BB6C45/BB6D71. Both acquire P; the mode boolean is not a separately proved winner lottery. One waits/redispatches, the other BF75D0/BC1180 chooses again synchronously. Actual commit **804=P,7E4=currentTick** also clears both planned candidates:824/BB1,5F454=-1, **7E8=0/7EC=-1 at B7C077/7D or B7C145/14B**. Candidate disappearance, BE4 attempt,83C attribution and planned ticks are not acquisition evidence. Same-tick renewed actions can release again;3D needs native contact/commit actor,tick,XYZ and a separate event serial, not inferred pose or resampled RNG. Full B6DE00 alternatives, rules, scheduler/order and runtime capture remain explicit gaps. Evidence: REPORT.md,loose_ball_manifest.json,loose_ball_native_asm.txt,functions/ and root VERIFICATION_LOOSE_BALL_16.json.

### Tick actor order: side/slot admission, owner swap and first merit tie

[actor_order_17/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/actor_order_17/REPORT.md) closes one **STATIC/R5+exact bytes** chain, same157f484b EXE; thirteen unchanged copies/thirteen spans, first twelve-copy evidence preserved. AEF770 owns the tick. **AF26C4 AE2830(ECX=MATCH,one mode/RET4)** resets queueBF0 then traverses native side pointers5F2D4,5F2D8 in order, each current TEAM5E8 slot ascending to unsignedTEAM644. Admitted actors **AE44FA B29610(ECX=P,no word/RET)** append to M+B28[count], increment signedBF0, without shuffle/dedup in that helper. Eligibility has RNG/state gates; underlying array UID/home-away ordering and every queue writer remain open. B53170's two outer-driver calls XOR actorXY/facing, not a demonstrated random-order draw.

On **flags5FC54 bit200 set**, **AF57C6 BA9FE0(P)** evaluates each nonnull queue entry forward. BAA225 tail-routes eligible runner to BA9B90/contact choice16. After decision pass **AF5800/AF580E swaps actual holder804 with last queue entry** (not stable append), then **AF5817 AED4C0(M)** arbitrates, then **AF5836 BC1180(P)** executes nonnull entries forward. Count is re-read; B295D0 can leave null holes and callbacks can append. Candidate7E8 may survive from earlier ticks; **AF57A3 AD44C0** clears it only on the checked candidate20<=activeBALL08 condition. Thus first-empty7E8 insertion in16 follows resulting execution order, while an existing7E8 remains incumbent; it is not a side0 possession guarantee.

**AED4C0 V>=292** scans post-swap queue contact-action ranges64..7F,C8..D5,12C..13C,1F4..201,2BC..2C5,320..326,384..387 (excludes run19E). **AED5CA JLE** keeps the first equal BD8 maximum; M7F0 is selection, not holder804. Eligible actors are saved through **D04AD0 ECX=local container,one pointer/RET4**. Exact PE **01586908 bytesA0E15000 binds vtable015868DC+2C to50E1A0**, ECX=container,one index/RET4 indexed getter. Nonwinning2C3/tackle actions become25C before actual dispatch. Initial maximum is not unconditional final winner: late ordered **AED950..AEDA2C** can choose the first nearby25C actor S with S.EC8==Q, Q.BBD==0,d<=10, Decisions/query gate and S.BD8-d²>-500, rewrite oldQ25A/newS1F8 and change7F0. Full intervening context/rules and old V<292 arbitration remain partial.

These callbacks occur at absolute tick t before ordinary **AF8254 5F314=t**, phase-gated5F2F8 advancement and **AF8281/AF8286 5F2FC=t+1** from clock9. Surviving selected action still needs dispatcher/contact16 and actual804/7E4 stores. Entry/exit5F22C is not atomicity proof; same-tick nested dispatch/release can hide transient ownership in polling. No FM runtime/capture/renderer. Evidence: REPORT.md,actor_order_manifest_v2.json,actor_order_native_asm_v2.txt,functions/ and root VERIFICATION_ACTOR_ORDER_17.json. Complete scheduler/actor order across all phases and global winner remain explicit gaps.

### Airborne choice: real IDs, reach and one diving-header setup leaf

[air_contact_18/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/air_contact_18/REPORT.md) adds **STATIC/R5+exact bytes only**, same157f484b EXE; seventeen copies/seventeen spans. B2BDC0 names **2C1 DIVE_TO_HEAD_BALL**, **2C4 SET_FOR_OVERHEAD_KICK**, **131 BICYCLE_KICK**, headers132/133/134, **135 DIVING_HEADER**,137make-sure head and7Coverhead clearance. **12F is LOB**. No separate VOLLEY name occurs in bounded B2BDC0/BD1890/BE0320 or retained name map; not proof that no volley-like movement exists anywhere. Actual BC177C->BC1F40 setup and shot BC14A5->BB5E50 are separate layers. Prior bicycle/ordinary-header physics remains in shot01/shared02, not re-audited.

Normal B6DE00 classification resetsBBD at B6DEB9. B6E17B **B29BA0 ECX=P,one distance/RET4** gives reach=trunc((Jumping1070-distance70+2)/4)+(WorkRateRoll1134==0?18:20). Negative reach-Z setsBBD=1. Otherwise native airborne5FC5E=(Z>15) triggers prior-height **B5EB50 ECX=activeBALL,tick-1/RET4**, falling-height margin adjustment andBBD=1 at B6E1D1. Thus this normal branch can retain foot-contextBBD0 for low airborneZ<=15 within reach. Reach is not calibrated body height. **1134 is WorkRate UI36/raw37->106C->B2D4F0**, not Bravery; **Bravery UI27/raw45->10BC**. Separate B35200 context and earlier contests remain partial.

One complete near-goal dive leaf **B7041F..B704E7** requires free804,BBD0,B2A5E0(P)false, goal distanceg<120 and facing<=30degrees from goal (B488F0 width60,ECX=P,four words/RET16). Ordered **R100 then R(g)** must satisfy second<first, then **Z>20-trunc(Bravery10BC/2)**. Merit += **Heading10B0*Agility428-12*q**, with q native local[ESP14] upstream semantics open; returns2C1. Heading10B0 and shotHeading10B4 are context-adjusted fields from the same UI14/raw1C. Other dive leaves and earlier exits remain outside this bounded result.

Actual **BC177C->BC1F40 ECX=P,no word** copies ten action DWORDs (BDC2C1->C04), anchors B29870(P,2), **B487A0(P,1)/RET4** writes movement sample state, then **BC1F88 B7A780(P,BD8,20hex)** (no minus1000). Acquired continuation makesBBD1 if20flag andBBB0, then **BF75D0 and tail-JMP BC1180** renew choice; not guaranteed shot. If a shot is admitted/selected and earlier penalty/FK priorities absent, **BD19D3/BD19E2 C04==2C1 ->135**, before overhead131 priority. **BE0320 native jump-table135->BE0403** routes sampledD1C<=20 toBC73F0, elseBC7700; both ECX=P,oneD/RET4. D1C is sampled ability, not UI rating. Physical shot commit and3Dpose remain separate; no invented volley enum/animation, full physics or runtime capture. Evidence: REPORT.md,air_contact_manifest.json,air_contact_native_asm.txt,functions/ and root VERIFICATION_AIR_CONTACT_18.json.

### Power versus placed header: local geometry, height and force inputs

[header_builders_19/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/header_builders_19/REPORT.md), **STATIC/R5+exact bytes**, same157f484b EXE; twelve copies/twelve spans. **BC73F0/BC7700 ECX=P,oneD/RET4** receive133power/134placed. Diving135 retains its code while BE0403 routes sampledD1C<=20 toBC73F0, elseBC7700; notUIHeading. Ordinary133/134 selector remains shot01; setup2C1 boundary remains air18.

Power starts goal center; placed forms keeper/contextD40 angle and goalcenterX±w angles, w39 or39-trunc((180-d)/18) when ComposureRoll115C!=0,d<180. For H=D1C>20, **BC77F5 ECX=P->BC77F7 B48960** biases using SHOOTER X, not keeper: P.X<=center boosts right delta=max(2delta,delta+10), else left. Choose left ifdeltaR<deltaL, **ties choose+X/right**. Both then replace target by playerXY plus native direction-table vector lengthmin(d,150), direction measured from ballXY to selected goal point; local intent is not guaranteed final goal-line endpoint. B48B60 has true ECX=P,twoXY/RET8, giving player-origin outgoing angle; native incoming-angle comparison is separate.

Power height starts currentZ; ifd>3*(40-H), subtract trunc((d-3*(40-H))/10), floor0. Placed first Range(trunc(Z/2),Z); ifd>80-H subtract trunc((d-(80-H))/10), floor0. Exact multiply0x99999999 sequences establish reduction. Both5F430=Range(-2,2), recompute5F420distance. Power5F424=-1; placedR6-1. Local RNG operations: **power2** (range,Range100(S,S+100)); **placed4** (heightRange,range,R6,Range100300..400). R0 still consumes; selector/shared draws additional. S=M5FC6C units unresolved.

Both F0=trunc((r+10H)/2), F1=F0+trunc(min(2F0,cap)/2); power cap=max(S+100,300),placed cap=max(S-100,200). With alpha native incoming/outgoing angle difference, power F=clamp(min(F1,S+3alpha),400,600); placed F=clamp(min(F1,S+2alpha-50),200,500). Final floors follow the min and can exceed its prior bound. These are mutable force-like native inputs, not calibrated speed or goal probability. Both return max(H-10,0), but **BE04BC->BC48D0 V>=289 resamples B29660 and overwritesD1C atBC48F7/FC**, followed by technique/pressure/state corrections. Builder values are not finalaccuracy/trajectory; active BALL commit remains priorBB5E50. No limb/head pose, metricZ/FPS, full shot physics or runtime capture established. Evidence: REPORT.md,header_builders_manifest.json,header_builders_native_asm.txt,functions/ and root VERIFICATION_HEADER_BUILDERS_19.json.

## Shot, header, bicycle kick, and actual contact

Concrete continuation: [shot_contact_01/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/shot_contact_01/REPORT.md), static R5 plus25 exact-x86 spans. The37 source copies are hash-bound to the same supported EXE. This is a behavior map, not runtime acceptance.

**Four separate decisions/states:** B6DE00 chooses an acquisition/contact technique; BF6070/BCCFA0 admit and score a shot; BE0320/BD1890 choose and construct a shot intention; BC1180 dispatches BB5E50 to execute it. A setup animation code is not evidence of a committed shot.

The previously missing origin of **0x2C4 ME_SET_FOR_OVERHEAD_KICK** is B6DE00; B8AA70 writes its returned code to P+BDC. On the traced V>=0x261 continuation, after prior reach/contact gates, opportunity requires airborne byte M+5FC5E!=0 (now traced to ballZ>15), ballZ<AgilityRoll and ballZ<=20, FlairRoll>20, M+5FC6C below a time-related threshold, facing more than75degrees from goal direction, and incoming-ball direction at least45degrees from goal direction. These are native units, with airborne status now explained and 5FC6C physical units still unresolved. Later, when this opportunity survives earlier exits, goal distance<min(180,3*(FlairRoll+40)) yields0x2C4 and merit +=AgilityRoll*BalanceRoll*TechniqueRoll-400. An alternative branch uses JumpingEffective, CreativityRoll and a play-ball attempt. See the report for the actual ordered conditions and RNG.

Converter-backed distinction: **Agility UI40->raw48->effective428->roll1180**; **Jumping UI45->raw41->effective1070**. An interim message called1180 Jumping; that label is superseded by the converter and producer evidence. BB3B40 executes setup0x2C4 by B7A780(...,0x2000), re-enters BF75D0, then tail-jumps to BC1180. Refused shot admission can force **overhead clearance0x7C** through BF4B30 instead. Only an admitted/selected shot reaches bicycle-shot0x131.

BD1890 gives priority to penalty flags, FK flag, previous dive-to-head0x2C1, then overhead flag0x2000. Normal headed choices distinguish default0x132, power0x133, placed0x134, diving0x135, make-sure0x137. The ordinary headed leaf compares ordered RNG draws using shot ability D+1C, ComposureRoll, StrengthEffective, TechniqueRoll, keeper-angle D+24 and context pressure D+84. Diving0x135 uses the power-header builder when D+1C<21, placed-header builder otherwise. Setup0x2C1 itself re-enters the selector; it does not guarantee a header shot.

D+1C is a sampled **context ability**: BCCFA0 calls B29660. In an overhead context it samples min(FinishingEffective,TechniqueEffective); in an ordinary headed context it samples HeadingEffective. Finishing raw1B, Heading raw1C and Technique raw31 are independently tied through AD1730 and B66BD0. It is not a generic fixed shot-accuracy percentage.

For bicycle0x131, BC6C60 forms a circular midpoint of reversed facing and goal direction; insufficient TechniqueRoll versus (ballZ squared+5FC6C)/30 adds error in[-25,25)degrees. It constructs aimXY, native height10+R(30-TechniqueRoll), zero initial424/430 terms, and force-like min(600,Range100(300,500)+10*ability), then reduces context ability by20 with a zero floor. Shared BE0320 modifiers follow. Negative RNG bounds are preserved as an open domain issue: the height expression does not prove a universal10..39range. No speed, metres, anatomical pose, or final goal probability is inferred from these constants.

**Exact contact commitment matters for3D:** BB5E50 copies active BALL M+5F2B4 into scratch M+5F2B8. B29870 anchors the player's initial timed2Dsample: foot mode2 averages player and ball coordinates; headed mode0 uses ballXY. B5E880 then resets **scratch** sample0/history/starttick at current ballXYZ, and B61A10 builds the outgoing **scratch** trajectory. A conversion gate BAFA00 can leave this continuation. Only **BB5FB4 copies scratch back to active BALL**; BB6025..BB603D then clears the old holder/804 and records shooter830, with shot tick5F344 at BB604C. This is a static path-commit boundary, not proof of thread-atomic publication or calibrated sub-tick collision time.

BAFA00 is not established as an interception routine: its V<0x289 branch converts certain shot trajectories into pass0x66/headed-pass0x70 and redispatches. This replaces the provisional interpretation. A renderer must use coherent active state and executed action history, not a descriptor or newly built scratch path. It must also distinguish the contact positioning rule from an unrecovered foot/head skeletal pose.

Native ABI corrections are retained in the report: B49130's R5 omits goalXY-playerXY register arguments to B88450; exact x86 recovers them. B488F0 has4stackwords/RET16. BB3B40 and BC1F40 end in a tail JMP to BC1180. AD72F0 shortest-angle lookup initialization and ADA830 circular midpoint are also traced. These are not tested bindings.


### Shared correction after a technique has been chosen

The next concrete slice is [shared_shot_02/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/shared_shot_02/REPORT.md), with11 additional frozen copies,11 x86 spans and8 exact anchors. B7A780 rewrites P+BBD from its flags: overhead setup0x2000 resets it to0, while dive-to-head uses0x20 with a separate BBB gate. The aerial opportunity's earlier headed byte must not be carried unchanged into execution.

BC48D0, called inside BE0320, **resamples** B29660 and overwrites context ability D+1C for V>=0x289. It then applies technique adjustments, including minus20 for bicycle, minus10 for power/placed/header/diving/curled variants and plus10 for make-sure. Further pressure/Composure/state/pair corrections follow. This supersedes any interpretation that the individual builder's old ability-minus20 is the final accuracy. The new sampled value can be negative before later correction; do not silently clamp it.

Native BE05F1..BE0607 starts a shared spread term E=M+B527C-D+1C. BAA2F0 initializes that match policy constant to27 for V>=0x298 on the observed path. Ordered pressure/Composure tests can divide E; force, height/Technique, acquisition timing and facing can add or bound it. The D+6C cap itself depends on pressure and Composure. Later, when Composure>=pressure and E>10, one policy reduces it to(E-10)/2+10. Some version/state branches addR(5).

The exact **E==0 branch at BE0B5F jumps to BE1BC6**, skipping shared angular/vertical perturbation while retaining finalization. For E>0, V>=0x27B caps E at45 beforeR(E). This is not a global goal probability. The subsequent ordered angular/vertical correction is still partial; native negative-bound behavior remains open.

A closed final force-like leaf applies when context distance d>300: target=max(F-300,min(F,10*(ability+45))); w=clamp((d-300)/2,0,100); F=((100-w)*F+w*target)/100, using integer arithmetic. Otherwise interpolation is skipped. V>=0x262 then floors F at200. BE1C91 recomputes final aim direction; BE1D1A stores the intended action P+BDC and BE1D20 merit. Actual scratch-to-active commitment remains later at BB5FB4. These constants are native units, not physical calibration or a ready-to-use simulation model.


### Goalkeeper decisions, physical saves, and goal award

[keeper_03/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/keeper_03/REPORT.md) adds31 frozen copies/26 x86 spans. Converter/producers independently tie **Reflexes UI6->raw2F->effective10AC->roll118C**, **Handling UI4->raw24->effective10A8**, and **Positioning UI34->raw2E->effective1064->B2D0B0->roll1158**. GK-adjusted Agility uses effective10E8, distinct from ordinary428/roll1180.

**B72500** chooses keeper contact outcomes using active planned ball/player samples, including future tick+1/+2 feasibility. Its true ABI is ECX=P, one stack output-merit pointer/RET4; R5 omits that argument. Reflexes changes reach/difficulty through effective10AC, roll118C and Agility terms. After reach admission, Handling adds effective+R(effective+2) to retention merit in the newer branch, with contact/geometry/category penalties following. A native held-save continuation requires merit>=30, eligibility and geometry/height gates, Handling-related fast-contact tests, absence of existing holder/special actor gates, and shot-origin action0x12C..0x13C; B738B5 returns0x320. The corresponding non-shot continuation can select catch0x324 when ballZ>10. Full weaker punch/parry/touch selection remains open.

Positioning has a concrete movement effect: when roll1158==0, **BB0B50** independently perturbs angle-narrowing target x/y by[-10,10), clamps to pitch bounds and calls player mover B4BB20. Move-to-save executor BB0CD0 has a separate height/5FC6C/RNG admission for that error. BA60A0 target generation itself uses Positioning and goal geometry; its full producer is partial.

Held/catch actions0x320/321/324 dispatch to **BBC150**. After contact anchoring and the B28A00 area gate, **BBC63B calls B7A780(...,1)**, whose acquired-ball path resets active ball and sets BB0/holder804 to the keeper; it then waits16native ticks and preserves action history. Area refusal takes another physical continuation. Parry/slight-touch uses **BBC6B0**, Handling/Reflexes and RNG to construct a rebound; **BBD382 calls B61A10 with ECX=active BALL**. Rebound retries and last-touch state are real simulation; this contact is not the shot's scratch-copy boundary. The renderer must consume the resulting active trajectory/possession.

**Airborne byte correction:** AEF8E6 reads current ball state; AEF8EB CMP15, AEF8EE SETG and AEF8F1 store prove M+5FC5E=(ballZ>15). The earlier bicycle opportunity therefore uses height16..20 native units, also below its Agility roll. This supersedes the previously unresolved byte, without metric/body-pose calibration.

**Awarded goal versus predicted crossing:** planned BALL+3FB4/goal tick+14 is inspected by saves before crossing. Boundary classifier **B5EBD0** produces distinct exit/goal codes, then phase/referee/adjudication gates remain in AEF770. On its ordinary case4/5 path, **AF4E43/AF5046 call ADE280(team,0)**; **ADE388 calls B54100 with scoring MATCH_TEAM**, and **B54113 writes the incremented TEAM+5A0 goal counter**, with team/opponent stats and fixture interface updates. This is distinct from a not-saved action or predicted goal marker. Shootout/disallowance/advantage/own-goal paths are not all closed.

Additional ABI correction: B5EBD0 has ECX=BALL and **3stackwords/RET12**, despite R5 showing2. AF1168..AF117D passes x/y/z pointers; the recovered body uses x/y and ignores the third here. The broader goal logic and full save distributions remain partial; all new findings are STATIC, not FM acceptance.


### Deflection is chosen before off-line outcome labeling

[block_04/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/block_04/REPORT.md) adds13 frozen copies/13 x86 spans. A concrete B6DE00 Technique continuation changes contact merit by TechniqueRoll squared minus a local contact cost, compares a native Range100 draw with TechniqueRoll+20, then compares own-goal distance withR(200)+30 to choose deflection700 versus controlled0x2BD. Earlier contest/admission gates remain explicit limits.

BC1180 dispatches700 to **BBE680**. It calls **AE6570 with ECX=MATCH**, four stack words/RET16, passing the player and mode flags. The modern ordinary deflection continuation derives heading from player/current/prior-ball geometry, the incoming direction and RNG; it constructs outgoing force-like F=min(max(200,S-(3*angleDelta+100)),max(50,S-100)), with S=M+5FC6C in uncalibrated native units. It draws heightR(ballZ), another inputR(15)+2 and lateralR(4)-2. **AE703C calls B61A10 on active BALL**, not a renderer-owned bounce. Other call modes and retries remain partial.

**Correction to the planned0x2C5 edge:** off-line action709 is a later reclassification inside BBE680, not a separate choice/dispatch found in B6DE00/BC1180. With !BB1, an incoming opposing-team goal marker, playerX within50of goal center and playerY less than30from own line, BBE955 attempts deflection. New goal marker==0 controls the success commentary/reward, but **BBE9A5 writes0x2C5 even when the new goal marker remains nonzero**. The action label therefore does not prove a goal was prevented. Native trajectory, awarded score and phase remain authoritative. Own-goal attribution candidate834 is also distinct from awarding a score.


### Passing, receiver candidates and cross69 construction

[pass_cross_05/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/pass_cross_05/REPORT.md) adds29 frozen copies/29 x86 spans. **BEEEB0** enumerates receiver pointers from P+D48, with P+78->+644 as the consumer count, and **BEEAD0** rejects invalid/self/inactive candidates before geometry, pressure and subtype evaluation. **B2A130** initializes/sorts that array using per-receiver counters P+CEC and a different count field+70D; equivalence of the two count fields is unresolved. This is ordered evaluation with special/forced producers, not a uniform or proven nearest-first teammate draw.

The19-DWORD descriptor holds receiver00, passer04, subtype08, target0C/10/14, distance18, trajectory inputs28/2C/30, score34 and evaluation38. Best descriptor M+5F3C0 is copied to executed M+5F374. A **BED080** continuation builds the subtype through BEAD60, applies further gates/modifiers and BE1D80, then native **BEE979/BEE97B accepts a strictly better score**; equal-score cases have their own receiver/flag/risk/distance branches. Native BEEAB3 copies the19DWORDs. Passing admission and complete ties remain partial.

**BEAD60** selects **BE8EE0 cross69** only after earlier CDC/state alternatives and E54!=0; lateral target separation below120can clear E54 here. Its full upstream producer remains open. BE8EE0 has ECX=passer and E/O on stack/RET8. With K=E3C+DecisionsRoll1144, low K<=20uses distance-based z=t+R(20-t), t=clamp((d-150)/5,0,15). Higher K compares receiver A=Jumping²/20+Heading+Jumping against B=FirstTouch+Finishing; K<50adds ordered RNG. A<=B selects z0; otherwise z is drawn between18and max(20,receiverReach). Native **BE8FAD/BE8FB2 proves B29BA0 is called on the receiver**. A separate candidate flag shortcut selects z20.

CrossingEffective1080drives freshR(Crossing+2) and a force-like interval with normalized endpoints400+4R and600. Technique/current-height helper caps another trajectory input. After other force adjustments, **V>=0x298 applies a floor max(F,250,d)**, not a distance ceiling. If evaluation38>4, d>=180, z<20 and a fresh Crossing draw is nonzero, the builder raises z to20and reevaluates the path. This is a proposed trajectory and risk/cost-like evaluation, not pass-success probability. Full formulas, branch conditions, named attribute converters and native anchors are retained in the report.

Cross69/6A dispatches via BC0D60; ordinary passes via BC08C0. Both use **BBED80**. It anchors foot/head contact, resets scratch BALL, and **BBF55B/BBF562 builds the proposed path on scratch**. Receiver/opponent tests precede physical commitment: **BBF962 loads scratch source, BBF969 active destination, BBF96F calls BB47D0**. Possession/run-on/last-passer state changes are engine simulation. A selected receiver, action69 or positive merit does not establish successful reception. Faithful3D must follow committed samples and later native contact/outcome, with no invented spin, physical units or skeleton data.


### Movement samples, acceleration, recent workload and condition

[movement_06/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/movement_06/REPORT.md) adds20 frozen copies/20 x86 spans. Converted attribute producers prove **Acceleration UI39->raw3C->434**, Pace42->40->42C, Agility40->48->428, Balance41->44->430, and Stamina43->3F->C8. Stamina is additionally scaled by9B8/10000, whose full lifecycle remains open. B658D0's condition input CC-D0 has category/version-dependent effects; it is not a universal performance percentage.

**B4BB20** has ECX=moving/player object,8stackwords/RET32; R5's pointer-shaped X argument is scalar coordinate arithmetic. A V>=0x27F ordinary continuation accelerates by `((L-min(L,remaining_turn))*a(v))/180`, where L=Agility+Balance+80 and a(v)=max((Acceleration+3)/6,Acceleration-v/5+20), clamped to the requested speed-like limit. Facing-dependent branches separately limit speed, and B6AF20 sets normal turn step6C from Agility/policy with minimum10. Held-ball turning has Technique/ball-aux corrections. Other flags, braking and unusual signed states remain partial.

Coordinates use fixed-point14 accumulators and direction tables; **B4CFAB/B4CFAE SAR14** produces integer XY. The24B record contains XY00/04, cumulative cost08, per-step cost0C, speed-like10, facing16-bit14 and state byte16. **P34/38/3E/40 are planned endpoints; P44/48/5C/60 are current values.** P20/30 delimit the plan. No m/s or tick-to-seconds calibration is claimed.

**AEF770->B3DF30->B3DF5D/B48050** consumes the current native tick into current XY/facing/speed and cumulative costD0. **B3DF6C/B48190** updates the8-slot sample history and **160-slot cost ring E8**, maintaining its sumDC from consumed per-step record0C, with zero cost outside the plan. This closes a real planned-versus-current boundary; it does not make the history a match archive.

**B48A10** combines Pace42C, a virtual method+2C term and a nonlinear penalty from recent-costDC to produce a cap, floor30in the mapped continuation. The virtual method remains unresolved; no invented condition name. Separately, CC-D0 is exported by B326C0 as `(CC-D0)/10000` to match record119C+13; B2AB50 recovery and B49260 RNG recovery are distinct paths. Newer B3DF30 schedules major refresh by tick%320==P8%320 and roll refresh by tick%40==P8%40 under context gates. Rendering must consume executed samples without invoking movement planning or RNG; full effort lifecycle, off-ball coordination, clock/units and skeletal gait remain open.


### Off-ball priority, fatigue refusal, pressing and marking

[offball_07/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/offball_07/REPORT.md) adds26 frozen copies/26 x86 spans. The actual BA9FE0 non-holder continuation reaches **C16B20**, an ordered early-return pipeline. It is not another five-score max. Native **C16CC7/C16CDB** calls fatigue stage C025B0 before pressing stage C15710, after still earlier gates. Version branches reorder support/forward-run/fallback stages.

**WorkRate UI36->raw37->effective106C->B2D4F0->roll1134** is separately proved from StaminaC8. WorkRate sampling includes stateF94-dependent max-of-two or nested draws; draw order matters. After explicit holder/team/ball-distance/speed/context and earlier laziness gates, **C025B0** computes i=clamp(((CC-D0)+75000)/125000-4,1,4). If **R(DC-1600*i)>300*WorkRateRoll**, it writes action2TOO_TIRED and targetXY=-1. Native C02750draw/C02763compare/C02777write prove the leaf; negative RNG bounds remain open. True C025B0 ABI is ECX=P,E stack/RET4 despite R5 omission. BAE7C0's wait/history execution follows separately. This combines long-term condition and recent workload, rather than one universal Stamina percentage.

Press path **C15710->C15570->C13A00** rejects airborne ball and wrong-team/context cases and can prefer contact or mark alternatives. Modern admitted continuation selects target/intensity, opponent slot and **1A6CLOSE_DOWN** at C14BC7. **C0E850** is a separate marking alternative: B31910arrival estimate plus optional[-3,3)error when both Decisions/Anticipation rolls are zero; arrival<=opponent plan end can select **1A3MARK_BALL_PLAYER** at C10DFA. Predicted arrival is not a completed interception. B31910 can call the mover in forecast mode and must not be invoked by a renderer.

Mark executor **BB0780** adds independent targetXY errors[-20,20), clamps to pitch and calls B4BB20 only when action changed and **PositioningRoll1158==0**. Press executor BAFC90 uses its own cost policy/reconsideration. BB08F0 can retain an existing tactical movement plan. B89230 registers markers in opponentDDC/E14 and P+E08, with explicit too-many-markers diagnostic. Support **C0B390** chooses distinct1A1HELP_BALL_PLAYER via same-team geometry/space search; complete scoring and formation/width/depth/line/slider semantics remain partial. Native action, geometry, pressure and later contact remain authoritative for3D.


### Ball planar curve, height segments and attenuation

[ball_08/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/ball_08/REPORT.md) adds17 frozen copies/17 x86 spans. **B61A50/B61A5E** proves every B61A10 build draws from MATCH+C4C and stores3FCC. B61A10 remains ECX=BALL,11stack/RET44; B5FB80plotter is15stack/RET60. These are simulation calls that a passive renderer must not invoke.

**B5EFC0/B5E150/B5F290** build and step a19-DWORD planar curve context. Start/end plus two inner control points generate fixed-point14 first/second/third forward differences. Each step updates position+=delta,delta+=delta2,delta2+=delta3; c0uses a straight path with higher differences0. Calling this a cubic control-point curve is an algebraic interpretation of exact coefficients. A lateral input bendsXY; an independent angular-velocity/spin/Magnus model is not recovered.

A bounded **positive-q,no-contact/override** B5FB80 continuation uses z=z0+q*k+trend for k<=N/2 and z=z0+q*(N-k)+trend afterwards, with fractional trend from(z1-z0)*100/N. PastN, that trend step halves repeatedly. The alternate nonpositive-q continuation has other rules, including a decrement5in one rising branch. Exact **B616A7..B61750** supports this split; neither one parabolic law nor one constant-gravity model describes every recovered branch. Sample writer B61557/63/6B/7B writesXYZ/aux.

After each plot segment, **B61EFD/B61F04** records end ticks and marker count. Limit is4beforeV28D and20later, while buffer capacity is1000XYZ/aux records. Distinct Kv/Kd and3FE0 coefficients attenuate speed-like input, force-like aux, distance andabs(q); later targetZ becomes0. Initializer B5F370 supplies defaults300/400/300but PITCHflags and contact/version/state terms modify them. Do not rename these universal friction/restitution constants. Contact redirection/RNG and full environmental/post/crossbar/net branches remain partial.

Current **B5E370** reads the clamped free-ball plan only with no holder; held/dribble/restart states can instead derive ball position/height from player motion and possession context. A faithful3D view follows native committed samples and later contacts/adjudication. Curve formulas do not recover metric units, tick rate, skeleton or contact-foot/bicycle animation. Full collision and integer/RNG fidelity remain open.


### Clock domains, pitch axes and the executed playback window

[clock_axes_09/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/clock_axes_09/REPORT.md) adds22 frozen copies/22 x86 spans and82 exact x87 operand-byte records. This supersedes the earlier fully-unresolved clock description within the bounds below. **AEF778 sets5F22C=0 at update entry; AF82B3 sets1 at an exit. AF8254 stores last processed motion tick5F314. AF826E advances match-clock5F2F8 only under phase gate !(flags&08000001)&&(flags&20000); AF8286 advances absolute5F2FC independently on this continuation.** The flag is a quiescence candidate, not a proven lock/atomic snapshot protocol; bypass phases can skip motion/history processing.

R5 omits essential x87 state: helper0112F26C consumesST0. **AD9C80 true ABI ECX=MATCH,tick argument/RET4** computes integer_conversion(tick*doubleB5270/480+1), then phase clamps/offsets; summary mode uses a different source. Constants1/480 and1.0 are byte-bound. **BAA34A/BAA356 initializes scaleB5270=1.5**, so this policy gives320active-clock units per nominal displayed minute. **AD7A90** computes minutes*480/scale plus period-break additions15/5. This is not measured wallHz/FPS or a universal physical-seconds conversion; another duration API's*8factor does not settle that gap.

Actual pitch ownership is closed: **6D8DB5/6D8DBC** stores6E1620factory result atMATCH5F2C8; **6D94CF/6D94D7** passes it to **6E13D0**. Positive source short4E/50become lengthY=clamp(10*4E,1000,1300), widthX=clamp(10*50,650,1000); missing/invalid defaults1100/750. Pitch18/1Care centerX/centerY; B51AC0 and B5F370 bind player/ball bounds to these dimensions. Thus10native horizontal units per stored source dimension unit is proved. Metre naming for that source and verticalZ calibration remain open; do not transfer horizontal scale toZ.

Native presentation6E9580/6F39B0 samples **max(0,absoluteTick-1)**, matching the ordinary driver completion convention. **6F39B0 can also advance simulation through6F2CF0**, so it is not a passive reader. Plan endpoints/future records are not historical frames; a current holder cannot reconstruct an old possession timeline, and endpoint clamping does not prove an old sample was retained.

The report defines a proposed typed frame with generation/hash, absolute/sample/active clocks, phase/scale, identity, sampled motion/ball/possession/action and source-window status. Future separately authorized passive capture must reject torn/stale/unsupported windows and break interpolation at contact/possession, goal/restart, teleport, period/reload or unproved plan continuity. Double reads and5F22C are filters without formal atomicity. **No frame provider, capture,3D renderer or runtime acceptance was implemented.** Skeletal/contact animation and full clock/unit/replay coherence remain open.


## Coverage ledger for the complete request

| Area | Established slice | Next unresolved mechanism |
|---|---|---|
|decisions|actual on-ball selector,5score fields, strict-winner leaf, distinct execution|complete producers, perception/horizon, every tie/forced action|
|reactions|prior team-talk state changes/flags and dissent executors|all effects on performance, exact probabilities|
|dribbling|named attribute chain, spatial search step, heading/distance error and native movement|all candidate scoring, fouls/miscontrol and pressure interactions|
|passing|receiver enumeration/history, descriptor comparison, common scratch executor and active commit; first-touch difficulty/acquisition/retry (23), bounded opponent scratch-path reach and height gates (24)|all scores/ties, complete risk/accuracy and later reach budget, full ordinary reception and interception|
|crossing|cross69 subtype gate, receiver aerial-versus-ground attribute comparison, height/force/RNG and fallback; ordinary E54 admission and named CrossBall/CrossFrom instruction paths (21/22)|all other admission routes,6A, complete risk model and observed tactical frequency effects|
|shooting|shot admission, sampled context ability, technique priority, scratch path and commit|complete candidate scoring, final aim/error and block/save/goal outcomes|
|headers|headed shot RNG leaf, Heading context ability, dive setup and power/placed builders|full aerial contest, contact timing and outcomes|
|overhead/bicycle|opportunity/merit and alternative branch, setup/renewed decision, shot or clearance, initial trajectory parameters|all earlier contest exits, shared final shot modifiers and full body/contact animation|
|off-ball|ordered selector, press/mark arrival alternatives, Positioning target error, marker registry, native mover; tactic position0x192→BB08F0; space/overlap→BB05E0; marking→BB0780; closing→BAFC90|target production, formation/role/defensive-line coordination|
|goalkeeper|B72500 selection, Reflexes/Handling chains, Positioning target error, held acquisition and active rebound builder|complete weaker hold/punch/parry tree, retry distributions and reaction timing|
|ball physics|cubic planar differences, bounded height recurrence, segment attenuation, bounds/goal geometry, controlled-ball reader|units/clock, full environment/frame/net/ground collision and integer overflow fidelity; no spin/Magnus claim|
|tactics|distinct movement/marking/set-piece actions, targets and bitmask use|all sliders/roles→score/movement paths|
|attributes|47enum conversion and named effective/roll chains above|all modifiers, source DB field binding and whole-system formula|
|fatigue|conditionCC-D0 versus recent-costDC, StaminaC8, WorkRate/RNG refusal leaf, phased refresh/recovery; action2TOO_TIRED→BAE7C0; debug conditionP+9B6; state-adjusted movement|complete condition lifecycle/cost policy and virtual speed modifier|
|pressure/emotion|opponent geometry scanBC0, morale roll, team-talk/dissent state|every semantic field and complete response probabilities|
|randomness/replay|match RNG, interval bounds, sampled attributes, controller divergence diagnostic|all generators/order/seeds, complete deterministic replay|

Debug names give stronger anchors than commentary; a direct branch is stronger than a name. Neither implies runtime frequency.0x76Ddissent is not commentary894. Previous controversy map remains valid within its documented scope.

## Prior runtime evidence and safe read boundary

`07_TEAM_TALK_REACTIONS.md` and `TEAM_TALK_ENGINE_AUDIT_20261110/RAPORT.md` establish stored talk effects and changes to runtime morale/pressure/focus-related fields. Prior H1/H2captures validate flags/lifecycle, not every numerical delta or later performance. Latest R16display acceptance supersedes older PENDING paragraphs for its actual tested scope.

The existing `BoundedTeamTalkProvider.cs` has a class-validated MATCHroot for its supported talk context. It is a reusable starting point, not a motion provider for all players/ball or every replay screen. No duplicate H1/H2test was run.

## Faithful3D contract — design, not implementation

Keep native simulation responsible for decisions, contacts, trajectory, referee and result. A renderer can consume executed samples and action records. It must not advance simulation or RNG, replace the native ball trajectory with an unrelated physics result, or present future planned samples as past execution.

A proposed frame contains process/match generation, tick/revision/phase, UID+slot, raw axes/units, playerx/y/direction/state, ballXYZ/ball-player, action codes and availability flags. Preserve unknowns; do not substitute zero. Contacts, possession changes, goals, restarts, period changes and reloads break interpolation continuity.

For future separately authorized runtime capture, validate classes/pointers/UIDs and compare identity/tick/window before and after bounded reads. Reject torn frames; two equal reads are a practical filter, not formal atomicity. Do not publish a stale frame as current after failure. No new provider was implemented or run.

No skeleton, limb pose, contact foot, torso/head orientation or complete bicycle-animation timeline was recovered in this slice. That bounded negative result is not proof none exists anywhere. Procedural body animation would be a presentation interpretation requiring synchronization to native contact events. Player icon height0/0.5/1does not solve this.

The1000-sample ball buffer is a planned bounded path, not proof of1000played frames. The8-slot history is not a whole-match archive. New actions can replace future plans.

### Minimal frame sources and publication limits — slice20, STATIC

Bounded report `frame_contract_20/REPORT.md` consolidates movement6/ball8/clock9/contact13 and adds13R5/PE function copies. `MINIMAL_FRAME_CONTRACT_DESIGN.json` is a proposed typed contract, not a provider or captured frame. PlayerXY liveP44/48, facingP5C and speedP60 differ from endpointP34/38/3E/40. Sample records are24bytes: XY0/4, cost8/C, speed10, facing14, state16. B48050 ECX=P,7args/RET1C returns AL=sampledXY differs from liveXY, **not sample validity**. Its modern prestart P368 modulo8 branch has no traced age validation. BodyZ is unproved; icon height is presentation.

B5FB60 ECX=BALL/noargs sets3FE4=current5F2FC then tail-jumps B5EF30. That publisher copies max8 **raw planned**16-byte XYZ/aux records into BALL3F2C modulo8; outside the plan, including below start, source is its END record (nativeB5EF69/70/72). It does not call the holder resolver. B5E4F0 ECX=B,4outptrs+tick/RET14 reads oldtick via rawring without a traced oldest-age/slot-tag check; B5E640 sameABI resolves current possession context even for oldtick, or current free plan. B5E370 ECX=B,4outptrs/RET10 resolves current position; normal held-ball fourth output has sampled-speed provenance, unlike free-ball trajectory aux. Thus the rawring/currentowner cannot alone reconstruct historical visible held-ball frames.

BB47D0 ECX=destBALL,source/RET4 copies1000 planned records **plus all8history slots3F2C..3FAB and3FE4**. B5E880 ECX=receiverBALL,XYZ/RET0C overwrites current history slot/reset bounds at the same tick. A plan commit can replace historical bytes too. Initial normal-driver AF0ECC→B5FB60 and AF0EF3→B5E370 fillM5FC60..6C before later decisions/contact work; **later path-dependent cache writes also exist**, e.g.AF59DF writesZ. This corrects interim wording that cache necessarily stays unchanged until next iteration. Normal AF8254/AF826E/AF8286 confirms processedtick/gatedclock/absolute tick boundary, not universal final post-contact publication.5F22C entry0/exit1 is a call-level diagnostic; bounded paths do not prove global synchronization absent or present. Native consumer6E9580 requests max(0,absoluteTick-1);6F39B0 invokes simulation controller and is not a passive getter.

For a future separately authorized reader, validate supportedhash/classes/identities/generation and compare tick/phase/owner/plan-pointer/bounds before and after bounded reads; mismatches are unavailable/torn. Equal reads/flag1 are filters, not atomicity proof or protection against every same-tick ABA. Runtime must validate the publication boundary. The design carries provider-owned frame/event revision, requested/source tick+window/provenance, separate clocks/phase/scale, actoridentity/team/slot+rawXY/facing/state/speed, resolvedballXYZ/context, explicit unavailable fields. XY metre label, Z calibration, FPS, body/skeleton pose, spin and UID-offset binding stay open. No new runtime or provider implementation occurred.

## Next bounded slices

1. Slice20 defines the minimum static frame-source/provenance contract and exposes raw-history/possession limits; runtime publication/coherence, age validation and metric calibration remain open. Reuse these frozen facts before any separately agreed passive capture.
2. Continue dribble per-angle scoring/contest/miscontrol beyond dribble11 and **BF3A70→BEEEB0**play-ball scoring, retaining proved attributes, tie policies and separate execution boundaries.
3. Trace movementB4BB20and24Bsample generation through Pace/Acceleration/condition; then tactical targets, pressing and marking.
4. Close BALLbuilderB61A10/plotB5FB80segments, aux, units and contact/bounce/boundary cases. Do not name unproved fields wind/spin.
5. Continue the now-located shot/header/bicycle chain at shared BE0320 final modifiers and block/save/goal outcomes; trace goalkeeper reach/reaction and all acquisition contest exits. Preserve the established scratch-to-active contact boundary and separate result from renderer pose.
6. State/RNG/reload/replay coherence, then an offline3Dplayback prototype consuming frozen executed frames. No renderer readiness is claimed before that contract exists.

## Evidence and resumption

Initial:`native_string_inventory.json`, `action_name_map.json`, `commentary_event_inventory.json`, `selected_function_manifest.json`, `boundary_evidence_manifest.json`, `frozen_function_copies/`, `simulation_render_boundary_asm.txt`, `inventory_manifest.json`.

Clock/axes:`clock_axes_09/REPORT.md`, `clock_axes_manifest_v3.json`, `clock_axes_native_asm_v3.txt`, `functions/`. Initial13/20-copy manifests retained.

Ball segments:`ball_08/REPORT.md`, `ball_manifest.json`, `ball_native_asm.txt`, `functions/`.

Off-ball:`offball_07/REPORT.md`, `offball_manifest.json`, `offball_native_asm.txt`, `functions/`.

Movement:`movement_06/REPORT.md`, `movement_manifest.json`, `movement_native_asm.txt`, `functions/`.

Pass/cross:`pass_cross_05/REPORT.md`, `pass_cross_manifest_v2.json`, `pass_cross_native_asm_v2.txt`, `functions/`. First manifest/ASM retained.

Block/deflection:`block_04/REPORT.md`, `block_manifest_v2.json`, `block_native_asm_v2.txt`, `functions/`.

Keeper/goal boundary:`keeper_03/REPORT.md`, `keeper_manifest_v2.json`, `keeper_native_asm_v2.txt`, `functions/`.

Shared shot correction:`shared_shot_02/REPORT.md`, `shared_shot_manifest.json`, `shared_shot_native_asm.txt`, `functions/`.

Shot/contact:`shot_contact_01/REPORT.md`, `shot_contact_manifest_v3.json`, `shot_contact_native_asm_v3.txt`, `functions/`. Prior manifest/ASM versions retained.

Frame contract:`frame_contract_20/REPORT.md`, `frame_contract_manifest.json`, `frame_contract_native_asm.txt`, `independent_pe_anchors.json`, `MINIMAL_FRAME_CONTRACT_DESIGN.json`, `functions/`; verification at research root.

Header builders:`header_builders_19/REPORT.md`, `header_builders_manifest.json`, `header_builders_native_asm.txt`, `functions/`; verification at research root.

Air contact:`air_contact_18/REPORT.md`, `air_contact_manifest.json`, `air_contact_native_asm.txt`, `functions/`; verification at research root.

Actor order:`actor_order_17/REPORT.md`, `actor_order_manifest_v2.json`, `actor_order_native_asm_v2.txt`, `functions/`; initial12-copy files preserved; verification at research root.

Loose ball:`loose_ball_16/REPORT.md`, `loose_ball_manifest.json`, `loose_ball_native_asm.txt`, `functions/`; verification at research root.

Slide tackle:`slide_tackle_15/REPORT.md`, `slide_tackle_manifest.json`, `slide_tackle_native_asm.txt`, `functions/`; verification at research root.

Block tackle:`block_tackle_14/REPORT.md`, `block_tackle_manifest_v3.json`, `block_tackle_native_asm_v3.txt`, `functions/`; earlier12/13-copy versions retained.

Self-touch:`self_touch_13/REPORT.md`, `self_touch_manifest.json`, `self_touch_native_asm.txt`, `functions/`, `FIELD_7E4_BOUNDED_SEARCH.txt`, `FIELD_83C_BOUNDED_SEARCH.txt`.

Running miscontrol:`dribble_miscontrol_12/REPORT.md`, `miscontrol_manifest.json`, `miscontrol_native_asm.txt`, `functions/`.

Dribble producer:`dribble_11/REPORT.md`, `dribble_manifest_v2.json`, `dribble_native_asm_v2.txt`, `functions/`; original seven-copy version retained.

On-ball:`onball_01/REPORT.md`, `attribute_enum_conversion.json`, `onball_manifest.json`, `onball_native_asm.txt`, `functions/`. The enum guard failure and corrective diagnosis are recorded in the report; no weakening of the conversion check.

`native_instruction_excerpts.json`contains6earlier narrow ranges with an explicit possible mid-instruction start limitation; later entry-based spans take precedence. `rtti_vtable_candidates.json`is only a candidate inventory: its20-address preview can cross adjacent tables, and PITCH_INTERPOLATORyielded no recovered vtable. Do not use it as a validated runtime traversal map.

`CHECKPOINT.md`and the suggested central-map entries retain task boundaries. Initial Polish prose is preserved as a historical draft; this English document supersedes its status. Central ENGINE_MAP/wznowienieupdates are handled by the lead agent to avoid simultaneous UEFA edits.


## Ordinary cross admission and the acute-angle winger case ? 26 November 2026

**STATIC only**, same original EXE SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d. New reports: [cross_admission_21](../data/research/MATCH_ENGINE_3D_20261123/cross_admission_21/REPORT.md) and [winger_tactics_22](../data/research/MATCH_ENGINE_3D_20261123/winger_tactics_22/REPORT.md). Source/PE verification:21copies/21spans/32explicit anchors and22copies/22spans/37explicit anchors, respectively. Sets overlap; do not sum as unique understood mechanics. No native execution, match sampling, new renderer, game/UEFA/database changes or observed frequency experiment.

The former E54 cross-admission gap is now narrowed: BD69F0 sets E16 from B3DC20/current ball geometry and !P.BBD; BD87B0's ordinary receiver predicate for V>=0x285 requires bearing45..135 or225..315, receiver central-near-end predicate B32380, receiver attacking-goal distance E2C below passer E1C and <=150, distinct cached R70>120 and lateral separation>=120. It appears in three branches, followed by more admission/merit gates. BEAD60 can clear E54 again if the proposed target is less than120 laterally from the passer. **B48B60 is ECX=actor,two XY words/RET8; its bearing is to the target, not body alignment.** Facing is only the zero-vector fallback in B88450. Raw coordinates/thresholds remain native units; no newly proved metre calibration. Ground square passes and alternative cross6A remain separate routes.

Actual FM08 UI bindings now close the instruction link:74C820/74A620 -> TPls(Long Shots),TPcb(Cross Ball),TPcf(Cross From),TPtt(Try Through Balls); AC9820/AC6A60 identify Rarely/Mixed/Often and Byline masks. B3C060 copies the current per-position instruction words into P11A8/11AC. LongShots low-word8000/10000/20000 are Rarely/Mixed/Often; CrossBall40000/80000/100000; CrossFrom200000/400000/800000 are Mixed/Deep/Byline.

BC2A50 uses LongShots bases150/200/250 in a contextual distance/angle-cost threshold; above it, and only if the remaining gates pass, it compresses shot score toward100 with a divisor5..20. Rarely is NOT a shot prohibition. CrossBallOften changes candidate admission/merit but does not guarantee a pass or double probability. For existing cross-like descriptors, Byline with E7==0 can receive-1000 in BCA700 or score1/flag1/return in BE1D80. E7 is current ball<=60 native units from the attacking goal line; being inside the penalty area is not that condition. Mixed removes this particular Byline restriction.

User's specific concern: a winger cuts in from the side, ignores a teammate in front of goal and shoots from an acute angle. Source-backed FIRST COMPARISON: LongShotsRarely, CrossBallOften, CrossFromMixed; leave other settings fixed. It is a proposal, not demonstrated gameplay improvement or proof of the cause of an actual incident. ThroughBallsOften is not established as a square-pass instruction; a precise mentality/creative-freedom slider prescription is still unproved. Actual diagnosis requires one decision's five candidate scores, best receiver/target and selected versus committed action, without resampling RNG. Do not interrupt the ongoing X51 sponsor holiday or install live hooks.

## Reception difficulty and same-tick continuation — slice23, 26 November 2026

**STATIC R5 + exact original PE only.** [first_touch_difficulty_23/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/first_touch_difficulty_23/REPORT.md) closes the BB2A00 scalar difficulty expression and corrects one material R5 artifact in the difficult-reception continuation. Independent verification re-read13 unchanged source copies,13 PE spans and67 explicit instruction anchors against the original EXE SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d. No native execution, FM observation, match replay, injection, game/database/save change or renderer implementation.

BB2A00 is ECX=PLAYER, no explicit stack parameters/RET. It combines First Touch roll1164/effective1098, player speed60, current ball aux5FC6C, cached height5FC68, prior height and facing-versus-incoming direction. The full piecewise integer expression, policy-version boundaries and signed truncations are preserved in the report. It is not a 0..100 probability: signed negative difficulty and a negative final bound are possible; adding a generic probability clamp changes the formula. No direct CA/PA read occurs in this routine, without excluding upstream attribute effects.

AD72F0 takes two stack angle slots/RET8 and returns the relevant signed angle in AX; BB2AA3 explicitly sign-extends AX. The successful B88590 setup path builds a360x360short matrix at019B70C8 implementing min(abs(a-b),360-abs(a-b)) for valid0..359inputs. This is shortest angular separation, not a signed turn. B5EB50 is ECX=BALL,queryTick/RET4; the BB2A00 caller requests absoluteTick-1. For V>=279 and past queries it reads raw recent-ring Z, clamped to currentTick-7; otherwise it reads clamped planned Z, with first planned Z before start. It is not a historical possession reconstruction and retains slice20's overwrite/coherence limits.

**Correction to decompiler-only interpretation:** BB6E20's apparent `unaff_ESI >>24` condition is an initialized local byte at current esp+13. BB7183 clears it; BB7188 calls B323E0, then BB7191..71B4 combines that geometry predicate with runner824/playerBB1 and distinct pointer7E8; BB71B6 sets it. BB71CF acquires actual possession through B7A780 before further continuation. If the later path reaches BB74DC with the flag true, it sets CDC1000 then invokes BF75D0 and BC1180. Earlier Technique/pressure/Creativity shortcuts can also retry without writing CDC1000; preserve their distinct jump target. AD43C0 refreshes pressure lazily then returns BC0, not an independent RNG draw.

Thus failed clean-control admission is not automatically a turnover. Actual acquisition, timed control, heavy touch or a renewed pass/shot decision can follow within the same tick. B5E930 also resets ball sample/bounds/metadata, not just height. A future3D provider must separate intended action, actual possession/contact, timed state and committed outgoing path; a single end-of-tick holder snapshot or acquisition tick7E4 cannot uniquely enumerate every contact. Full BB7BC0 ordinary reception, BDA4E0 arrival/interception risk and exact runtime distributions remain open. This report supersedes only the corresponding unresolved formula/local-flag parts of first_contact_10; prior frozen evidence remains preserved.

## Candidate pass risk and opponent reach — slice24, 26 November 2026

**STATIC only**, original EXE SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d. [pass_risk_arrival_24/REPORT.md](../data/research/MATCH_ENGINE_3D_20261123/pass_risk_arrival_24/REPORT.md) adds a bounded traversal of BDA4E0, with9 unchanged source copies/9 PE spans/40 explicit native anchors independently checked. It narrows the previously open risk/arrival area; it does not close the entire risk formula or actual interceptions. No native execution, live process access or gameplay changes.

BDA4E0 is ECX=passer,3stackwords E/O/mode,RET0C. It scans opponent-team+6B0 with signed-byte count+6DC. BDB874 loads the current opponent and BDB8BA/BC calls B48A10 on that opponent, not the passer. BDD13E/144/151 read opponent Acceleration434/Pace42C and form3*Pace+2*Acceleration+10 within a larger gated reach calculation. BDD3BB/BF calls B29BA0(opponent,0), giving height reach trunc((JumpingEffective1070+2)/4)+20, minus2 when1134==0.

A lazy-built scratch BALL at M5F2B8 is reset by BDD183/B5E880 and constructed at BDD1CB/B61A10; this is prediction, not active-ball commit. Sample inspection starts at scratch.start+1 with extra delay when opponentCE4==0 and CE0 is later than that tick; pointerB+6C+16*delay. The synthetic timing budget uses a counter and max(k,trunc(k*k/2)); it is not physical reaction seconds. BDD4BA skips a sample above opponent height reach; later BDD4EC computes heading-offset sample distance; distance beyond max(D70+30,trunc(15*D70/10)) breaks that opponent's sample loop. Equality and skip/break distinctions are retained. Later orientation/speed/Agility and contextual reach-budget branches remain partial.

**BDA4E0 is not a passive diagnostic API.** Besides scratch/candidate mutation, direct RNG calls occur atBDAA8C/BDAABA/BDB104 andBDDA45. Re-running it to display a3D/UI pass recommendation can alter future match decisions. Observe already-computed evidence under a separately agreed capture contract. Cost accumulation and early returns are not interception percentages. Preserve hypothetical candidate path -> selected action -> active commit -> actual later contact as distinct events. Next bounded work remains full BB7BC0 reception, B6DE00 interception selection and the remaining BDA4E0 reach/cost branches.

## Ordinary first touch and movement on reception (27 November 2026)

**Static R5 and original PE.** Checked five frozen R5 source pairs, 59 existing instruction anchors directly against `fm.exe`, 14 additional `BB57C0` instructions decoded from that PE, and the native action-name inventory. Executable SHA-256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`. Existing evidence is under [first_contact_10](../data/research/MATCH_ENGINE_3D_20261123/first_contact_10/REPORT.md). `BB57C0..BB5CB9` (end exclusive) PE span SHA-256 `0e4640dc68f8384421c5eaa863d4ca3fd99b6ad07256fa6095919f361614aa6f`. Frozen R5 `decompiled/functions/ram_bb57c0.c` SHA-256 `223b2dbb41cc9f81213aa8b6318e3051c6bf071c975396646d7b20db4b3a0306`. The scope is the entry and execution leaves below, with no new runtime sample or renderer.

`BC04DE` calls `BB7BC0` with ECX=player and one stack argument (contact difficulty D, RET4, handled result AL). AL=1 skips the caller's descriptor copy at `BC04F8`. The ordinary entry starts from the existing First Touch roll F0=P+1164. For cached ball auxiliary U=M+5FC6C below 300, it uses F=F0+10-trunc(U/30). From policy V>=0x278 and with F!=0 and D>F0+50 it caps F at max(1,45-trunc(10D/67)). The base F0 is used for the difficulty comparison. A separate local U'=trunc(U*U/200) is used for U<200. On the V>=0x299 path the B8DD50 gate can zero F, and if it passes, a strictly greater trunc(U'/(age+1)) than trunc(F0/2)+40 also zeros F when age=currentAbsoluteTick-activeBALL.start is positive. See `BB7BCB..BB7CEF`. These are internal scores with further gates. Ball auxiliary units remain uncalibrated.

The ordered hold leaves at `BB835B..BB85DC` compute S=AnticipationRoll+CreativityRoll+F-20-trunc((trunc(Z/2)+2)*U/(10*max(1,F))), using current cached Z and U. Where V<0x270 or D<=10, the first matching condition gives the absolute expiry below. Every matched leaf shown here first calls `B7A780(P,BD8+5F-200,1)` and sets CE4=1. In V>=0x289 it updates the movement plan through `B466E0(P,currentX,currentY,facing)`; V=0x287 or 0x288 uses the -1 facing sentinel. The first line is a strict comparison, and later lines are reached only when earlier ones fail.

| Condition | Expiry in absolute engine ticks |
|---|---|
| S > D*D | current + 4 |
| S - D > 100 | current + 5 |
| S - D > 75 | current + 6 |
| S - D > 50 | current + 7 |
| D < 20 or S - D > 25 | current + 8 |

Other paths within the same handler differ. One V>=0x282 route requires nonzero F, nonzero Decisions roll and both `B32370` and `B6B4F0(P,0)` true. It calls acquisition at `BB8338`, then `BEF8C0(P,0,8)` and the action executor at `BB834A` before returning. This route does not wait for the above deadlines. Its follow-up action depends on what execution admits.

The movement-on-reception leaves can call `B7A780`, reset the active ball with `B5E930`, then build a short target around the ball and write action `0xC9` at `BB8944`. Native name `ME_MOVE_WITH_MOMENTUM_ON_RECEIVING_BALL`. The traced target starts from facing plus an interval draw [-20,20), with later adjustments. The shared continuation can reselect the action at `BBB98C` before execution at `BBB993`. If C9 reaches its executor, `BC1427` calls `BB57C0` (ECX=player, RET). Its first gate at `BB57C6` can exit early. The continuing leaf resets the active ball, can adjust the target with effective and rolled First Touch and native RNG, builds the active outgoing ball path at `BB5B31/BB5B3E`, and builds movement toward the target at `BB5B5F`. It sets the actor as the runner (P+BB1/M+824) and clears the former holder (P+BB0/M+804 if present) in `BB5B67..BB5B9F`. It writes a separate timed state with CE4=0 at `BB5BFA/BB5C00`. Acquisition and release can therefore occur within the same call chain.

For 3D capture, retain execution order for acquisition, timed hold or immediate action, release and player movement. A holder read only after execution can miss the acquisition in C9. Full gating of B8DD50, alternative reception exits, quantitative frequencies and body-contact/pose selection remain open. No engine tick-to-seconds or native contact-to-animation mapping was added.



## Timed states after reception and interception reach

**Static R5 and original PE.** P denotes the match player, M its match, and T the absolute match tick at M+5F2FC. In the supplied FM08 image (SHA-256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`), `B28340` takes P in ECX and returns a signed remaining delay in EAX. It returns P+CE0 minus T minus 1 when the deadline exceeds T+1, byte P+CE4 is zero, and either the policy is below 0x292 or P+30 is at or before T. Otherwise it returns zero. Compare the instructions at `B28340..B2837E`. The ordinary touch holds with CE4=1 described above therefore produce zero here for the duration of their 4?8 tick interval. The interval should remain visible in a capture even when this particular reaction gate reports zero.

Two consumers show the practical distinction. At `BAEFBF..BAEFC6`, the off-ball reaction path branches to its return when the helper reports a positive delay. At `B46767..B467A2`, the current selected match player M+5F460 receives the same delay check before the routine can replace the movement/timing state. The new state, if admitted, writes deadline T+argument and CE4=0 at `B467DD/B467E5`, then calls `B7DAF0`. `B46760` takes ECX=P and two stack arguments (duration and movement flags). The low flag bits control the optional target reset and P+3C marker. The code also has a version-dependent possession release on this path, so timing writes by themselves are insufficient to infer the contact or outcome.

The pass-risk simulation uses a different tick origin. At `BDD32B..BDD365`, inside `BDA4E0`, firstTick = candidate BALL.start+1 (M+5F2B8 points to that candidate). Delay is max(0, defender.CE0-firstTick) if CE4=0, otherwise zero. This shifts both the initial sampled trajectory entry and initial reach adjustment, as seen in the continuing R5 loop. This consumer has no P+30 exception in the checked block. The time fields can affect projected interception before a pass is chosen, in addition to their use after actual actions. For 3D, retain CE0 and CE4 separately and distinguish sampled candidate reach from an actual contact or release. Capture action/trajectory transitions to place them on the timeline.

Frozen R5 sources `ram_b28340.c`, `ram_b46760.c`, `ram_baee50.c` and `ram_bda4e0.c` under `FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions`. Direct x86 decode of the listed spans agrees with the conditions above. No runtime sample was collected for this section. Timing of every next-action branch and pose selection remains open.



## Finishing versus Long Shots in ordinary foot shots

**Static FM08, original PE and frozen R5.** `B66BD0` passes raw attribute 0x1D to `B658D0` and stores the effective result in P+10D8. The native attribute-name map ties 0x1D to Long Shots through `D37C4B`. This closes the attribute-name gap for P+10D8 in the original shot-contact report.

In the ordinary foot branch of `B29660`, the input is the shot descriptor's D+14. `BD0270` starts with the planar ball-to-goal reference distance and increases it by four times the positive residual angle, subject to its additional conditional near-post cap. For native policy above 0x261, `B29660` then subtracts 60 if P+CD8 is set or 30 if only P+CD9 is set. The resulting values below 181 use effective Finishing. Values 181?220 blend effective Finishing and Long Shots with truncated Long Shots weight (5*d-900)/2 out of 100. Values 221 and above use effective Long Shots. Compare `B2971B/B2972E/B2973E/B29757/B29769/B29785`. The thresholds are native distance units. Headed shots take effective Heading from P+10B4. The overhead context takes the lower of effective Finishing and Technique, as previously documented. Pass the sampling flag to distinguish the raw context ability from a roll; selector and execution may sample separately.

`B769E0` writes CD9 from the `B6C320` result at `B76C04/B76C0F`, using a score that incorporates nearby opposition, the goalkeeper's depth relative to the ball, player width and (at modern policy versions) facing. On a continuing positive branch it writes CD8 at `B76C53/B76C58` from a separate check using the nonnegative goalkeeper-depth term. Its one-byte mode can transfer CD8 to CD9 and clear CD8 at `B76C89..B76CAD`. These are computed match flags. Consequently the distance feeding foot-shot ability can depend on angle and opponent context even when gross distance to goal stays the same. This finding concerns the quality of an admitted shot. It supplies no frequency for shooting instead of passing from the byline.

Evidence: original PE SHA-256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`, Capstone decode at the addresses above; frozen R5 `ram_b29660.c`, `ram_b66bd0.c`, `ram_b769e0.c`, `ram_bd0270.c`; `CA_PA_CALCULATIONS_20261112/native-attribute-map.json` index 29. No new gameplay sample.



## Receiver proposal and the final shot/pass tie

**Static FM08.** At `BEF871` inside `BEEEB0`, the engine evaluates the current teammate through `BEEAD0`. An accepted result copies the full 19-dword candidate descriptor at `BEF881..BEF88A`. It walks the teammate pointer list, then the function returns true only if the retained descriptor's signed score at +34 is positive (`BEF89A..BEF8AB`). Special alternatives and cross adjustments can occur before this loop. A renderer needs the retained receiver and target alongside the aggregate play-ball score. The list of nearby teammates or the aggregate score alone cannot identify the exact pass evaluated.

`BF75D0` applies the candidate modifiers, including `BC2A50` (native Long Shots frequency), before the ordinary choice. Once execution reaches `BF80E4`, the shot score comes from D+0C and the alternative is the play-ball score. At policy 0x271 or higher, a positive shot wins that local comparison when it ties or exceeds the play-ball score (`BF80EE..BF8107`). Earlier policy uses a strict greater-than test (`BF8117..BF8126`). A selected shot is passed to `BE0320`. If the shot branch does not win and later special branches do not exit, a positive play-ball score reaches `BD5470` at `BF8206`; zero/nonpositive proceeds to the fallback. Earlier dribble/hold/turn and forced routes can bypass this comparison. Even a tied attractive receiver can therefore lose on the modern branch. The paired diagnostic should read the post-modifier scores and the chosen action at the same tick.

Evidence: frozen R5 `ram_beeeb0.c`, `ram_beead0.c`, `ram_bf75d0.c`; original PE SHA-256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d` and direct x86 decode of listed spans. This describes decision priority. No observed bad-angle example, increased pass frequency or changed gameplay.

## Packed-match playback as a source for 3D frames

[PKM and native frame evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md). The local Middlesbrough?Man City PKM has version words `0x0299` in the observed format. `6F8520 ? F45580 ? AF9650 ? AF8E30` restores the packed MATCH and creates its live/scratch balls. `6E9CE0` binds it to the replay controller. `ADBF20` initializes its clocks and `6F2CF0 ? AEF770` executes native match steps. The saved replay supplies an isolated, repeatable input for a native frame capture.

`6E9580` samples ball and visible players at one requested tick and submits each to `FB6C10` from the controller's display records at `+3B0 + slot*58h`. The final display callback is a candidate for observing the completed batch. Samples there are presentation coordinates. Player UID/slot linkage, continuity through seeks, raw vertical scale and capture rate still require runtime validation. The local PKM and original PE were inspected without executing the replay.

### Separate capture and viewer prototype

The prototype reader and perspective viewer now share one JSON record format. The viewer reads both sides and the ball from captured display coordinates, includes captured score and ticks, and supports manual seek and camera movement. PLAYER+F68 is used as a provisional on-screen marker. Roster changes, native sample timing, metric height and the event timeline are still unverified. Synthetic tests and a read-only non-match-screen preflight passed. The next runtime check uses the Middlesbrough–Man City replay. [Files, verification and run command](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#passive-prototype-and-preflight).

### Commentary tied to the captured frame

The viewer can show the native commentary selected by the match controller and jump to its first observed frame. The reader exports its absolute engine tick separately from capture time. On the traced execution branch the shot is committed before `B36310` selects its narrative label. The ordinary foot-shot path uses cached ball height to classify volleys and half-volleys and has alternative labels for orientation, distance and foot. This is confirmed statically and through offline reader/viewer tests. It extends the older finding about absent separate volley action codes by identifying the distinct post-execution commentary family. Native playback verification and a complete physical contact timeline are pending. [Evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#timed-commentary-and-the-shot-label).

### Native-reference mouth and clip identification

The 3D prototype uses a relative Z scale tied to FM08's crossbar/goal threshold and names the sides from validated match objects. Offline tests cover below/on/above the bar at four pitch lengths and bounded UTF-16 parsing. The exact PKM's embedded names independently identify Middlesbrough and Manchester City. Live match-frame and event alignment inspection remains pending. [Evidence and remaining checks](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#goal-mouth-geometry-and-replay-identities).

### Comparing discrete capture with FM's own interpolation

A capture can independently read the positions submitted to native ball/player icons. FM's draw path interpolates previous/current engine display positions before setting those icons. The reference allows comparison of a real moving clip without treating normal native sub-frame movement as a sampling error. Verified statically and with synthetic readback. Open native replay and actual movement/incident checks remain pending. [Evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#independent-check-of-native-2d-drawing-coordinates).

### Real FM data in the testable 3D prototype

The separate perspective viewer plays a real Middlesbrough–Man City capture on its own clock, with real on-pitch XY, elevated ball trajectory, both native tick domains and timestamped selected commentary. V2 supersedes the F68-only lineup filter. Native 2D icon position checks cover the representative players and ball in nearly every frame of the 1,391-frame clip. Viewer control and draw logic were tested with the persisted V2 capture. This standalone clip prototype preserves game simulation. Substitutions, send-offs and skeletal poses remain outside the verified replay interval. [Runtime evidence and playable files](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#runtime-acceptance-of-the-separate-prototype).

### Streaming the native match to a separate view

The experimental companion attaches read-only to the selected running FM08 and supplies the existing 3D viewer at a local URL. The same viewer supports both live output and recorded clips. Leaving the pitch clears the canvas, while the camera controls stay usable. The recorded clip exercised the transport and playback logic. [Run command, evidence and launcher integration point](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#local-companion-connected-to-a-running-fm08).

The live view now reattaches after an FM restart, with the same local page. A real Udinese–Juventus career provided positions and advancing ticks through HTTP. [Live test and lifecycle](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#following-a-new-game-process).


### Live camera alignment and brief interruptions

The horizontal camera now follows FM08's native handedness for both live and recorded data. The native pixel comparison covered 23 ball/player icons and the player confirmed the corrected view. In the reported match, concurrent updates triggered short read refusals on an otherwise available connection. After bounded retries and a short browser frame hold, a 25-second sample delivered 485 valid frames across 485 HTTP requests. The external renderer continues to use markers and native display observations. [Runtime measurement and exact limits](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#short-frame-gaps-and-camera-orientation).


### WebGL replay and external window

WebGL replaces the Canvas drawing path. The same recorded data drives a depth-tested scene, a continuous camera and interpolation across adjacent display ticks. A single headed contact has been mapped to its native tick and a unique candidate from the reported side. Chromium framebuffer and real fixture playback passed; authenticated native motion alongside the WebGL window remains to be observed. The separate launcher build packages the renderer and opens a browser application window. [Coverage and exact evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#webgl-match-viewer).


The package opens an Edge application window from its actual launcher button. The button check verified the read-only endpoint, viewer cleanup and preservation of the same game process. The recorded contact now has a mesh-height check on both participants. The moving in-game check still requires FM on the pitch screen. [Verification](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#launcher-button-and-precise-contact-pose-verification).


The live acceptance probe now correlates advancing native display ticks on the existing HTTP bridge with changes in pixels actually drawn by WebGL. Replay-fed control passed. An active native match is still required for final proof. [Probe coverage](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#live-motion-acceptance-probe).


### Delivered WebGL match test package

The standalone test package opens a separate browser app window from the launcher. The real FM replay stayed on the same native process while the viewer received positions, rendered 23 distinct WebGL framebuffers and showed 22 players. The original V2 replay still demonstrates interpolation and the contact gesture at tick 634. The updated viewer adds 75–250% zoom, goal nets, a yellow main referee and distinct goalkeeper outfits with gloves. Only captures that include role annotations show the corresponding roles. [Native evidence and coverage](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#final-live-acceptance-zoom-and-match-roles).


### Native actor attribution and confirmed short passes

WebGL replay now has a guarded short-pass prototype at two authenticated native contact ticks. The actor ID comes from the engine event and the selected actor must be near the recorded ball, followed by a measured increase in ball speed. The existing header fixture still works. The live bridge exports remapped participant IDs. Live gesture timing and shot gestures remain pending a matched shot capture and an explicit presentation offset for delayed commentary. [Evidence and replay](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#native-event-actor-binding-and-short-pass-animation).


### Buffered real-time contact animation

Contacts R2 uses a bounded display-tick delay to synchronize proven heads, passes and shots with native poses and ball flight. Native shot at28710 and the launcher passed in the moving replay. Existing V2, pauses, seeks, stream changes, camera and match roles passed regression checks. [Evidence and scope](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#buffered-live-contacts-and-native-shot-validation).


### Goalkeeper contacts and camera controls (29 November 2026)

The separate CameraKeepers test package adds native player labels, camera panning with drag or arrow keys, ball following and a return-to-centre control. Manual movement turns off ball following. A recorded Middlesbrough–Man City replay proves the distinction between Gordon's held catch and non-held save. Chromium verified both poses and all 19 on-pitch labels, plus controls and older V2 capture compatibility. Approach, punch and failed-dive coverage still needs live clips. The packaged launcher button and read-only bridge passed with FM outside the pitch screen. [Implementation and evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/REPORT.md#goalkeeper-responses-player-labels-and-camera-panning).


### Offline broadcast and richer attacking poses (29 November 2026)

WebGL now includes a broadcast scoreboard, team crests from an installed logo pack, separate shootout score, scorer list, recent incidents and optional per-player statistics. The replay evidence shows a trip foul at tick 72 and the score changing 1–0 to 2–0 after tick 25479. Separate poses are verified offline for lead dribble 34551, high cross 35737 and general cross 24653. Typed test rows cover ordinary, penalty and own goals, substitutions, cards and valid/invalid statistics. The binding for club UID and scorer history remains to be checked in a fresh FM run. The new release assembly was compiled only. [Evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/WEBGL_BROADCAST_OFFLINE_VERIFICATION.json).


### Blend Swap asset 17987 (29 November 2026)

The linked asset page returned HTTP 403 during review. The public search results did not identify its author, license or downloadable geometry. The documented Blend Swap metadata API requires an account key. Asset review is pending a verified listing or licensed source file. [Asset page](https://blendswap.com/blend/17987) and [catalog API reference](https://blendswap.com/3d-mcp-api/docs).

The current WebGL viewer draws procedural geometry. Loading a Blender asset would require an export such as GLB and renderer support for its meshes and textures. Animated characters would also need compatible skeletons and clips driven by the existing FM match data. No asset import was tested. [Blender glTF export documentation](https://docs.blender.org/manual/en/5.1/addons/import_export/scene_gltf2.html).


### Reusable WebGL asset candidates and package scope (29 November 2026)

Passive source review and GLB metadata checks identified two first-pass assets. Neither GLB has had a visual in-engine test.

| Resource | Verified contents and terms |
| --- | --- |
| [Footballer by Vinish.dev](https://vinish.dev/free-3d-models/athletes) | [GLB](https://vinish-models.pages.dev/athletes/footballer.glb), 722,080 bytes, SHA-256 `ae2b7db5220fab8e8e427e2081d7cbb20fa9e8be004041923bc0602d80766d13`. Parsed one mesh, 17 skin joints and Idle, Walk and Run clips. Separate kit, shorts and socks materials support team recolouring. The file identifies the author and CC BY 4.0. Record the original author and license URL and identify our adaptations when distributing. |
| [Football Soccer Stadium and Club Grounds by 3DAssets.dev](https://3dassets.dev/packs/football-soccer-club-grounds) | [Starter scene GLB](https://cdn.3dassets.dev/assets/19143/v1/model.glb), 274,456 bytes, SHA-256 `0e0c15e1c69372ee4b345d6c5be2a132deec6abb4b698d7c1a8fdf3d126c7b2b`. Parsed 22 meshes and seven materials. Publisher declares CC0 1.0 and AI-assisted generation. Stands, dugouts and flags can be sampled while retaining existing pitch calibration. |
| [soccerGoal by almaPerdida](https://opengameart.org/content/soccergoal) | Publisher lists CC0 and a 145-triangle static goal version with a net. Listing verified. Package metadata and visual behaviour remain to be checked. |
| [Simple soccer football by Smirnoff Alexander](https://poly.pizza/m/57u6P7Sr7K0) | OBJ/glTF with CC BY 3.0 attribution confirmed in the [publisher's credits](https://poly.pizza/l/bZBTgWRa9m/credits). Listing verified. |
| [Animated Men by Quaternius](https://quaternius.com/packs/animatedmen.html) | Four animated CC0 characters, supplied in FBX and Blender for animation and GLB export. Reserve for a lower-detail prototype if needed. |

A first comparison can use one player rig with the three locomotion clips selected by FM movement, then measure frame times with 22 players and the referee. Shots, tackles and goalkeeping remain separately timed actions. The external assets supply only visual meshes and presentation animation. Native positions, ball flight and event timings use the existing match reader contract.

The checked CameraKeepers package has the WebGL runtime and exposes Match view 3D after launching FM. Its EXE and managed assembly match the recorded test hashes. The RC4 X54 QualificationFix package has no viewer assembly component or MatchViewer payload. The later broadcast changes passed offline checks and are outside that tested CameraKeepers package. [CameraKeepers evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/WEBGL_CAMERA_KEEPERS_VERIFICATION.json).


### Football-specific skeletal animation candidates (29 November 2026)

The primary candidate is the public GLB animation library in Andrew Rowlinson's soccerviewer at revision `9758421cbca91d50c5c7e31a0b460e060e88854b`. Downloaded into memory and parsed as glTF 2.0. [Asset notices and provenance](https://github.com/andrewRowlinson/soccerviewer/blob/9758421cbca91d50c5c7e31a0b460e060e88854b/THIRD_PARTY_NOTICES.md).

- [clips.glb](https://raw.githubusercontent.com/andrewRowlinson/soccerviewer/9758421cbca91d50c5c7e31a0b460e060e88854b/match/assets/clips.glb), 2,121,256 bytes, SHA-256 `36ca1f4e140dcc0601ba66e817bf85709c8c6dbd5657ab70435bdfe5f58c614b`. Contains 293 named clips, including 45 ball control, 28 goalkeeper deflection or holding, 15 high pass/throw, 37 pass, 17 shot, six sliding and 40 trapping clips. Confirmed clip names include `pass/walk/000_short`, `highpass/walk/090_long`, `shot/walk/010_short`, `pass/idle/nonbase/000_header_jump_forwards`, `shot/idle/180_bicycle`, `sliding/sprint/000`, `deflect/idle/000_high_holdball` and `deflect/idle/090_high_deflect_far`.
- [tpose_sculpted.glb](https://raw.githubusercontent.com/andrewRowlinson/soccerviewer/9758421cbca91d50c5c7e31a0b460e060e88854b/match/assets/tpose_sculpted.glb), 1,320,336 bytes, SHA-256 `e967b2dd2c596f59d839b1ce7a9540853c64535f679bb542ed5fdeeea45a7ce1`. All 13 skin joint names match the clip file. Joint order differs. Verify bind pose, local axes, and the animation's extra player root channel in a render test. The mesh has a separate kit material. The 17-joint Vinish.dev model still needs retargeting for these clips.
- The file-specific notices identify the GameplayFootball/Google Research Football originals under the Unlicense and soccerviewer modifications under MIT. Retain the notices when incorporating the files. [Upstream engine license](https://github.com/google-research/football/blob/master/third_party/gfootball_engine/LICENSE).
- [Anderson Rohr, Free Mocap Pack 05](https://andersonrohr.gumroad.com/l/mocap_pack5) is an alternative with 21 listed FBX clips at 60 frames per second. It includes three dribbles, a side-foot kick, a power kick, throw-in and three goalkeeper saves. The listing permits personal and commercial projects and restricts standalone redistribution. The file requires Gumroad checkout even at zero price. Only the listing was verified.
- [Player Motion soccer catalogue](https://playermotion.games/collections/soccer-animation-pack) also lists discrete crosses, headers, overhead kicks and saves in FBX/GLB. Its [license](https://playermotion.games/license) restricts redistribution of reusable animation files. Treat this as a supplementary option if a specific gap remains and the planned distribution is permitted.

The initial render test should bind the matching soccerviewer rig first, validate ground height and contact timing on a short pass, shot, header and goalkeeper catch, and then add run, dribble and slide clips. Use the FM player and ball positions and the confirmed match event tick. Where appropriate, strip translation from the imported animation root so it cannot drive a second pitch trajectory. No animation assets were integrated or visually tested in the FM viewer during this source review.


### Offline skeletal contact comparison (29 November 2026)

The local preview uses recorded FM display samples. Run `Start-Preview.cmd` in the preview folder and open `http://127.0.0.1:8745/`. The page offers short pass, header and goalkeeper catch, a frame slider, playback and a jump to the FM contact. All five soccerviewer GLBs, the MIT and asset notices, Three.js r179 with its license, and three upstream source clips are available locally. The asset manifest records the pinned download revision and content hashes. The Vinish.dev player, 3DAssets.dev ground and almaPerdida goal were downloaded as alternatives. The Anderson Rohr pack is behind a Gumroad checkout. [Preview files](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/skeletal-contact-preview/) and [verified Chromium result](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/skeletal-contact-check-1795972354120/RESULT.json).

| Action | FM tick | Authored clip frame | Projected marker separation |
| --- | --- | --- | --- |
| Short pass | 715 | 10 | 0.20 m |
| Jumping header | 634 | 43 | 0.82 m |
| Goalkeeper catch | 35749 | 10 | 0.63 m |

The source `extension,football` markers are taken from the pinned Google Research Football animation files. Their timestamps match the exported GLB timeline at 100 source frames per second. The preview uses the authored vertical root motion, keeps the positions of the actor and ball from the capture and compares the two contact locations. The gaps are measured in the provisional presentation scale. They are neither native physical distances nor a pass criterion for visual contact. Chromium verified the correct event and clip times, unaltered mapped ball positions, different frames after seeking and playback through the recorded catch window. This is a standalone preview. Visual contact calibration remains pending.


### Direct-download CMU kick captures (29 November 2026)

Six Carnegie Mellon Graphics Lab soccer kicks were fetched as BVH from the pinned Shriinivas CMU BVH mirror without an account or checkout. These are trials 10_01, 10_02, 10_03, 10_05, 10_06 and 11_01 at 120 Hz. Header frame counts and local file SHA-256 were verified. Carnegie Mellon permits inclusion in products and prohibits direct resale of the motion data, even in a converted format. Credit the CMU Graphics Lab Motion Capture Database and NSF EIA-0196217. Retargeting and contact calibration on the 13-joint player rig are pending. This batch covers kicks. The previously reviewed soccerviewer set supplies headers and goalkeeper actions. [CMU terms](https://mocap.cs.cmu.edu/) and [download manifest](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/skeletal-contact-preview/assets/alternatives/cmu-soccer-kicks/SOURCES.json).


### CMU kick retarget and contact preview (29 November 2026)

The standalone WebGL preview now offers six CMU kick selections. It evaluates the BVH bone hierarchy in the declared rotation order and maps the poses to all 13 bones of the existing skinned player. Horizontal player and ball motion come from FM. The prototype uses source pelvis elevation, estimated swing phase and a short, bounded two-segment kicking-leg correction near contact. The correction preserves both segment lengths and leaves the support leg on its source pose. Its limit in this calibration is 0.60 m, tapering to zero within 0.16 seconds of contact.

The validation case is the captured Middlesbrough-Man City low drive (actor 1195576728). The native event is at 25477. The ball holds its ground position through display tick 25478 and departs on 25479. The preview aligns the estimated BVH impact to 25478. Chromium verified all nine scenarios, 13 tracks per case, original ball coordinates, distinct seeked frames and repeatable contact poses. The six adjusted boot markers reach 7.94-11.80 cm from the centre of a ball with an 11 cm render radius. This is one calibrated replay case. Live integration and other strike geometries require their own verification. [Launch instructions](#offline-skeletal-contact-comparison-29-november-2026) and [Chromium results](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/cmu-contact-check-1795974078540/VERIFIED.json).


### Live match test after the transfer repair (29 November 2026)

The current read-only bridge on port8746 targets FM15312 under TransferGuard. Its first HTTP sample correctly waits because the active game screen is outside the match pitch. The live whole-match viewer and the independent CMU skeletal contact preview are open. The CMU retarget is still local to the skeletal preview. [Session address and bridge PID](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/LIVE_TEST_TRANSFERGUARD_15312.json).


### Live Juventus match after TransferGuard (29 November 2026)

FM15312 publishes Juventus versus Juventus U-23. The bridge returned 20 live samples, 19 distinct requested display ticks (537-557), 22 on-pitch actors, two goalkeepers and a referee. Chromium rendered the live pitch with the correct team labels and score and emitted no runtime exceptions in this short interval. A screenshot was inspected. These observations confirm the current whole-match WebGL connection. The retargeted CMU clips remain in the separate skeletal contact preview. [Runtime session and proof](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/LIVE_TEST_TRANSFERGUARD_15312.json).


### Skeletal models integrated into the whole-match viewer (29 November 2026)

The default whole-match renderer now loads the local 13-bone skinned model and animation library. Each player and the referee owns a cloned skeleton. Kit materials retain separate team and goalkeeper colours. The camera, field geometry, nets, labels, score, incidents, player statistics, pan and zoom keep their existing contracts. The camera's custom projection is reproduced in a Three.js Camera. Actor yaw rotates about pitch Z after converting the source model from Y-up.

FM coordinates continue to drive players and ball. Locomotion is sampled from match ticks, contact actions use the existing actor-bound detector, CMU clips provide shot poses, and authored soccerviewer clips supply passes, headers and keeper catches. The bounded leg registration is reused near shot contact. The skinned player scale uses ten scene units per native pitch unit and an 11 cm ball radius. Local resources are served through an explicit loopback allow-list and included in MatchViewer build output with license notices.

On paused FM15312, Chromium rendered 22 skinned players and a referee. Six genuine recorded actions also passed actor/clip selection, nonconstant bone poses and repeatable seek. Camera projection, finite drag values and the static-resource rejection were checked. Release build passed without warnings. The source resource hashes match the copied TransferGuard MatchViewer files. Moving live confirmation, transition blending and contact calibration across additional geometries remain pending.

Calibration correction supersedes the earlier interpretation of sample25478 as a display tick. That value was absolute_tick. Its requested_display_tick is25477, matching the recorded shot event. The next sample's display tick25478 carries the departing ball. cmu-shot.json now uses requested_display_tick throughout. The earlier raw recordings and verification reports remain preserved. [Full integration manifest and evidence](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/SKELETAL_LIVE_INTEGRATION_20261129.json).


### Touchline continuity and mouse camera controls (29 November 2026)

A live read around EVENT_RESTART_THROW_IN / EVENT_TAKE_THROW_IN produced 100 successful samples with a maximum read time of60ms. It contained a47-display-tick jump during stopped play. The buffer previously treated a forward gap above8ticks as a new match. It now discards only the interpolation segment, preserving the stream and incident history. Backward seeks, stream changes and team changes still reset. A transient unpublished or changing native frame retains the last valid picture. Large gaps are not filled with invented match positions. Fractional animation ticks drive the gait on interpolated frames. Existing offline native replay regressions passed.

Follow-ball is enabled by default. Its easing continues toward the bounded target after the last received frame, so pauses do not leave the camera halfway to the ball. Wheel zoom and right/middle-button orbit preserve follow. Left-button pan retains the existing manual-mode behaviour. Context menu and middle-button scrolling are suppressed on the pitch. Camera angles and zoom remain bounded by their existing controls.

Trusted Chromium mouse input verified100-to110percent wheel zoom, yaw and pitch changes from both right and middle drags, active tracking throughout, and no page scrolling. Controlled47-tick transitions and an unpublished-step interval retained the visible field and resumed tracking. The actual user's window was reloaded at225percent zoom with angles preserved,22players visible and tracking enabled. The next real throw-in still needs user observation for any remaining stutter. [Evidence and resource hashes](../data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29/CAMERA_CONTINUITY_20261129.json).


### Viewer colours, hand-held ball, original commentary and performance (29 November 2026)

[Current implementation, evidence and remaining checks](WEBGL_VIEWER_CONTINUATION_20261129.md). The user confirmed improved match performance. Native cmtx text was recovered passively, separately from contact timestamps. Controlled browser checks passed hand-ball positions, event banners and language policy. User approved marker-derived shirt colour with neutral shorts. Four-sample bounded height smoothing preserves native sample endpoints and refuses contacts/bounces. Match visual acceptance is pending because the user is continuing the career. New dependency guidance has compiled but requires packaging and checks; windowed/borderless-only access and in-game button analysis are added to the active scope.


29 November 2026 session close: dependency/window-mode/fault-isolation checks and ViewerSafe package preparation are recorded in WEBGL_VIEWER_CONTINUATION_20261129.md. Overlay approved, not implemented. Whole-launcher status in LAUNCHER_STATUS_20261129.md. No additional native-engine claim is introduced by this handoff.


## 3D surroundings, assistant visuals and goal-net containment - 4 December 2026

User requested two assistant referees, surroundings and a fix for balls passing behind the net. Implemented in shared match_webgl.js and both geometry/skeletal consumers; staged viewer uses the current ColdStart viewer as its base. Existing canonical source-only locomotion changes were preserved separately, not silently inserted into the active package. Source/stage before-images and hashes: FM08-Database-Workbench/runs/viewer-surroundings-20261204-a/CHANGES.json. Current immutable ColdStart package remains unchanged (68 files reverified; legitimate user settings excluded). No native module/helper/game/database/save change.

Net depth changes from 20 to 35 native display XY units; mouth +/-40 and bar 27 remain calibrated as before. Real retained WEBGL_NATIVE_SHOT_1254_532388973.json has a confirmed goal with ball Y=-30, beyond the previous rear net Y=-20. New presentation containment requires an observed consecutive mouth crossing below the bar, constrains only the rendered ball, clears on rewind/discontinuity/return to pitch or blank screen, and leaves native samples unchanged. This is a visual constraint, not new FM physics or a goal adjudicator. Loading a single already-behind-net sample without an observed crossing deliberately does not fabricate collision history.

Two assistants have reserved negative visual IDs and checkered flags, stand outside opposite touchlines, and follow a half-pitch ball/defensive-line guide. Their position/animation is PRESENTATION, not a validated native assistant-slot read or a real offside decision. Main referee remains native. Added runoff grass, surrounding walkway, technical-area outlines, benches and corner flags in the cached single pitch mesh. Two extra skeletons plus flag meshes; no additional process-memory reads. Flag geometry/materials are released with their actor and rebuilt on pitch-length change. Camera-only rendering retains pose-cache behavior.

Validation: existing offline replay regression PASS (1391 real frames and contact/keeper/broadcast checks); separate CHECKS.json PASS for eight pitch-length/end combinations with wide/high misses, teleport/rewind, input immutability, both officials, bounds and finite geometry. Real goal capture:42 frames/26 contained observations, samples unmodified. Actual headless Chromium/Three WebGL2 rendered 22 players+native-style main referee+2 visual assistants with zero page/WebGL errors, 130 draw calls, 954112 triangles; screenshot VIEWER.png inspected. This is functional rendering evidence, not an FPS comparison or live-goal acceptance.

Opened the staged read-only companion PID11644 against the user's existing windowed FM9548, then opened its Edge app window; old 3D app window was normally closed to avoid duplicate polling. Initial LIVE_INITIAL.json says waiting/Active match or pitch view unavailable: new feature live-match acceptance is still pending. User should open Boisko/2D and resume a match/replay. Existing launcher button still points to immutable old package; this private updated viewer runs from the above run's MatchViewer directory until separately packaged. No FM/launcher restart performed, no game-memory writes, engine calls or hooks changed. Round-count goal remains complete; no new goal or release/main merge.



## 3D R2: seated reserves and distance-driven gait - 4 December 2026

User requested bench figures without names and more natural movement/speed-dependent running/slides. New standalone viewer: FM08-Database-Workbench/runs/viewer-bench-gait-20261204-a/MatchViewer, derived from prior surroundings viewer; immutable ColdStart launcher package/native/helper/game/database/saves unchanged. Shared source match_webgl.js/match_skeletal.js/replay_3d.html updated with scoped before-images and final CHANGES.json. No release/main merge/new goal.

Bench figures use ONLY verified unused-reserve lineup state8, never all non-on-pitch states (3/5 remain unmapped here). Source frame data/identities/labels unchanged. Static seated low-detail figures share team colours, no names/labels/extra skeletons; one cached geometry draw for all benches, rebuilt only on dimensions/counts/colours and disposed on rebuild. Base benches now12 seats with extra rows when needed; low backs/open frames make seated figures visible. Substitution state8->1 removes the bench figure; unknown off-pitch states are excluded. This is placement of reserve visuals, not native seating coordinates or a model of dismissed/substituted players.

Root cause of skating: old gait advanced at tick/30 regardless displacement. Library movement clips also represent a single alternating step (0.24s) with unequal endpoint knee poses. New walking/running clips add a reflected left/right step, closed quaternion seams and continuous distance-driven gait phase using root XY stride from the asset and existing10native-units/model-unit scale. Smoothed speed mixes idle/walk/run with shortest-angle facing smoothing. Clock-based special poses use existing320match-ticks/minute; do not claim new SI calibration. Native action900 drives non-looping slide idle/walk/sprint clips, lowered root height and short recovery blending; it is a visual action signal, not proof of executed contact/success/foul or recovered native bones. Existing pass/header/cross/GK/contact/held-ball and net guards retained. Full planted-foot IK/turn/acceleration motion library is not implemented.

CHECKS.json PASS: prior eight geometry/net cases and real42-frame goal capture retained; real1391-frame offline contact/keeper/broadcast regression also PASS. New checks cover reserve exclusion, substitution count, no labels, stable cache on camera moves, finite meshes, gait pause/rewind/teleport, differing slow/fast mix, full mirrored-cycle zero quaternion endpoint seams, slide progression with actual lowered skeletal neck and recovery. Headless WebGL2 page/errors PASS;131draws vs130before (bench=one draw),956064triangles. VIEWER.png inspected; not a claim of unchanged FPS or perfect foot planting.

Opened viewer13452 attached read-only to existingFM9548; R2 Edge window592902 (PID17840) authenticated to its new port6506 via UI Automation. Actual native live frame recorded LIVE_FRAME.json, unused reserves5home/10away. Prior old viewer window854448 normally closed and owned previous standalone bridge11644 stopped after exact path/PID validation, preventing duplicate polling; FM/launcher untouched. Live R2 window/title and current match visible; movement quality still awaits user confirmation. Current launcher button remains the immutable old viewer; use openR2window for this trial. Prior surroundings companion11644 is no longer running, so its URL is obsolete. Do not silently restore/rewrite accepted launcher manifests to distribute these viewer edits.



## 3D R3 and Git source backup in progress - 4 December 2026

User requested visible bench facing, warming substitutes, medical team, and actual animation capture/review. Current R3 standalone viewer is under FM08-Database-Workbench/runs/viewer-sideline-20261204-a/MatchViewer, PID5928 against existingFM9548. Edge window1903200/PID17840 title FM08 3D R3 authenticated to port12222; R2 window592902 normally closed and previous owned companion13452 stopped after exact path validation. Old launcher package/button remains unchanged. No native engine writes/calls or FM restart.

Actual R2 capture: live-baseline samples.json plus separate viewer/fm AVI and80sampled packets/243native-tick span26712..26955,16PNG snapshots. Visible-screen recording can include window overlap; real sample elapsed timestamps are retained (AVI8fps is an encoding rate, not a measured capture FPS). Motion analysis has1445moving-actor observations; native facing vs travel median difference60.66degrees. This supports separating forward gait heading from retained native facing; it does not prove all players should always face travel or ball. Current presentation aligns off-ball run with measured displacement, idle with ball, and uses bounded neck/upper-body look toward ball. Holders/GK/contacts retain their contextual direction. Existing distance-driven gait and special-action paths retained; no full foot-plant IK claimed.

Flags now attach to weighted right-hand skin centroid via right_elbow bone, update after posed world matrices, rotate with movement heading and tilt at low hand heights to keep tip above ground. Assistants use travel heading when running and bounded neck look into play, avoiding sideways forward-run animation. No native offside flag signal is invented.

Unused state8 reserves are divided between up to3per-side visual warmups and remaining seated figures; no duplicate identity and no admission of unknown off-pitch states. Warmup paths are deterministic outside the touchline and driven by native animation ticks (pause/rewind stable); low-poly merged dynamic mesh adds one draw without six extra skeletons. Medical staff2, empty stretcher and first-aid bag are cached pitch geometry. Warming and medical placement are PRESENTATION ONLY; no validated native warmup instruction, staff position or injury dispatch exists. Bench geometry already faced inward +X; added noses/eyes and individual backs to make front/back readable rather than flip a correct direction.

CHECKS.json PASS for prior geometry/net/real-goal fixture, gait/slide/cycle/hold cases plus reserve conservation/substitution, camera-cache retention, deterministic warmup bounds, actual posed player-root forward matching synthetic+X travel, hand==flag grip and nonnegative tip, medical counts and no labels; zero page/WebGL errors.132draws/956466triangles. Headless VIEWER.png inspected. Live R3 frames are available, but visual naturalness acceptance remains pending; do not call this fully natural animation or a completed release. Browser REA scenario request was rejected for mismatched schema before execution; actual capture used existing local read-only HTTP plus Windows screen capture, no REA success claim.

Git backup explicitly authorized by user: new launcher branch backup/2026-12-04-uefa-3d-workbench and database-tools branch backup/2026-12-04-source-checkpoint created, commits/push still pending at this checkpoint. Include source/docs/tests and selected ignored/outside-Git viewer/Workbench/acceptedColdStart source in a dated source snapshot; exclude game executables, databases, saves, raw video/browser profiles and build outputs. Do not equate root native source with accepted ColdStart variant.

Fresh independent reference clone reference/OpenFM2007_20261204 downloaded from https://github.com/paokkerkir/OpenFM2007.git, HEAD12485a13e56f84581673240e1706921603855fa7 (upstream commit23November2026), shallow default-master snapshot obtained4December. Both earlier reference copies remain untouched, including older copy's pre-existing staged deletions. No upstream code merged into our runtime.

