# England work permits in FM08

Status: **STATIC investigation only**, 18 November 2026. No game, database or launcher changes; no live-process observation. This is an explanation of the inspected executable, not current UK immigration advice.

Executable SHA256: `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`. Addresses below are virtual addresses for its preferred base `0x00400000`.

## Main result

FM08 has an actual permit state machine, separate from both the nationality test and the scout's prediction. England installs four rules into that machinery. It is not safe to replace only the displayed "Needs work permit" flag: the transfer decision, application date, appeal and match eligibility use other paths as well.

The England setup is identified by native RTTI, rather than inferred from neighbouring country functions:

- Type descriptor `0x018F9B04`: `.?AVENG_TRANSFER_RULES@@`.
- Complete-object locator `0x0175DCE4`, virtual table `0x0165CEF4`.
- Constructor `0x00F071D0` installs that vtable after the common transfer-rules constructor.
- Its first virtual method is the setup at **`0x00F030A0`**. The relevant rule additions are at `0x00F033DD`, `0x00F033F1`, `0x00F03402`, `0x00F03413`.

The existing frozen export does not include the full body of this setup function. A focused read of the original PE recovers its actual instructions without modifying the frozen export or running new whole-program analysis.

## The four England records

`D55430` allocates a 12-byte rule and appends it to the transfer-rules object. Its actual x86 ABI is `thiscall`, `ECX=rules`, five stack arguments, `ret 0x14`. Fields are phase byte `+0`, date-mode byte `+1`, predicate byte `+2`, signed threshold DWORD `+4`, flag byte `+8`. The unused/padding bytes are not assigned a meaning.

| Phase identifier | Date mode | Predicate | Threshold | Flag |
|---|---:|---:|---:|---:|
| 3 | 3 | 0 | 70 | 0 |
| 1 | 3 | 2 | 160 | 0 |
| 2 | 2 | 3 | 70 | 0 |
| 0 | 2 | 3 | 70 | 1 |

These are **internal phase identifiers**, not a claim that the numbers equal UI stages. The state-machine linkage below is established, but the exact initial/automatic-retry/user-appeal labels still need a final narrow trace before exposing them as a user-facing explanation.

### Predicate 0: recent national appearances

`D58470` obtains the player-side object through virtual offset `+0x2A4` and calls `CB5B10`. The latter:

1. Resolves a nation object and its match counter at `+0x24C`.
2. Advances a 16-bit appearance mask at player-side `+0x20` by the difference from its stored counter at `+0x22`; a difference of 16 or more clears the mask.
3. Counts all 16 bits and converts `100 * bit_count / 16` to an integer. The actual PE constant at `0x01579AB0` is exactly `0.0625`.

The England threshold is 70. Because the denominator is 16, **at least 12 set bits** are needed: 11/16 is 68.75%, 12/16 is 75%. This is not evidence of a rolling two-calendar-year window. Which native fixtures set the mask, and injury-related exclusions, were not closed in this bounded investigation.

### Predicate 3: ratio stored in the native WORK_PERMIT record

**Correction from the domestic-transfer follow-up below:** the first version of this report called the result of `799450` a national-statistics record. Tracing its allocator and register proves that it is a **WORK_PERMIT record**, indexed by person. The old interpretation is superseded; no fixture/caps meaning is assigned to its counters until their writers are closed.

`D58470` resolves this record via `799450` and, when its team-side flag requires it, checks compatible nations through `8DC8C0`. That helper treats England, Scotland, Wales and Northern Ireland as a compatible group, using nation UIDs `765`, `785`, `793`, `801`.

`8DC970` calculates `100 * A / (A+B)` from unsigned words at record `+4` and `+6`. If both are zero it returns 100. England uses threshold70. This is a distinct denominator from the 16-bit predicate above. **The exact counter semantics remain unresolved.** They must not be labelled lifetime caps, matches for a national team, successful applications or the last two years on present evidence.

### Predicate 2: ability threshold

`D58470` gets the player-side object through virtual `+0x2A4`, calls its virtual `+4` with argument `1`, and requires the returned signed short to be at least160. The later narrow RTTI/instruction trace resolves the previously unknown getter: PERSON virtual-base table `15AB12C +2A4 -> CBAD10 -> CBAD20` returns the actual PLAYER. Its `+4` entry is `CAE910`: argument0 reads stored PA at PLAYER+16; **argument1 calls `CBBE80` instead**.

