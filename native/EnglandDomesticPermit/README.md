# Domestic English permit decision

Status: **tested pure policy; native transaction adapter and FM deployment pending**.
This is a project change to FM08, not a description of current immigration law.

`DomesticPermitPolicy.c` approves an initial permit decision only for a resolved
permanent purchase between two distinct clubs whose actual transfer-rules type is
`ENG_TRANSFER_RULES` (`0x0165CEF4`). This includes Welsh clubs when they resolve to
English transfer rules. There is no nationality, CA, PA, international-appearance
or existing-permit restriction in this approved exception.

The input is an explicit resolved view, **not** an overlay on native memory. A
native adapter must supply a canonical person, unique active contractual owner,
canonical requested buyer and their actual rule objects. A current loan borrower
cannot be substituted for the owner. Unknown identities/ABI/ambiguous contracts
produce `UNRESOLVED`; the integration must log that and retain native behavior.
An unsupported transaction, same-club extension, cancellation or disabled feature
defers to the original evaluator. The pure function does not write its input.

## Native binding, confirmed statically

Pinned EXE SHA256:
`157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

- `D58470`: ECX = rules object; stack at function entry = return address,
  PERSON argument, destination TEAM, phase identifier, estimate; `ret 0x10`,
  boolean return AL. Raw prefix: `53 8B 5C 24 0C 56 8B 74 24 0C 57 53`.
- `9021C0`: consumes the actual decision and updates the native pending record.
  No artificial permit is to be inserted by the pure policy or preflight.
- `8F0790`: native successful-transfer/contract finalizer updates the real
  permit registry; preserve it. Its requirement-false path removes an existing
  permit, so overriding requirement with false is specifically excluded.
- `8DA440`: rules resolution follows native country/league context. Names,
  country codes, club UID lists or Welsh nationality are not substitutes for the
  resulting rules type.

The shared evaluator does not receive a fully resolved purchase record as an
argument. Therefore installing an unconditional detour at `D58470` is **not** a
completed implementation. The adapter still needs to prove transaction kind,
unique owner and exact pending-request buyer at this seam, or carry a bounded,
verified transaction context from the actual caller. Scout/preflight paths must
use the same resolved policy without creating permits before completion.

Do not use `C82640` alone as an authoritative contractual-owner resolver:
`C82430` has multiple contract branches and `C82640` a no-contract fallback.
Those static getters do not prove unique active permanent ownership under every
loan or future-contract case. Refuse ambiguity; do not add an owner fallback.

## Owned tests and remaining FM acceptance

25 isolated x86 policy checks passed with `/O2 /MT /W4 /WX`, including OFF,
canonical English-rules purchases, foreign-owner and foreign-buyer exclusions,
loans/renewals/free agents, cancelled deals, same club, missing rules and
ambiguous/invalid identities. No FM process was accessed by these tests.

Evidence:
`data/research/ENGLAND_WORK_PERMITS_20261118/policy-checks-20261126_173807_9376/`
contains `RESULT.json`, executable/build log and fresh `PINNED_NATIVE_ABI.json`.
No public launcher switch, INI key, native grant override, database change or
save migration has been delivered by this policy code.

Required separate-career integration matrix:

| Situation | Decision override | Registry/eligibility expectation |
|---|---|---|
| English-rules owner → English-rules buyer | Approve | Native grant only after deal completion |
| Welsh club with English rules at either end | Approve | Same native grant path |
| Foreign owner, English loan borrower → English buyer | Native | No domestic exception |
| English owner, foreign loan borrower → English buyer | Approve | Loan location does not replace ownership |
| Foreign permanent arrival | Native | Original permit rules |
| Same-club renewal / loan / free agent | Native | No accidental scope expansion |
| Cancelled or failed deal | Native | No orphan permit |
| Successful purchase, save and reload | Approved result retained | Actual registry and match eligibility checked |

Check offer/preflight/scout prediction, actual decision, completed contract,
actual permit entry and match eligibility. An icon or a successful policy fixture
alone does not establish native permit persistence.

## Follow-up: exact pending context, 26 November

The specific native call at **902340** (return **902345**) retains ESI = the
actual pending record, EBX = PERSON and EBP/ECX = selected transfer rules.
An observation at this call needs no global "current transfer" variable or TLS.
`pending_context.py` now decodes a supplied coherent entry frame using a read
callback; it opens no process and performs no native calls or writes.

At D58470 entry, `[ESP+9C]` is the original event argument of9021C0. This follows
the recorded prologue/local stack plus the four arguments and CALL return.
Event+8 is PERSON and event+C is destination CLUB. Pending+4 is proposed
CONTRACT, whose +8 CLUB and +10 raw estimate must equal the event/evaluator
arguments. Decoder rejects other callers, wrong identities, short reads or a
changing frame/pending/contract image. These offsets remain **static plus owned
fixture evidence**, not a live native-ABI acceptance.

PERSON virtual+2A0 is CBAD00. Its this-adjustor and C889C0 give
`P=PERSON-int32[PERSON-4]`, contract aggregate `A=P+24`. The native reverse
relation at90230A..90231F is independently checked. CONTRACT array at A+78 has
data pointer+4 and signed-byte count+8; three RTTI-bound array vtables resolve
their +2C method to50E1A0, which confirms four-byte pointer indexing.

Typed contracts are now separated using actual RTTI, not numeric guesses:
FULL_CONTRACT vtable12A7F74 (virtual+28 returns0), LOAN_CONTRACT154CF9C (1),
TRIAL_CONTRACT157908C (2), LEAGUE_CONTRACT15794BC (5). **Type5 is LEAGUE, not
LOAN**. The decoder collects bounded contract headers and identifies a unique
FULL candidate without replacing an owner with the LOAN's borrower club. Two
FULL contracts, unknown types or date-active uncertainty do not become proof of
a unique active owner. `owner_proven` and `transaction_kind_proven` remain false.

13 owned decoder tests PASS, including FULL+LOAN separation, duplicate list
entries, two FULL candidates, wrong caller, wrong event/person/buyer/estimate,
invalid PERSON or aggregate, and changed pending memory. Tests and fresh raw
spans are recorded as `PENDING_CONTEXT_CHECKS.json`, `PENDING_CONTEXT_BINDING.json`
and `CONTRACT_RTTI.json` in the same evidence directory.

The concrete remaining adapter fields are: canonical current-owner CLUB/TEAM
and rules, date-active selection of the unique main FULL contract, validated
pending-transfer kind/cancellation and proposed FULL identity, then application
of the same resolution to scout/AI callers. Observed pointers alone must not
turn the exception on. The current decoder is useful for the next fresh-process
observation, but is deliberately not mislabelled a completed permit hook.

## Native resolver and scoped call wrapper prepared

The previous adapter-field TODO is now superseded for the **single902340 call**
by `DomesticPermitResolver.h/.c`. It uses pinned read-only canonical lookup
callbacks, verifies the pending/event/contract identities, selects a unique
date-active FULL contract, resolves actual source/buyer CLUB→senior TEAM→nation
league context→transfer rules, and checks the native transfer-manager index and
the same excluded-state predicate asA148E0. Dates are embedded eight-byte DATEs
(vptr154E4C0), not the twelve-byte global GAME_DATE. Unknown/date-boundary cases
return0 to native behavior. No generic fallback rules are allocated.

`DomesticPermitWrapper.h/.c` resolves with ORIGINAL incoming ESI/ECX/ESP. Approval
restores registers, flags, FPU/SSE and LastError, changes only AL to1 and returns
with16 argument bytes consumed. OFF/defer/unresolved restores the original input
state and **tail-jumps** toD58470, preserving its original return address and all
arguments. It neither copies native arguments nor creates a permit. Three
saturating diagnostic counters distinguish approval, native defer and unresolved.
Binding alone installs nothing; configure only before any wrapper can execute.

Native resolver:21 isolated x86 checks PASS in
`ENGLAND_WORK_PERMITS_20261118/resolver-checks-20261126_175936_4065/RESULT.json`.
Scoped wrapper:26 isolated x86 checks PASS in
`ENGLAND_WORK_PERMITS_20261118/wrapper-checks-20261126_180444_1546/RESULT.json`.
The latter actually CALLs the wrapper from902340 in its **own process**, giving
the real902345 return address and testing ret16, registers,512-byte FPU/SSE
images, flags, native output and LastError. A fixed-base400000 test executable
avoids collision with this reserved fixture address. Earlier failed compile/
ASLR-address fixture attempts are retained; none accessed FM.

This is ready for a private fresh-process **actual-decision diagnostic**, not a
completed public feature. Real callback/frame/owner/rules observations, actual
completed transfer→permit registry→match eligibility and save/reload remain
pending. Scout/AI-preflight paths are not yet redirected through the resolver.
No public INI/default, database, active FM process or native registry changed.

## Private installer and host transition lease

`DomesticPermitInstall.h/.c` adds a **default-OFF private installer**, called only
by an existing full-SHA-pinned owner while the game's original entry is held.
It guards PE identity/layout, the exact902340 CALL and the four canonical lookup
prefixes: PERSON-by-index C21650, TEAM C21640, CLUB C1D4C0 and NATION C21520.
It changes only that one CALL. The wrapper remains a native passthrough until
patch flush/readback and protection restoration succeed. This local preflight
does not replace the host's full EXE digest verification.

The installer accepts host-owned generation/ready pointers and paired enter/
leave callbacks; it has no dependency on UEFA or a public feature controller.
The host must close admission before a world transition and drain leases before
replacing the world. A denied lease preserves native behavior. The wrapper also
preserves LastError across lease release. No hook is installed by binding alone.

Exported `fm08_domestic_permit_diagnostics` is44 bytes: three saturating counters,
sample lock/serial, generation/date and the latest **resolved** person UID,
contract-owner TEAM UID, buyer TEAM UID and policy decision. Read the sample only
with lock0 and stable serial; unresolved attempts increment the counter without
inventing canonical identities.

Final owned checks (updated sources): wrapper33 and private preflight34 PASS in
`ENGLAND_WORK_PERMITS_20261118/private-checks-20261126_181016_6936/RESULT.json`.
The preflight checks map the actual pinned PE as data, test each guarded site,
and reject missing entry/lease or a non-FM host. They do not execute its entry or
install a live hook. Root's fresh private build/actual transfer test is pending;
scout and AI-preflight integration is still pending separately.

## Welsh clubs: source binding reviewed, runtime permit proof still pending

The resolver's nation path deliberately reproduces9021C0→C7C7B0→CLUB virtual+6C
followed by8DA440/CA5890. It does not replace that path with a TEAM division
heuristic or the different effective-country helperC7C880/C5EEF0.

A read-only client/lang table parse of **both TEST_X50 and TEST_X50EXT** confirms
Cardiff City625, Swansea724 and Wrexham741 have source club country-index139,
which resolves to NATION UID765 England. Controls UWIC Inter Cardiff1938,
Cardiff Civil Service351000 and Cardiff Corinthians351004 resolve instead to
175→801 Wales. The parser verified the complete table identity sequence and
recorded both compressed client/lang SHA256 inputs. No source fields changed.

Evidence: `private-checks-20261126_181016_6936/WELSH_SOURCE_CLUB_NATIONS.json`.
This is an actual source-data binding, **not** a Cardiff transfer runtime PASS.
The fixture's successful English-rules input is still synthetic. Approval
continues to require the actual resolved ENG_TRANSFER_RULES vtable; a source
country label alone never produces a grant. A future career with a different
country/rules binding will preserve native behavior rather than be guessed as
English from its name, Welsh geography or league name.

## 27 November 2026 - live club-rules binding and separate permit preflight

**Live and read-only.** In the paused X53EXT test on 1 August 2008, Cardiff City (625), Swansea City (724) and Wrexham (741) each use the active native English transfer-rules object with vtable 0x0165CEF4. UWIC Inter Cardiff (1938) uses the Welsh rules with a different vtable, 0x0162520C. The two other Welsh controls were not present in this career. Native club, senior team, nation and active league pointers were checked through the same chain used by the private resolver. The native 0x01924328 permit array contained 601 records bound to canonical PERSON indexes with the permit bit set, including 446 with England as the permit nation. These are existing native records, without an override or new transfer. This provides a way to verify the outcome of a future private purchase, including its persistence, without relying on the scout display. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/x53-native-rule-readback-20261127T152545443382Z/RESULT.json`.

**Static preflight assessment.** The original executable has five direct evaluator calls to 0xD58470. The private actual application uses 0x902340. Three calls in the 0x8E50A0 renewal chain are outside the approved purchase exception. The separate preflight at 0xD5AF44 belongs to 0xD5ADC0 and maps unsuccessful permit evaluation to 0xFE, successful to 0x3C. Separate transfer-restriction outcomes (0xFF and 0xFD) precede that evaluation. The two direct callers of this preflight are 0x8F6D14 in 0x8F68C0 and 0x903101 in 0x9025D0. Neither route should be treated as the already verified pending-application ABI. Reuse the approved English purchase policy only where the caller can supply a typed actual purchase or separately scoped prediction. Preserve the native finalizer at 0x8F0790 and other restrictions. Evidence `FmLauncher/data/research/ENGLAND_WORK_PERMITS_20261118/x53-native-rule-readback-20261127T152545443382Z/PREFLIGHT_CALLS_STATIC.json` and preserved R5 functions `ram_d5adc0.c`, `ram_8f68c0.c`, `ram_9025d0.c` and `ram_8e50a0.c`. Executable SHA-256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

The private permit test remains separate from the upcoming launcher release and from the running newgen trial. No process, permit registry or database was edited.