`CBBE80` derives an ability estimate from age, current CA, player reputation and club context, with age-dependent branches and a200 cap. Thus England's160 test uses the **computed estimate**, not simply the player's stored PA. The earlier unresolved CA/PA label is superseded by this distinction; it is still not a runtime-observed appeal test.

Other predicate kinds exist in the common evaluator, including value, current-ability-like and division-context branches. They are not installed by the four inspected England records and are outside this report's scope.

## Who needs an application

`D57BC0` is a separate requirement predicate (`thiscall`, two stack arguments, `ret 8`). It requires a non-null nation through transfer rules `+0x34 -> +0x0C` and a nonzero rule count at `+0x44`.

It then branches on nation byte `+0xF5`, invokes `C8E4C0` for one mode, otherwise checks `C8DF00` and `C8DCA0`. Those paths inspect the player's primary and additional nationality records and free-movement/nation compatibility. Thus a second nationality can matter; there is no justification for testing only the nationality name shown at the top of a profile.

The exact full exemption set was not enumerated. `C8DCA0` includes dated and country-specific exceptions outside England, so globally forcing its return value would affect other registration rules. The presence of a historical UK exemption must not be assumed to match modern Brexit/GBE rules.

**No FIFA-ranking cutoff was established in the inspected decision path.** The constants 70 in England's four records are thresholds for the predicates described above, not demonstrated FIFA-rank thresholds.

## Applications, appeals, renewals and match eligibility

| Address | Established role |
|---|---|
| `8E1250` | Person/team preflight calling the permit requirement predicate after resolving the destination's transfer rules. |
| `8E6920` | Initializes permit-related flags on a pending contract/offer record. Presence of phase0/3/1 rules sets flags `0x08`, `0x10`, `0x20` at record `+0x2B`. This record is distinct from the16-byte WORK_PERMIT registry entry. |
| `8EAD90` -> `8E12B0` -> `D5A030` | Starts a dated application/event and emits its awaiting-permit news. It can force a phase and falls back to phase3 when selecting a date rule. |
| `D5A030` | Selects a rule by phase (`D583D0`), constructs its decision date and copies the rule's 12 bytes into the dated event. Date modes include offsets14/30, current date, or the random helper called with bounds1 and7; England uses modes2 and3. Random endpoint semantics and working-day handling still need separate confirmation. |
| `9021C0` | Consumes the pending record, selects phase0/3/1 from those flags and calls `D58470`. A failed phase0 can queue phase3; successful evaluation sets flag `0x04`. |
| `8E50A0` | Renewal/preflight path tries predicates for phases2,3,1. If all fail, it can issue permit-decision news; it is not merely a transfer-screen cosmetic check. |
| `697A50` | Populates `WORK_PERMIT_DECISION_NEWS`, including decision and contextual flags. |
| `6A1D90` | Adds actual Appeal/Don't Appeal buttons for qualifying negative decision-news states. |
| `D5ADC0` | Transfer evaluation includes the permit check and distinguishes it from other transfer restrictions. |
| `CC11E0` | Displays `Needs work permit` for status bit `0x1000`. `4504A0` provides the corresponding unavailable-for-match explanation. |

The state machine therefore supports applications, negative decisions and appeals. Static strings also distinguish renewal denial, feeder-club/loan options, youth-contract denial and conditional permits. **The exact boolean mapping and all exceptions in those news branches were not fully closed**. Their presence is not a guarantee that every denied player can always join and be loaned out.

## The scout report is a prediction

`CF0F80` reads report bytes `+0xCC` (permit required), `+0xCD` (expected initial success), `+0xCE` (expected appeal success), and report knowledge level `+0x10`. It has separate messages for insufficient detail, likely denial, likely initial acceptance and a chance on appeal. `CEDA60` also changes transfer recommendations when both success predictions are absent.

These are report fields. Changing them would change a prediction without establishing a successful application. A future feature should either explain the true evaluator or make clear that it is showing an estimate.

## Safe future modification seam

The narrowest first experiment would be a **fresh-process, England-specific rule-record adjustment**, identified by the verified rules vtable and destination nation, preserving the normal event/date/appeal process. `D55430`'s records expose the thresholds separately from the general requirement predicate.

A replacement evaluator is also possible in principle, but must cover the transfer decision, renewal, scout prediction and playing eligibility consistently. A blanket `D58470=true` or removal of bit `0x1000` would hide failures and change unrelated nations. A contemporary GBE system is a new rules implementation, not a value tweak to the existing percentages.

No option, patch or launcher switch was implemented or approved by this research task. No save migration requirement has been tested.

## Follow-up: automatic permission on a domestic English purchase

User request: a player bought from an English club by another English club should receive permission without repeating the ability/appearance conditions. **Technically feasible; design only, no patch implemented.** The safest route is a scoped decision override followed by the ordinary native grant path, rather than disabling the requirement predicate.

### There is a real, separate permit record

Raw instructions establish these relationships:

| Object / address | Finding |
|---|---|
| TRANSFER_MANAGER `01923EA8` | Permit-array member `+480`, also referenced directly at global `01924328`. |
| PERSON `+18` / `+1C &4` | The registry uses the person index as key; bit4 marks a potentially present entry. `8E6A60` requires both the bit and a matching indexed record. The bit alone is not a permit. |
| WORK_PERMIT,16bytes | Person index `+0`, counters `+4/+6` (semantics unresolved), start/reference year `+8`, nation pointer `+C`. |
| `8E69F0` | Inserts the record in the manager's array and marks PERSON+1C bit4. Its decompiled signature is incomplete; raw argument/register ABI must be finalized before calling it directly. |
| `8F0790` | `thiscall ECX=TRANSFER_MANAGER`, stack `(PERSON, TEAM)`, **ret8**. On a completed contract/transfer path, creates or updates the permit, refreshes nation/year when incompatible, and resets the two counters. It is called from `8F4170` and `8F98D0`. |
| `8ECBE0` | Actual PLAYER vfunc+12C, `thiscall(PLAYER,nation)`, **ret4**. Checks nationality/additional-nationality alternatives, then the person flag and actual registry lookup. Presence of the registry record can satisfy the native permission check. |
| `A72390`, `DB4E90` | Combine permission and requirement checks when constructing the `0x1000` status and match eligibility reason. Merely hiding the label does not implement a grant. |

The existing registry is per person with a nation context, rather than a separate permit owned by each club. `8DC8C0` treats the four UK associations as a compatible context. Nevertheless a new contract has its own decision flags and can trigger a fresh application. **An old permit's presence is not proof that every English-to-English transaction bypasses every check in the unmodified game.**

### Why `requirement=false` is the wrong permanent shortcut

`8F0790` calls `8E1250`. If the result is false, it removes the existing permit record from the native array, then clears PERSON+1C bit4 (`8F0867..8F0898`). This can be legitimate for an exempt player, but it means that globally treating an eligible domestic purchase as "does not require a permit" is not the same as granting one.

Prefer leaving `D57BC0/8E1250` intact and approving the exact eligible transaction in **`D58470`**. Its normal consumer at `9021C0` sets pending-record `+2B` bit`0x04` on success and proceeds through ordinary finalization. England's phase0 date mode is the current-date branch, so this could avoid the later failed-application/appeal phases. Whether an application news item is still displayed needs a runtime test. Suppressing all notification/delay would be a separate, explicitly scoped state-machine change.

Only create/refresh a real permit after the transfer actually completes. Do not publish a global permission when an offer is merely made: the deal may fail or be withdrawn. The normal finalizer `8F0790` is the preferred commit point; calling the low-level insertion routine early is unnecessary and risks an orphan grant.

### Contractual source must be distinguished from the current loan club

The destination passed to `D57BC0`, `8E1250` and `D58470` is a TEAM. `C7C7B0` converts a club TEAM through its CLUB's nation accessor; `8DA440` resolves the relevant transfer rules from the nation's league context or fallback.

For source ownership, the inspected ACTUAL_PLAYER PERSON virtual-base table gives:

- `+108 -> CBA770 -> C88490`: current TEAM. This **cannot by itself establish contractual ownership**.
- `+188 -> CBA960 -> C82640`: contract-related CLUB through `C82430`.
- `+18C -> CBA970 -> C82670`: corresponding TEAM, with context/fallback logic.

`C82430` iterates contracts, checks their kinds and flags and can use current-team-dependent alternatives. Its one-candidate fallback **mutates bit0 of contract+3C**. Therefore it must not be called casually as a supposedly read-only owner proof.

Native RTTI and vtable bytes distinguish **FULL_CONTRACT vtable `012A7F74`, kind0** from **LOAN_CONTRACT vtable `0154CF9C`, kind1** (`kind` is vfunc+28). A future predicate should read and validate the unique active FULL_CONTRACT and its owner CLUB at `+8`; reject missing/ambiguous ownership and future/expired contracts, rather than substituting the current TEAM or a loan contract. Contract date/type validation must reuse the verified contract reader, with an explicit active-employment check.

Crucially, capture the **old contractual owner before native finalization changes it**. Testing owner==destination after signing would accidentally admit foreign arrivals and same-club renewals. The eligible pending transaction needs a permanent new contract, an actual different source owner, and the same destination identity used for its decision. A foreign-owned player currently loaned to an English club is not automatically an English-origin purchase.

### England's geographical nation versus the English league system

Two different project rules are possible:

1. Strict CLUB nation765 on both sides.
2. Both clubs governed by **ENG_TRANSFER_RULES** (verified vtable `0165CEF4`), even if a Welsh club's territorial/sporting nation differs.

These rules are not equivalent for Welsh clubs in English leagues. `C7C880/C5EEF0` already contains contextual effective-country handling, so changing a club's database nationality is not needed or justified. The recommended implementation seam can support either policy. **No choice has been silently applied**, and the exact source/destination transfer-rules resolver still needs a controlled Cardiff/Swansea-style case before inclusion is claimed.

### Proposed narrowly scoped policy

`eligible = feature enabled AND verified English destination context AND verified English source context AND unique active source FULL_CONTRACT AND permanent club-to-club transaction AND source != destination`.

For an eligible transaction, approve the relevant decision while preserving the native requirement, finalization, registration and eligibility paths. Reuse the same eligibility decision in the scout prediction and AI preflight, so a guaranteed domestic grant is not simultaneously described as likely to fail. Refuse unresolved types/identities; do not alter Scotland/Wales/Northern Ireland globally, nationality, ability values, counts or other immigration rules.

The user request is unconditional with respect to the player's prior ability/appearance tests. Requiring a previous successful permit would be an additional policy restriction and must not be inserted silently. Likewise loans, free agents, same-club renewals and pre-contract deals need an explicit scope rather than accidental inclusion by a broad "currently in England" test.

### Required verification before implementation is considered complete

Use separate controlled career copies: English permanent owner -> English buyer, foreign owner/English loan borrower -> English buyer, English owner/foreign loan borrower -> English buyer, ordinary foreign arrival, same-club extension, failed/withdrawn deal, and a Welsh-in-English-league club. Compare offer/preflight, initial decision, actual registry entry, match availability and save/reload. Verify no grant on a cancelled deal and no repeated grant on a reprocessed event. No such runtime tests have been performed by this investigation.

Native grant persistence is the intended mechanism. Its save/reload and pending-transaction behavior still require validation; the existence of the native array alone is not a persistence PASS. No custom save section or permanent `.uefa` dependency is proposed for this unrelated feature.

Follow-up evidence: `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/domestic-transfer-20261118-202823037123/EVIDENCE.json`, focused raw instructions and source hashes. The earlier first-run evidence is retained; the counter interpretation and raw-PA hypothesis are superseded as described above.

## Remaining bounded questions

1. The `+4(1)` getter is now bound to the computed estimate `CBBE80`; full numerical reproduction of that estimate is outside the domestic-transfer request.
2. Close phase0/3/1 against the actual initial/retry/appeal actions, including the user button callback.
3. Identify which matches populate the16-bit mask; separately establish writers/semantics of WORK_PERMIT counters+4/+6. Check injury exemptions and the relevant time window without treating those systems as identical.
4. Read the exact exemption population and meaning of country byte `+0xF5` without changing global nationality handling.
5. Confirm feeder/youth/conditional cases and whether permits are rechecked on contract extension in each transfer path.
6. Run an owned test career with one exempt player, one percentage-qualified player, one ability-only candidate and one failed application before claiming runtime correctness.

## Evidence and reference boundary

Focused raw instructions, native RTTI and source hashes: `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/static-20261118-201400058422/EVIDENCE.json`; `ACTIVE_EVIDENCE.txt` points to that run. Frozen source: `FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions`, files listed with hashes in the evidence JSON. None were edited.

OpenFM reference commit `3b52c1aee4a7e1421fb03ec31c23574262948a3e` explicitly lists England GBE/work-permit work as a port gap in `docs/ops/port_gaps_2026_27.md` (D6). Its `fm27_dbc_tags.md` documents FM27 fields such as `wkpm` and `wpaf`; those are not proof that FM08 parses or implements modern GBE. The useful executable findings above come from FM08 itself.

Suggested map entries for `ENGINE_MAP.md`: England rules `F071D0 / 165CEF4 / F030A0`; rule allocator `D55430`; requirement `D57BC0`; phase selector `D583D0`; evaluator `D58470`; event date `D5A030`; processing `9021C0`; counters `CB5B10 / 8DC970`; predictor UI `CF0F80`; eligibility display `CC11E0`. All carry **STATIC / NOT INSTALLED / RUNTIME PENDING** evidence status.


## 26 November: approved domestic exception prepared in native C

User subsequently approved purchases between all clubs under English transfer rules, including Welsh clubs in that system. New `native/EnglandDomesticPermit` policy25,typed resolver21,and scoped wrapper26owned x86 checks PASS. Resolver validates canonical registries, active FULL owner distinct fromLOAN, pending/request/transfer identity and actual rules. Embedded8-byte DATE vptr0154E4C0 is distinct from global12-byte GAME_DATE; boundary days defer while exact inclusive semantics remain unproved. APPROVE changes only decisionAL1 and returnsret16 to902345; native finalizer8F0790 retains grant/eligibility. OFF/defer/unresolved preserve originalstack/ECX/ESI/native evaluator results. FullGPR/flags/FPU/SSE/LastError preservation tested in ownedfixture, not actualFM. No public switch, gameplay grant or source DB edit; private installer and scout/AI preflight/runtime acceptance still pending. Proofs: ENGLAND_WORK_PERMITS_20261118/{policy-checks-20261126_173807_9376,resolver-checks-20261126_175936_4065,wrapper-checks-20261126_180444_1546}/RESULT.json.

## 27 November 2026 - live club-rules binding and separate permit preflight

**Live and read-only.** In the paused X53EXT test on 1 August 2008, Cardiff City (625), Swansea City (724) and Wrexham (741) each use the active native English transfer-rules object with vtable 0x0165CEF4. UWIC Inter Cardiff (1938) uses the Welsh rules with a different vtable, 0x0162520C. The two other Welsh controls were not present in this career. Native club, senior team, nation and active league pointers were checked through the same chain used by the private resolver. The native 0x01924328 permit array contained 601 records bound to canonical PERSON indexes with the permit bit set, including 446 with England as the permit nation. These are existing native records, without an override or new transfer. This provides a way to verify the outcome of a future private purchase, including its persistence, without relying on the scout display. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/x53-native-rule-readback-20261127T152545443382Z/RESULT.json`.

**Static preflight assessment.** The original executable has five direct evaluator calls to 0xD58470. The private actual application uses 0x902340. Three calls in the 0x8E50A0 renewal chain are outside the approved purchase exception. The separate preflight at 0xD5AF44 belongs to 0xD5ADC0 and maps unsuccessful permit evaluation to 0xFE, successful to 0x3C. Separate transfer-restriction outcomes (0xFF and 0xFD) precede that evaluation. The two direct callers of this preflight are 0x8F6D14 in 0x8F68C0 and 0x903101 in 0x9025D0. Neither route should be treated as the already verified pending-application ABI. Reuse the approved English purchase policy only where the caller can supply a typed actual purchase or separately scoped prediction. Preserve the native finalizer at 0x8F0790 and other restrictions. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/x53-native-rule-readback-20261127T152545443382Z/PREFLIGHT_CALLS_STATIC.json` and preserved R5 functions `ram_d5adc0.c`, `ram_8f68c0.c`, `ram_9025d0.c` and `ram_8e50a0.c`. Executable SHA-256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

The private permit test remains separate from the upcoming launcher release and from the running newgen trial. No process, permit registry or database was edited.

## 27 November 2026 - preliminary refusal reaches several consumers

**Static, original PE.** In D5ADC0 the evaluator call is D5AF44. Success returns AL=0x3C, failure AL=0xFE and the no-application continuation AL=0x50; document the earlier separate restrictions 0xFF and 0xFD as distinct outcomes. 8F6D14 calls D5ADC0 and returns its byte. Three confirmed candidate consumers (40C223, 40EF4E and 893185) treat the byte as signed and skip a candidate on AL<=-1. A permit forecast of 0xFE therefore removes a candidate from these paths before the pending-application decision at 902340. Other consumers differ: A67800's traced branch checks specifically 0xFF. 89FE0F distinguishes 0xFC in one context before its general signed check. 903101 passes a null first argument and its following branch checks exactly 0xFC. A blanket replacement of negative status bytes would change unrelated logic.

This clarifies what to record in a paired manual-transfer test. Reuse the same test save, player and owner/buyer pair under the original and trial builds. Confirm the player is subject to the native requirement even if a UK-compatible permit already exists. Record (1) whether an offer can reach a pending application, (2) the result and typed owner/buyer at 902340, (3) actual contract ownership after completion, (4) the native registry row and match availability, (5) the same after reload. Preserve a Cardiff/Swansea/Wrexham English-rules case and a distinct foreign-owner control. A native success control can establish a working transfer path, but only a native denial reaching the actual decision demonstrates the new exception changes the outcome. A deal filtered before 902340 is an upstream result, not a test of the private decision hook.

Package audit: the preserved FeatureTrial_DEV_20261126_171701_678671 is tied to TEST_X49EXT and includes AI observation. It is a historical private package. The user deferred AI diagnosis and excluded permits from the upcoming release. Do not launch this historical combined build as a current X53 permit test. Current native installer invokes the lease used by AI observation, so a permit-only package needs a separately verified owner readiness binding. No new build or FM transfer was attempted. Evidence `data/research/ENGLAND_WORK_PERMITS_20261118/PREFLIGHT_CONSUMERS_20261127.json` contains nine independently decoded original-PE windows (119 instructions).


## 27 November 2026 - isolated X53EXT actual-decision trial package

Built a private permit-only trial from the pinned X53 launcher and database catalog, keeping all INI bytes. The ordinary factory observer remains read-only. AI decision-hook installation is absent from the linked DLL. Existing loader lease code is reused, with the permit installer result enabling it independently of AI. The permit callback also checks the authenticated enhanced-world epoch, load generation/token and native readiness before resolving a transaction. Before archive creation or deserialization, the private host closes admission and drains any already-admitted permit callback. A callback that does not leave within the existing bounded polling budget prevents world replacement. Classic and unsuccessful loads leave approval disabled. The unconfigured original paths still pass the builder's original-source byte pin.

The separate package is `Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/DomesticPermitTrial_DEV_20261127_162947_755057/FmLauncher.exe`, with 16 runtime and 23 X53EXT database-file pins verified. The isolated x86 owner test passes 35 checks with a released callback and 27 checks with a stalled callback, verifying that the stalled path leaves the prior world epoch intact. Owned regression counts are 127 original-PE preflight, 34 draw, 30 bracket and 454 stage. Evidence `FmLauncher/data/research/NEWGEN_POSITIONAL_SHAPING_20261125/private-observer-20261127T162806987671Z/permit-load-owned/RESULT.json`. The trial still covers the actual transfer decision at 902340. It requires a fresh process and a separate authenticated enhanced test save. Native grant, eligibility and result persistence require the in-game test. Forecast filters, scout text and upper-stage matchmaking can still show the native result. No public release, running game or accepted database was changed.


## 27 November 2026 - independent work permit registry reader

Use `native/EnglandDomesticPermit/read_permit_registry.py --pid <FM PID> --package <private package> --output <new json>` with an authenticated enhanced save paused. The read pins the FM image and loaded package DLL, then checks the active load generation, date and permit/people array headers before and after capture. In the permit trial it decodes the decision sample from its own exports without requiring the AI diagnostic ring. The latest decision and the actual native roster row for the same UID are separate fields. Use `--person-uid` to compare the same player after restarting or reloading, or `--baseline` in the original test package. An existing record alone cannot prove that a new transfer was finalized. Check the completed club change and match availability in FM.

The finished X53EXT newgen season on 1 August 2009 provided a real baseline of 551 distinct permit records, 397 for England. It contains 550 ordinary PLAYER-backed PERSON entries and one ACTUAL_PLAYER_AND_NON_PLAYER (vtable 015E9CDC). Both verified PERSON views use UID getter 01096C90 (PERSON+14); index, permit bit and NATION type match. The first strictly normal-player read surfaced this second class. The reader now recognizes the proved class for passive registry readback only. The active transaction resolver is unchanged. A small owned check rejects busy, untyped and invalid decision samples and distinguishes a sample from an earlier generation. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/X53_2009_BASELINE_PERMIT_REGISTRY.json` SHA-256 `c92b677424b706ed8d3eb3f39bcdb11e8156fcd0388a5115e0d57bc4446b96e8`. No actual trial transfer or permit persistence test has been run.


## 27 November 2026 - paired in-game candidate shortlist

In the authenticated X53EXT snapshot on 1 August 2009, 376 ordinary players with an existing English permit have a unique date-active FULL contract, a typed senior owner and current ENG_TRANSFER_RULES. Twenty other ordinary players have a loan or fail the unique active full-owner check. One player/staff record is outside this candidate scope. The native contract reverse displacement is signed. The initial unsigned read produced no matches and was superseded by the signed x86-compatible check.

Preferred first offer: Cardiff as buyer, Menzi Mazwi (1660011090) from Birmingham City. Other concrete candidates are Abraham Kanu (1660010307) from Reading and Lamin Sillah (1714001053) from Nottingham Forest. The selected snapshot records low CA/PA and zero for the native permit-counter ratio on these players. Names and earlier nationality labels come from the canonical UID export. Those signals only prioritize candidates, as alternative native eligibility conditions or a second nationality may approve an actual application.

Use one authenticated enhanced save with a manager at a distinct club under English rules, preferably Cardiff. The search of existing files did not establish that England is playable in a suitable X53 save. A separate X53EXT career with the relevant English tier is a fallback, with candidate identity and owner to verify at that date. Preserve the common checkpoint. Use the original X53 launcher first, make the offer manually and record whether it reaches and fails the native application. Start a fresh process with the separate permit-only launcher for the same offer on the original checkpoint. Use the same UID through the pending decision, completion and comparison after reload. A foreign-owner purchase can serve as a separate control. The shortlist and exact launcher paths are in `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/X53_PAIRED_MANUAL_PERMIT_TEST.json`. No transfer, process start or save change was made.



## 27 November 2026 - recovered source checkpoint for the paired permit trial

The previously recorded search did not locate a suitable save. The source was recovered through the sponsor-to-newgen handoff. `Dane/games/SPONSOR_X53_B.fm` is a 16 July 2008 checkpoint whose native save SHA-256 `9b6c3677d59ad42d7be2aedefb46556326ce43b53b0e7820c46440577d4fdd48` and companion SHA-256 `aba07575c7cd75acd9cb2324a5a2c66f4ef78245bb66cb39f52133dc49cb4e5c` both match the existing save receipt and handoff. The source owner log `Sponsors_X53_20261127_121001_773114/journals/owner-20261127-121149611.log` identifies FM15668 and records a completed twenty-club COMP11 table at line 683. The native competition inventory `NAMES_FINANCE_X14_20261112/competition-names.csv` identifies UID 11 as the English Premier Division. This establishes a processed English top-flight season in the save lineage. The English top two levels were requested for this trial. Cardiff being selectable and the 2009 candidate still matching this July 2008 checkpoint need an in-game check. Try this recovered checkpoint before creating a new career. The current FM16200 was left open.



The user subsequently confirmed the currently loaded career has the English league. Use that established world for the paired permit test if it has a selectable buyer and an authenticated checkpoint. The newest saved copy found was `NEWGEN_X53_SHAPE_A..fm`, SHA-256 `dd6f43fe893a586ffd30c29a604427ef00d063894eedfea37b48020c08b7dedd`, with a matching-key .uefa file present. This later copy also needs current-date and test-checkpoint confirmation before use. No world switch or purchase was made.


The live career is on 1 August 2009. The latest auto-save's wrapper fingerprint, wrapper checksum and compressed envelope checksum all pass, but its authenticated native save date is 4 May 2009. It predates the shortlisted 1 August profiles, so use the newly requested separate save at the running date as the paired trial checkpoint. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/X53_PERMIT_AUTOSAVE_CHECK_20261127T170811852669Z.json`.


Typed readback of the authenticated 1 August 2009 world found one local HUMAN and no club TEAM on its currently selected manager. Use a temporary manager at Cardiff or another distinct club under English transfer rules on a separate test branch. Create the common starting checkpoint after assigning the test club and before making the first offer. This means both passes share the same buyer, career date, player and original club. Gameplay setup remains pending. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/X53_CURRENT_MANAGER_20261127T171156875333Z.json`; reuses the HUMAN-to-TEAM read already documented in chapter 07.
