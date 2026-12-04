# Instrukcja używania nowego warsztatu

<!-- current-workbench-status -->
## Current verified tool status - 30 November 2026

- Primary technical path: `batch_plan.py prepare/check` -> `batch_execute.py`; own CLASSIC and EXT sources stay separate.
- Latest paired evidence: `runs/BASELINE_LOAN_SEQUENCE_DELIVERY_20261130.json` (22 actions,13 operations,80 tests; native copies and independent readback).
- Identity comparison: `runs/MANAGER_NAME_UID_DELIVERY_20261130.json`; source-local first/last indices are never copied across databases.
- Detailed current stage map: `STAGES.json`; component map: `config/tool_catalog.json` (59 components).
- Not admitted as production: SI/new-career acceptance,global PERSON coverage,foreign-era EXT inputs/finalization and actual only-superleague runtime remain open. Real transfer pilot is deferred until after the winter window.
- Older entries below are preserved evidence/history; later explicitly scoped entries supersede their pending counts. No deletion or changes to accepted source databases/current career.
- C04/C06: source-era readers/seed, separate SI review, exact owned pair and relocated16role runtime inputs PASS (77checks/7refusals/55tests). Actual SI/final database,fullgame/catalog/deployment,new target,foreign facts and FM remain pending. Evidence `runs/CONVERSION_RUNTIME_BUNDLE_DELIVERY_20261130.json`.
- TEAM01: complete source tail/FAMILY decoder now resolves24290links in EACH source;4legacy disagreements independently verified. FirstTEAM/runtime type and legacy-native writer/consumer wiring pending. Evidence `runs/TEAM_TAIL_READBACK_DELIVERY_20261130.json`;latest source reports-b,not universal admission.
- 1 December TEAM01: use current derived native builds and `runs/native-team-tail-integration-20261201-a/{CLASSIC,EXT}-teams/RESULT.json` with the matching fresh indexes; original legacy files remain unchanged. Exact FAMILY source links and mixed writer regression PASS;firstTEAM/runtime type/production eligibility remain unknown. Evidence `runs/TEAM_NATIVE_TAIL_DELIVERY_20261201.json`. Do not reuse stale snapshot producer hashes;regenerate snapshots.
- 1 December source structure: `club_team_source.py --teams <current source-model RESULT.json> --output <NEW runs folder>` andstrict `load` give ordered source CLUB TEAM lists. Final reports `runs/team-serialization-20261201-a/{CLASSIC,EXT}-lists-d/RESULT.json`. This is source order/native byte-field proof,NOT an observed runtime world or transfer/UEFA approval. Preserve empty/missing slots;never replace slot0 bylowest UID orfirst type0candidate. Fullsuffix inverse resolves blank name anchors. Shared model/index/GUI andtarget/EXT/superleague wiring remain pending. Evidence `runs/TEAM_SOURCE_STRUCTURE_DELIVERY_20261201.json`.
<!-- end-current-workbench-status -->


1. Odczytaj wznowienie.md i STAGES.json. Użyj rejestru konkretnych źródeł, nie największego numeru folderu.
2. Zacznij od snapshot. Akceptacja źródła musi wynikać z dowodu i zgodnego hasha; stare manifesty sprzed SI nie są bieżącym poświadczeniem całej bazy.
3. Znajdź operację w config/tool_catalog.json. Status wcześniejszych testów nie oznacza zgody na uruchomienie wszystkich ścieżek starego programu.
4. Nie uruchamiaj komend z potencjalnym usuwaniem plików, w tym zależności i automatycznych kroków builda. Historyczne narzędzia zachowaj.
5. UID rozstrzygaj w kontekście linii bazy. Bliskie dopasowanie nazwiska jest kandydatem do decyzji, nie automatycznym scaleniem lub CREATE.
6. Każda zmiana ma identyfikator, źródło, oczekiwany stan przed i plan po. Wątpliwą tożsamość kieruj osobno do użytkownika; znane decyzje wykorzystuj ponownie.
7. Dopóki nowy wykonawca nie przejdzie odbioru, katalog i indeks służą do odczytu/przygotowania. Nie obchodź tej granicy ręcznym wywołaniem historycznego importera.
8. Po dopuszczeniu writera wykonuj jedną paczkę na nowych kopiach własnych podstaw obu wariantów. Nie twórz CLASSIC z EXT. Nie nakładaj ponownie wykonanych migracji.
9. Sprawdź wszystkie zmienione relacje i chronione pola niezależnym odczytem. Źródła i nieudane wyniki zachowaj. Para jest gotowa dopiero po kontroli obu wariantów.
10. Raportuj oddzielnie Native, SI, nową karierę, zapis/wczytanie i sezon. Zapisz checkpoint i nowe dowody w mapie silnika; nie dopisuj hipotez jako potwierdzonego zachowania FM.

Trwający test kariery jest niezależny. Nie uruchamiaj diagnostyki pamięci ani nie zmieniaj procesu FM na potrzeby tych etapów bez konkretnej potrzeby zadania.


Release/loan-update adapters are fixture-only. Never treat effective_date_fm on a release/return probe as a future scheduled native event. Existing loan updates bind exact row+PERSON+UID and preserve identity; do not append a replacement. Review complex relations explicitly. Production/mixed-plan admission remains pending.


Current A07 commands: batch_plan.py prepare/check and batch_execute.py (technical copies only). Use one source-registry pair and disjoint explicit UIDs; no production admission or implicit contracts. Review config/transfer_cycle_policy.json before any live transfer collection: user deferred the real pilot until after the winter window. No date/schedule was authorized.


Chronology: movement_timeline is offline, one final snapshot candidate per UID where proven. Preserve all intermediate events; no event-ID ordering, source-omission release or automatic calendar shift. Composite native loan/ownership changes and unknown contract terms require further planning. Converter database_inspect only recognizes input candidates; conversion_ready=false is intentional until exact native structures/profile are verified. Never equate metadata/header match with safe conversion.


C02 target profile: use ext_profile build/check and current profile-c, exact matrix revisions only. Preserve sporting XML names; presentation aliases186..199 are separate typed NAME/LANG records. Do not execute the old round-name CLI or copy its XML. Never repair a stale runtime proof by replacing its hash. Reuse existing managed validators via the isolated checker; do not call private Start or interfere with FM. Unknown source identity/era and native typed record gates still block conversion.

## C03 typed conversion requirements

Technical conversion copy admission: conversion_stage.py is limited to a NEW Workbench/runs directory and own registered CLASSIC source matching the current source snapshot and post-SI SERVER evidence. No writes to Dane/db, no release/promotion or current-launcher changes. Reuses fresh in-memory inverse checks and exclusive creation. Source root metadata/checksums/reports are copied into provenance, never treated as candidate acceptance. verify_conversion_stage.py requires all seven complete native CSVs equal to baseline plus typed COMP/STAGE/LANG/TEAM/NATION/domestic file readback. SI/catalog/runtime remain separate gates. Existing EXT is refused by the copy writer, while data primitives are idempotent. Do not reinterpret this as foreign sporting-input support or universal parser coverage.

Approved foreign converter policy: preserve source era and club identities; never install our current UEFA cohort as a foreign default. Read config/conversion_era_policy.json. Source-season facts and target input compatibility remain separate gates; version8.0.2/folder name do not identify the sporting era. Existing own X54 modern inputs stay unchanged.

For NATION use nation_export.py / isolated ReadOnlyNations, never the old heuristic ParseNations or a LANG row ordinal. The derived return projection retains all existing ReadNativeStaffNationReferences guards; independent raw CLIENT/SERVER footer and LANG UID checks are required. domestic_refs.py verifies71 reviewed primary role relations; COMP+24 is source-local NATION index, not UID. FAMILY country resolves through that source's typed NATION map. This does not decide cross-border UEFA eligibility or prove all runtime activation dependencies.

Use conversion_audit.py and conversion_plan.py before planning EXT records. Bind a relation export to the exact source inventory and rebuild the pinned target/profile/audits before producing a new plan. Never interpret equal numeric values across TEAM/FAMILY/NATION/STAGE_NAME namespaces as equal identities. Country/competition indices are source-local. Conflicting occupied Conference99000001 or presentation186..199 must block pending an explicit decision/new reviewed runtime profile, not overwrite or silently reallocate.

Audited pure helpers: native_data_readers.py and scratch/pol3_comp_schema_r8_20261107.py. Their data-only functions are read; legacy creation/label CLIs remain outside this admission. All twenty LANG blocks are checked; unread trailing bytes are preserved/hash recorded, not claimed decoded. Equal foreign club labels/UIDs are candidates only. Keep conversion_ready=false until era/input identity, native relations, copy/inverse, SI, catalog/portable package and FM gates pass. Keep original sporting XML stage-name IDs; aliases are presentation only.

## Frozen superleague selection and expanded format

Pilot20club UIDs are explicitly user-approved in config/superleague_pilot_policy.json. Validate the source/proposal/overview and identities; never rerank or automatically replace an approved club. club_overview is full-range TYPE10 only. Uncertain TEAM/FAMILY bindings remain reviews, not duplicate conclusions; never filter by the old reserve heuristic (Inter/Juventus are counterexamples).

All future leagues are parallel and closed,with NO promotion/relegation.4x20 is an example,not a new approved pool size. Draw mode/cadence and later custom-cup places/format remain decisions. No UEFA/national competitions; first pilot has no cup. Do not treat Scottish division_levels as proof of same-level parallel support,or Italian XML version0 as generic-only ownership. No game/accepted DB edits for source-shape analysis.

## Draft resources are not installation admission

superleague_pilot.py outputs only source-bound membership preview,a league-stage fragment and a deterministic count model. COMP1900000001 in the current draft is unoccupied but NOT allocated. Do not install fragments,call the model a native draw,or invent the omitted host/calendar/rules/finances. Existing source UID collisions must refuse before creating output.

efa_override.py admits only explicit existing XML member overrides with exact archive/old/new pins to a NEW Workbench/runs archive. Append payload and retarget index; preserve member identities,old payload and effective unchanged members. Original compressed index is regenerated in the output,not declared byte-exact. Source archives unchanged. Current actual probe changes a comment only,not competition activity. Never install it into data or a running launcher.

## Technical superleague native copies

Use superleague_native.py only from the registered own CLASSIC source and approved source-bound draft to a NEW Workbench/runs directory. Existing CLASSIC/EXT and current career remain untouched. Verify via verify_superleague_native.py: whole written native/LANG inverse,all six protected CSVs exact,only20currentdivision TEAM changes,all identities/countries preserved. Current actual COMP1900000001 exists only in this fixture,not accepted sources.

COMP45/Scotland793 donor is a technical candidate; inherited settings are NOT approved final rules or proof of generic host/runtime. Previous/European/secondary/regional assignments remain intentionally unchanged in this data-only step. Never launch the fixture before coherent hostXML/calendar/global-activity suppression and separate SI/FM checks. Do not treat a competition-specific SUPERLEAGUE membership experiment as a delivered common CLASSIC/EXT data update.

New resource copies in runs/superleague-resources-20261130-a are NOT installed or admitted to FM. Stock3/7 is only a blocked parser carrier; zero TV/prize fallback fields only prevent legacy duplicate defaults. Runtime must enforce approved5/12/3 and actual approved TV. No silent downgrade. New12-installment policy is config/superleague_tv_schedule_20261130.json; pure obligation IDs are not paid receipts. Never pay pre-start arrears without simulated-season/bootstrap and native receipt proof. Do not infer merit standings from club selection order.

SuperleagueMoneyNative is x86MOCK-tested only. No direct calls into current FM. A future owner must verify EXE/API/vtables/pointers,game-thread world/season/COMP scope,approved frozen obligations,full-field preflight and save/lifecycle lock. Returned-credit flags survive only the in-memory partial batch;they do not implement archive transactions. Never requote a paid batch or claim reload-safe credits before paid archive/native-save integration and FM acceptance. Do not relax canonical guards in the existing UEFA money adapter to reuse it for20club superleagues.

Follow-up SuperleagueMoneyYear/technical money archive now persist validated yearly receipt blocks outside FM and rebind after mock process restart. This supersedes the in-memory-only limitation FOR THE NEW YEAR/CONTAINER COMPONENT ONLY. Native FM-save/cash atomicity and live save owner are still absent;prior raw adapter alone still supplies no persistence. C fixture fingerprints are synthetic. Authenticate native save SHA plus complete world/policy/history through a future owned save barrier before using real credits;do not manufacture receipts from bank differences or silently clear an incomplete year.

For mixed ability changes use batch_plan prepare/check +batch_execute with explicit expected_ca/expected_pa and new ca/pa. Ability does not resolve or mutate employment,loans,retirement,wages or attributes. Keep source PLAYER UID distinct from PlayerIndex/PersonIndex;write CA/PA only at independently verified typed record offsets. Positive new PA must be>=CA;random PA<=0 semantics retained. Same-player composite actions remain refused until chronological planning covers them. Technical outputs MUST remain under Workbench/runs,never Dane/db. Both branches/whole-export/binary oracle must pass before claiming a successful pair;SI/FM status stays separate.

## New superleague rule decisions supersede early pilot defaults

Use config/superleague_match_policy_20261130.json and separately frozen approvedTVmodel.3from7andzeroactualTVwere rejected. Existing approved20club source policy stays hash-stable;new rule/model files layer on it without invalidating historical native-copy evidence. Do not install5unlimited windows as if it were currentCL5/12/3. Pure SubstitutionWindowCore checks are NOT live FM08 integration;stable match/stoppage identity and human/AI hooks still required.

TVmodel is GBPnominal from published rounded officialPL2025/26pools. Equal facility allocation is explicitly approved;commercial224mexcluded;win/drawmatchbonus0. Annual entitlement is not a native credit value. Aggregate2917.7m exceeds signedint32;preserve integer sums and verify native monetary units before any write. Schedule,receipts/reload and multi-league scaling remain separate gates. Never add both a stock TVfallback and the replacement model. No current career/launcher edits.


## Shared NAME changes

Use name_snapshot plus the existing batch_plan/batch_execute NAME operation for technical new-copy tests. Bind both own-source reports and independent complete table/PLAYER references before writing. Preserve current references on text no-op,including existing duplicate NAME strings;do not canonicalize/merge rows. Shared new NAME UIDs must be free in BOTH PEOPLE/SERVER/CLIENT buffers and have exactly the two expected output copies. Historical NAME UID reuse across namespaces is not a duplicate PERSON. Aggregate reference deltas and refuse underflow/overflow. Empty common_name means clear only;other blank/control/overlong names refuse. Native appends preserve every baseline row/index and mirror;independent full CLIENT inverse and whole PEOPLE delta are mandatory. No new PERSON or implicit staff conversion. Same-UID composite requests still refuse pending chronological planning;technical names support is not production/SI/FM admission. Preserve registered CLASSIC/EXT baselines separately.


## Shared retirement operation

Use explicit expected_owner_uid and expected_retirement_date_fm in the shared technical planner;never silently preserve/override another existing date. effective_date_fm is the actual FM calendar date,without modern-year shifting. For selected typed PLAYER only,remove owned contract/roster,all loans and future transfers,then set the date. Typed free PLAYER needs no contract manufacture. Unsupported owner/stray roster requires review;multiple sameUID actions remain refused. Native retirement table has repeated -1 empty slots;preserve all bytes and sequential row IDs,do not treat slots as duplicate people or compact them. Reject positive duplicate UID/row identity faults. Exact raw retirement/future delta plus whole PEOPLE/full CSV checks are required. No game/source/production writes;new copied fixture only. Legacy RetireNativePlayersBulk preserves existing dates and is not interchangeable with the approved explicit-date operation.


## Shared CLUB name operation

Use club_names read-only preparation on BOTH own sources,then the shared executor. Explicit expected English full/short text and requested full/short text required. Bind source inventories,producer/report and prepared language payload hashes. Existing TEAM/FAMILY UID must match the scoped typed family;first reserved/differing/missing identities require review. Do not use FAMILY index as public TEAM UID. Only native FAMILY full/short and first2of5CLUB LANG fields may change;preserve otherlabels/flags/kits/history/identities and every unrelated byte. All20languages and complete CLIENT/server-FAMILY-prefix inverse checks required. Combined PLAYER NAME/CLUB edits must use original source coordinates in one transform,with final NAME mirror relocations validated. CLUB and PERSON are separate UID subjects;do not merge or create profiles. Technical Workbench/runs outputs only,no production/SI admission.


Manager moves currently have manager_snapshot +manager_plan ONLY,not an admitted native mixed operation. Require exact current head/type1/65byte raw contract,explicit current and new wages/dates,explicit displaced UID/action,complete confidence-table bytes and matching ownCLASSIC/EXT source inventories. Plan check rebuilds from registry,identity-review list,producer/request/report and current raw data. Keep PERSON/PLAYER namespace conflicts and team chronology explicit;never auto-displace another requested incoming manager. Preserve attributes,CA/PA,identity and unknown contract/confidence bytes. Do not treat a plan's confidence removal list (actual pilot0rows) as written cleanup proof. Before writing,finish retirement gate and independent whole PEOPLE/SERVER delta,using the existing typed staff helper;no free-profile contract defaults.


## Manager native technical execution ? updated 30 November

Current entry: `manager_execute.py --plan <paired-PLAN.json> --classic-export <own-CLASSIC-relations> --ext-export <own-EXT-relations> --output <NEW Workbench/runs-folder>`. It rebuilds the pinned manager plan and checks BOTH branches/retirements before either write. Reuses `ApplyNativeStaffAssignments` via the same isolated WorkbenchBatch.exe, operation=manager. No GUI editor, new PERSON or implicit contract template defaults. Historical read-only schema1 plan status strings remain for exact rebuild compatibility; they are not current delivery status.

Existing current type1 head/65-byte contract only. Incoming and displaced identities, owner, incumbent, FAMILY, wage and dates must match explicit pre-state. The manager/PLAYER PERSON namespace, retirement and overlapping TEAM/action guards remain. Independently compare complete expanded PEOPLE and SERVER to source-coordinate changes, including variable displaced-contract removal, TEAM head/staff lists and the complete confidence table. Remove only displaced manager confidence rows and reindex surviving rows; preserve all unknown bytes/shorts. All338421PLAYER profiles/ownership/rosters/loans/futures/retirements must remain unchanged apart from physical offsets caused by earlier variable PERSON edits.

Actual confidence cleanup is now proven: three fictional moves each ownX54/EXT, one displaced confidence row removed each, six PERSON records/thirteen SERVER edits, whole-buffer oracle and full player protection PASS. Native stale wage/wrong incumbent/implicit displacement/invalid dates refuse before output;11focused Python tests PASS. Evidence runs/MANAGER_NATIVE_DELIVERY_20261130.json. Older two-move zero-removal proof remains historical. Mixed composition with other operations, supported free/complex managers, chronology/globalcoverage and SI/FM/production remain pending.

A source-local NAME issue is recorded: UID5601411 Georg Zellhofer has matching displayed first/last names but a different raw first-name reference atPERSON+29. Strict full-record pair comparison correctly refused before writes; do not "fix" identities or drop the hash guard. Bind source-specific NAME UID/text before normalizing that reference in a future paired semantic comparison. The successful technical case uses a different exact-record candidate; it does not resolve this issue.


## Canonical mixed manager integration ? 30 November, supersedes isolated-only entry

Use `batch_plan.py prepare/check` and `batch_execute.py` for all technical paired packages. The same mixed path now supports10operations:transfer/release/loan/loan-update/loan-return/names/ability/retirement/club-name/manager. `manager_execute.py` remains an isolated regression adapter,not a competing canonical production workflow. The source-bound manager staging reader/planner is reused internally.

Supply `--classic-managers <own-manager-RESULT.json> --ext-managers <own-manager-RESULT.json>` when any manager action is present. Manager fields are unchanged;add operation=manager and depends_on=[explicit dependencies]. Require both snapshots or refuse. Full pinned manager plan/retirement/prestate checks run for BOTH own branches before the first write. The incoming and displaced managers share the PERSON namespace with players;both kinds of overlap are rejected. CLUB renames remain a separate UID subject. Historical schema1 plans without managers rebuild unchanged.

The native writer prepares manager edits in original PEOPLE coordinates,uses the existing player/name/club/relation helpers,then rebinds manager frames from the same already-loaded buffers after variable edits. Pure prepare/apply manager helpers preserve the existing typed staff decoder and exact full manager stage inverse. Final PEOPLE hash covers the combined edits. SERVER unrelated bytes are guarded before the manager stage,and that stage checks its complete buffer delta. One compressed file read/write per affected input/output in the transformation;there are multiple analysis passes and separate independent readbacks.

Actual canonical command runs/mixed-manager-paired-executor-20261130-a PASS both ownX54/EXT:19actions/10operations,including3manager moves and1real confidence row removal,all338421PLAYER protected,full composedPEOPLE,20LANG/FAMILY/CLIENT and all relations verified. Independent post-read checks every selected TEAMhead/staff and complete8482remaining confidence rows. This is NOT claimed as one independent whole-SERVER-byte oracle;the native composed inverse and independent typed table checks are separate evidence.48focusedtests and2direct native PLAYER/incoming-or-displaced-manager UID refusals PASS. Pure manager refactor produces byte-identical compressed DATs to the prior accepted technical fixture.

Evidence runs/MIXED_MANAGER_DELIVERY_20261130.json. Source data/current FM are unchanged;no PERSONcreation. SI/newcareer/production remain PENDING. SameUID chronology,source-local NAME UID normalization/global coverage,foreign-era converter and real superleague suppression/runtime remain open. Earlier isolated-only manager descriptions above are historical and superseded by this section.


## Chronological final owner plus loan ? 30 November

The canonical mixed path now supports `transfer-loan`:one existing owned PLAYER changes owner and starts a new explicit-term loan,including a sale/loan back to the original club. `owner_target_uid` is the new contracting/roster club;`target_uid` is the borrower. Do not confuse them. Require all ordinary transfer and loan prechecks,uncomplicated single-owner source/no stored loans or futures,distinct new owner/borrower and transfer date not later than loan start. Existing wage,expiry,CA/PA,attributes and identity remain;no new contract or PERSON.

`movement_timeline.py` accepts optional `--loan-terms <JSON>` mapping resolved positiveUID strings to exactly loan_record_uid,end_date_fm,can_recall,squad_number,wage_contribution,fee_to_buy_raw. Real-to-FM dates remain explicit in `--fm-dates`;start comes from the final validated loan event. Unknown UID terms refuse. Without terms the existing review status remains. A same-owner final loan can use the existing loan operation;new owner+loan compiles one transfer-loan action. All source events/ordering and trace digest remain;this is a database snapshot reconciliation,not native transfer-history import or scheduled future events.

Actual FICTIONAL3event case UID15:sourceowner8158382 ->intermediate654 ->newowner1139 ->loanback8158382. It becomes one native action inside a20action/11operation package in BOTH ownX54/EXT. Complete independent338421PLAYER/owner/roster/loan/wholePEOPLE andexistingmanager/confidence/20LANG checks PASS.67targetedtests and3direct native chronology/owner-borrower/loanUID refusal cases PASS beforeoutput. Evidence runs/COMPOUND_TIMELINE_DELIVERY_20261130.json. Inputs read/output written once during transformation;independent readback is separate.

Stored baseline loans,rehiring free agents,owner returning after intermediate purchases andgeneric samePERSON attribute/name/relationship composition are still explicit open cases. Full global identity/UID admission andSI/FM/production remain pending. Real transfer pilot stays deferred until after the winter window. No original database/currentcareer/launcher was changed.

Additional read-only finding: manager5601411 Georg Zellhofer first-name reference46314/46315 resolves in both sources to the SAME NAMEUID16010040. NAME content/flags/reference count agree after excluding only the source-local footer ordinal. The legacy name dictionary uses index-1 keys;raw PERSON+29 reference maps directly to the typed NAME ordinal. This explains the earlier full-record hash refusal without proving arbitrary NAME equivalence. Evidence runs/MANAGER_NAME_LOCAL_REFERENCE_PROOF_20261130.json. Strict planner guard remains until source-bound NAMEUID normalization is integrated;do not change identities or NAME tables to force equality.


## Source-bound manager NAME comparison - 30 November, current policy

`batch_plan.py prepare` accepts optional `--classic-manager-names <own NAME RESULT.json>` and `--ext-manager-names <own NAME RESULT.json>` alongside the existing manager snapshots. Supply both or refuse. `manager_plan.py` has equivalent `--classic-names` / `--ext-names` options for its isolated regression path. Plan check recovers and revalidates these pinned inputs. Without them, historical schema1 raw-record comparison and old plan output remain unchanged.

For supported type1 PERSON records, first/last references at +29/+33 map directly to typed NAME table ordinals. Compare their verified public NAME UIDs and the complete NAME record hash after excluding ONLY its source-local footer ordinal. The normalized PERSON hash is computed on a comparison copy. Both raw source record hashes and original reference values remain in the plan; the native writer receives and preserves its own source references. Common-name and every other PERSON byte remain raw. Equal display text alone never establishes identity; differing UID, text, flags or reference counter still refuses. Unsupported name layouts remain reviews.

The earlier Georg Zellhofer UID5601411 example is now covered: CLASSIC first reference46314 and EXT46315 both resolve to NAMEUID16010040 with identical content. A FICTIONAL20-action/11-operation canonical package including displacement of that profile passed native writing and independent338421PLAYER/wholePEOPLE/relations/manager-confidence/20LANG checks in EACH own source. This supersedes the earlier normalization-PENDING note only for the supported comparison scope; no source database or user career was changed. 73 targeted tests pass. Actual stale-producer, wrong-source and internally hash-rebound but raw-inconsistent NAME reports refuse.

Evidence `runs/MANAGER_NAME_UID_DELIVERY_20261130.json`; actual paired run `runs/manager-name-identity-paired-executor-20261130-a`. Read-only NAME snapshots `runs/x54-name-snapshot-20261130-d` and `runs/x54ext-name-snapshot-20261130-d` use the current producer; old c snapshots remain preserved as historical inputs. SI/new-career/production admission, all STAFF/PERSON coverage, general same-person chronology, foreign-era converter and superleague runtime remain pending. No universal entity matching or CREATE authorization is implied.


## Baseline loan return followed by ownership change - current 30 November

The canonical mixed planner/executor supports `loan-return-transfer` and `loan-return-release`. Both require action_id,uid,expected_owner_uid,expected_loan_record_index,expected_loan_uid,return_date_fm,effective_date_fm; transfer additionally requires target_uid. Add operation and depends_on as for other mixed actions. A negative-one legacy loan UID is allowed ONLY with its exact source-bound row index and PLAYER identity. Require exactly one stored loan,typed original owner/contract/roster,no retirement/reviews/future transfers and a return no earlier than the source loan start. The final change cannot precede the explicit return. Transfer preserves the existing wage,expiry and unknown contract bytes and requires that contract to remain valid at transfer time. Release removes the selected contract and owner roster but keeps an active PLAYER;it is not retirement.

`movement_timeline.py` compiles a validated baseline endOfLoan followed by a transfer/freeTransfer into ONE corresponding native action. Both source dates need explicit real-to-FM mappings. The full source trace remains in the report; this is final-snapshot reconciliation,not native transfer-history import or scheduling. Ownership change while still on loan continues to require an explicit disposition; it is not silently converted to a return. An ended baseline loan plus new final loan and free-agent hiring remain separate open compositions.

Actual FICTIONAL cases: UID128316 loan row6/UID-1 returns then transfers from1300671 to1139;UID133282 row16/UID-1 returns then releases from7521259. Four events become two actions inside a22-action/13-operation package in BOTH ownX54/EXT. Native writes,all338421PLAYER,exact complete PEOPLE composition,owner/roster/full loan table,manager/confidence andall20LANG guards PASS.80 tests pass; direct native wrong-row,return-after-transfer and expired-transfer-contract cases refuse BEFORE output creation. Complete source inventories and current FM are unchanged. Evidence `runs/BASELINE_LOAN_SEQUENCE_DELIVERY_20261130.json`; pair `runs/baseline-loan-paired-executor-20261130-a`. SI/new-career/production and global identity coverage remain pending.


## Source-era initial input compiler - 30 November, partial C04

`season_inputs.py --overview <current club-overview RESULT> --nations <own NATION RESULT> --registry <reviewed53-association registry> --domestic <supplied schema1 domestic data> --draw <supplied schema2 draw data> --bindings <JSON> --output <NEW Workbench/runs folder>` creates CANDIDATE JSON and numeric retention only. The binding JSON explicitly maps "2006" and "2007" to consecutive source seasons such as2006/07 and2007/08;there is no era inference from folder/format or automatic19-year shift. Source files/reports/producer/current club and native NATION/COMP country data are revalidated. Every initial participant/titleholder and every supplied draw row must be source-bound;wrong/missing country or ambiguous TEAM/FAMILY identity requires review.

Both source seasons require complete53country inputs at this stage;automatic missing-table selection is NOT enabled while its separate initial-conversion policy decision is pending. Cup facts/source indexes remain explicit. Coefficients retain exact five-season values and country-floor arithmetic;no values are guessed from reputation. Full source fact values and ALL broader draw rows stay unchanged. Do not prune records merely because they are outside the literal domestic tables;initial cohort coverage can be broader. New schema2domestic/schema3draw candidates carry explicit SourceEra metadata and require a NEW reviewed managed consumer/target. They must not be installed into the existing admitted launcher. Compact UTF8 JSON retains the existing4,000,000byte limit;pretty formatting exceeded it on the real dataset,so the writer uses exact bounded compact bytes instead of increasing the limit or truncating data.

Actual own X54 structural/source-binding probe:24,290type10TEAM rows and53association roles checked;both source seasons retain305/2204draw rows and produce359numeric retention candidates. FirstDraw candidate3,876,937bytes. Source original facts/rows/history/DBs/current FM remain unchanged.39selected tests (10specific new compiler tests) plus actual false-era/missing-coefficient/out-of-source-club refusals pass. Current candidate `runs/source-era-x54-inputs-20261130-c`;earlier a used a pruned technical draft and is explicitly superseded; b is historical before the final pending-gate note. Evidence `runs/SOURCE_ERA_INPUT_COMPILER_DELIVERY_20261130.json`.

This is NOT actual foreign-era sporting-data acceptance or C04 completion. Still required:real foreign facts/era approval or approved missing-table fallback,source senior/association exceptions,small-database/named retention proof,source-bound seed JSON/binary,new versioned readers and exact target input revision,then SI/catalog/package/FM gates. Raw country and matching UID are not universal senior eligibility. Existing current X54 package/catalogue/accepted source directories were not rewritten.


Private source-era consumer: use era_consumer.py build only for isolated compilation; no launcher install or runtime/native-proof admission. See runs/SOURCE_ERA_CONSUMER_DELIVERY_20261130.json. TEAM01 requires source-bound CLUB/TEAM/firstTEAM/type evidence; full table preservation and per-competition eligibility are separate. Unknown identities require review,never name/UID heuristics or silent parent substitution.


Source-era bootstrap: python -B source_era_seed.py --candidate <source-era-candidate/RESULT.json> --profile <exact-reviewed-structural-target.json> --slots <explicit-SLOTS.json> --output <NEW-Workbench/runs/folder>. The declaration contains Schema1,Policy EXPLICIT_TECHNICAL_BOOTSTRAP_SLOTS_V1,matching SourceEra,NativeSeason2006or2007 and3orderedCups with36TeamUids each. This is not a sporting allocation. No default/fallbackclub choices;no autoimport of current modern clubs. Existing runtime proof/target admission cannot be reused for controllere2ebf801. See SOURCE_ERA_SEED_DELIVERY_20261130.json and C06.


C06 prepare: python -B conversion_finalize.py prepare --stage <C05-run> --baseline <source-relation-export> --seed-report <seed-run/RESULT.json> --consumer <SOURCE_ERA_SEED_DELIVERY.json> --output <NEW-runs/review>. Open/save/close ONLY the produced separate copy in SI. A later post-si --review <REVIEW.json> --confirmation <actual-user-bound-confirmation.json> --output <NEW-runs/readback> does not infer SI acceptance from timestamps or hashes. Record USER confirmation only after a real explicit reply;never synthesize it to unblock a test. Its schema1 fields are action SI_EDITOR_OPEN_SAVE_CLOSE_CONFIRMED,actor USER,database,confirmed_files exact current inventory,statement. Post-SI full native flow remains unexecuted until that reply. Never substitute original SERVER hash for final canonical inventory-world hash.

Owned runtime pair: python -B runtime_pair_checks.py --consumer <SOURCE_ERA_SEED_DELIVERY.json> --profile <exact-original-structural-profile> --output <NEW-runs/pair>. Pinned baseline native/objects and reviewed compiler required;fresh controlled tests generate a new proof. This is NOT permission to add it to active target/catalog,launch FM or claim actual game cash/FX. Keep old proof and all failed outputs.


## C06 portable runtime inputs - owned closure proof, 30 November 2026

`conversion_bundle.py prepare --review <REVIEW.json> --runtime-pair <RESULT.json> --output <NEW-runs-folder>` copies the exact sixteen runtime roles and two managed dependency manifests into a relative-path payload; `verify --bundle <folder>` rechecks its complete nineteen-file inventory. Current output: `runs/source-era-runtime-inputs-20261130-c`. The 57,463,207-byte payload deliberately has no launcher apphost, outer catalog/package, INI or final database. Game PE remains opaque `images/fm.exe.image`; candidate world identity stays null and admission flags false. Original source hash and two explicit season mappings remain distinct from the future final database inventory identity.

Evidence `runs/CONVERSION_RUNTIME_BUNDLE_DELIVERY_20261130.json`: real complete controller e2ebf801/native3f174909 reader checks PASS77 after relocation with deliberately unavailable original paths; seven independent corruption refusals;55targeted Python tests. Actual XML for all three cups matches the effective members of comps.efa byte-for-byte. Fresh exact owned runtime proof is copied unchanged, not rewritten to fit a new pair. New source-era fingerprint binds all sixteen input hashes and source identity/mappings independently of folder location; it is NOT registered in the existing target matrix or admitted to a launcher. Fixture108clubs/396matches is a technical bootstrap, not proof of actual allocation or engine simulation.

Both original CLASSIC41/EXT40-file inventories, old C05copy45files and all sixteen old target artifacts/matrix remain exact. Actual SI reply/post-SI readback, full owned game assets, stock-resource prerequisite, final metadata/world/catalog/deployment, foreign sporting facts/TEAM01 and FM acceptance remain pending. No game process, memory, current career or accepted source was accessed or modified. The full A/B/C/D goal remains active.


## TEAM01 shared evidence model and diagnostic preview - 30 November 2026

`python -B team_identity.py --overview <source-bound-club-overview/RESULT.json> --output <NEW-runs-folder>` independently reads typed CLIENT FAMILY identities and exact TEAM tag/footer/FAMILY fields. Current reports: `runs/x54-team-identity-20261130-a/RESULT.json` and `runs/x54ext-team-identity-20261130-a/RESULT.json`. Both contain24290equal model rows;23590have exact tail-to-FAMILY evidence and700use unadmitted legacy fallbacks. Equal TEAM/FAMILY UIDs and DAT tag10 NEVER prove the CLUB first-TEAM relation or runtime type0. All source rows therefore retain unknown UEFA eligibility. These are evidence gaps,not duplicate clubs or permission to change identities.

The shared model keeps exact TEAM UID,CLUB UID,firstTEAM UID,relationship,native runtime type,file record tag and eligibility separate. It can represent several TEAMs of one CLUB,first TEAMs with excluded nonzero types,and missing parent evidence. It does not name arbitrary nonzero types as reserves/youth. Complete-table annotation preserves every original row,key and order;no parent substitution. Unknown/conflicting evidence remains explicit review.

`queue_view.py --queue <queue> --relations <relations.sqlite> --as-of <FM-date> --teams <source-team-report/RESULT.json>` adds optional diagnostics to the existing async relation preview. Revalidates exact source files and independently rebuilds model rows before use. Owner and actual roster remain separate. Default path unchanged;no UID assignment,transfer approval or native write follows from viewing diagnostics. One actual Kevin preview including full verification took2.4288s;this is not a general performance benchmark. Hidden GUI display passed without approving an operation.

Evidence `runs/TEAM_IDENTITY_DELIVERY_20261130.json`:14targeted unit/GUI/index tests;three actual source/forgery/producer refusals. Archived2009runtime capture,not active FM,projects16972first-team and23883nonqualifying canonical rows. Actual complete production reader agrees on all40855rows and72sporting rows in5tables;managed check count40935. Belarus7483354retains16rows including1800260030/nativeType3 at key15,ineligible,no invented parent. Independent managed tests refuse promoting that team and truncating its table. All source inventories and old16input target/matrix unchanged.

TEAM01 remains PARTIAL. Source DAT firstTEAM/type semantics,700tail variants,TEAM record kinds outside current type10 reader,and consumer wiring to targets/EXT/superleagues remain open.24internal source record gaps start with tag11;their category and general parser are NOT proved here. Do not join frozen-runtime pointers/types into a different database/world. Current runtime/launcher and user career were untouched.


## Session checkpoint: structured TEAM tail readback - 30 November 2026

New `team_tail.py` parses the entire bounded tail after the native roster: opaque count/list,preserved21byteprefix,StoredTeamKind byte,three preserved bytes,typed FAMILY index,two optional terminated UTF16names and their opaque bytes. Whole encode/decode inverse must reproduce every byte;unknown fields remain opaque. Family is located by sequential parsing,not footer-14 or a marker search. Full names and short names can move the reference relative to the footer. The initial fixed-FF-marker hypothesis was rejected: its third byte varies in880source rows. No such constant is required;the two preceding zero bytes remain an explicit supported-layout guard.

BOTH own sources pass24290complete tails and24168typed CLIENT FAMILY records. Independent .NETreadback:194083checks EACH;701custom-named TEAM records. Common fields and full tail hashes/bytes agree between sources;physical offsets remain source-specific. All24290TEAM->FAMILY links are now resolved in reports `runs/x54-team-identity-20261130-b/RESULT.json` and `runs/x54ext-team-identity-20261130-b/RESULT.json`. This supersedes the earlier700fallback-PENDING conclusion for this source-link scope only. Old reports-a are retained history and fail the updated producer guard as expected.

Four old legacy candidates disagree: TEAM138025->FAMILY19330/CLUB16009249,5723682->1394/CLUB1848,7485610->3392/CLUB130875,23020273->15142/CLUB7400958. These are read corrections from exact raw fields,not changed club identities,merges or database edits. Name overrides are preserved and shown separately from the linked club label. StoredTeamKind values are recorded numerically;neither firstTEAM membership nor runtime type/UEFA eligibility is inferred. FirstTEAM/type remains unknown for DAT model rows.

Evidence `runs/TEAM_TAIL_READBACK_DELIVERY_20261130.json`;18targeted tests passed,including malformed boundaries,unicode/astral names,variable lengths and opaque-byte roundtrips. Current code does NOT yet replace legacy GetNativeClubContractReference in native ExportRelations/writer. Fresh optional-GUI/forgery integration under the new parser remains pending;prior-a GUI evidence is historical. Both41/40source inventories and old16target artifacts/matrix are unchanged. No current FM/process access or database write. User requested end of session: save checkpoint and PAUSE the continuous goal;do not resume automatically. SI reply/postSI finalization and all remaining A/B/C/D requirements remain pending.


## TEAM01 shared source model and guarded superleague preparation - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/TEAM_SHARED_SOURCE_MODEL_DELIVERY_20261201.json`. Current source reports are `runs/team-shared-model-20261201-b/{CLASSIC,EXT}-teams/RESULT.json` (schema2); current complete list reports are matching `{CLASSIC,EXT}-lists/RESULT.json`. Older source reports are preserved history, but updated producer/schema guards refuse them. Regenerate from the unchanged, verified overview; never rewrite pins to make old evidence appear current.

`team_identity.py` now carries a separate SourceStructure on every supported TEAM: exact recorded first UID/index,position,FIRST_TEAM/NON_FIRST_TEAM and signed serialized native-type field. All24290TEAMs per own source are accounted for:23586first,704nonfirst;582CLUB lists remain empty. Top-level runtime fields and UEFA eligibility remain unknown,not silently populated from source facts. Source relation and observed runtime world remain distinct. Complete sporting tables still retain canonical rows without parent replacement. No new native function/address or runtime fact is asserted;existing source serializer mapC7D4A0/C6F330/C6F8C0 and pinned EXE157f484b remain the evidence baseline.

The async UID preview displays these source facts alongside contract owner and playing roster. Real Kevin1616002232 display passed without assigning a UID or approving a transfer. Process cache stores immutable serialized results,maximum two entries of32MiB each,under a lock. Every lookup still checks actual source inventories,overview/native report and parser pins before cache use. Caller mutation cannot poison it. Actual cold source reads5.3868/5.7436s;warm authenticated model loads0.9313/0.9339s;this is a tool lookup measurement,not FM simulation speed. Eight real forged-report/cache refusals cover wrong first,forged runtime eligibility,missing rows,wrong source,old schema,old producer,and changed source/native report even with a warm cache.

`source_team_gate.py` is the shared source-only candidate check. It keeps requested order and all requested identities,reports nonfirst/nonzero/unknown cases separately,and never substitutes a parent or labels runtime eligibility approved. New `superleague_pilot.py` drafts require `--teams <current-schema2-report>`;`superleague_native.prepare` independently restores and compares that gate before preparing buffers. The approved20club list is unchanged and passes in BOTH own sources. Actual secondary/missing UIDs and old unguarded draft refuse. All three prepared native buffers exactly match the previously independently checked technical superleague copy;no new database copy was written for this delivery. Historical proposal/identity review alone is still not native-write admission.

Validation:43targeted tests,hidden async GUI,eight model/cache refusals,five actual pilot-gate refusals,and266346independent .NET complete list/suffix checks EACH. Protected CLASSIC41/EXT40files,eight original legacy-code files,and16existing target inputs plus matrix remain exact. No FM/process/memory/save/launcher access,no accepted-source edits,no deletion,release or merge. Catalogue61components. Full continuous goal ACTIVE and incomplete.

Still pending:remaining source-target/transfer/EXT/retention consumers,TEAM serialization kinds outside the supported source set,source-to-initial-runtime/retention correspondence,global PERSON/chronology coverage,C06 actual SI confirmation/post-SI/final package,and D05 exclusively-superleague init/reset/load/activity. This delivery does not claim general runtime eligibility or a playable superleague.

Current pilot CLI: `python -B superleague_pilot.py --overview <approved-overview-folder> --source-audit <typed-audit.json> --competition-uid <unoccupied-UID> --teams <schema2-source-model/RESULT.json> --output <NEW-runs-folder>`. Native preparation refuses an old draft without the rebuilt source gate. Both remain technical,not installable or runtime-approved.


## TEAM01 converter source-gate integration - 1 December 2026

Current scoped evidence:`FM08-Database-Workbench/runs/CONVERTER_TEAM_SOURCE_GATE_DELIVERY_20261201.json`;operator contract and limits:`TEAM_SOURCE_CONSUMERS_20261201.md`. season_inputs now requires the same-source schema2 TEAM model and records seven named/hash-bound input roles in candidate report schema2. Full canonical domestic tables retain NON_FIRST_TEAM identities and positions;source-only titleholder/108technical-slot qualification is separate. source_era_seed independently rebuilds the compiler inputs/outputs;C06 checked_seed restores its matching source gate before finalization. No new engine address/runtime fact is claimed;source serializers and source-vs-runtime distinction remain as mapped in prior TEAM01 evidence.

Both own source candidates preserve source facts and359retention candidates. Four seeds(native2006/2007 xCLASSIC/EXT) preserve108clubs/396fixtures/8256native bytes.84targeted tests and four independent existing-controller checks(each245/15negative) PASS;three actual candidate andsix C06 forgery/refusal checks PASS. Separate EXT technical slots bind its own original source,never rewrite frozen CLASSIC bindings. Source41/40,eightlegacy files,16oldtarget inputs+matrix unchanged;no FM/DB/launcher access. Transfer destinations and initial-runtime/other-kind/retention gates remain open. Changed producers require a fresh guarded C06 consumer/review;old pending proof is historical,not re-admitted. Full goal ACTIVE.

Current source-era compiler CLI requires `--teams <current-schema2-source-model/RESULT.json>`. Use the seven named roles in candidate report schema2;do not rely on dictionary order. New separate technical slots must bind the matching original source identity. See `../FmLauncher/documentation/TEAM_SOURCE_CONSUMERS_20261201.md` for current paths and the C06 review requirement.


## TEAM01 common mixed destination source gate - 1 December 2026

Actual delivery:`FM08-Database-Workbench/runs/TRANSFER_TEAM_SOURCE_GATE_DELIVERY_20261201.json`;details/operator contract:`TEAM_SOURCE_CONSUMERS_20261201.md`. transfer_team_gate.py binds ordered owner/borrower/manager destinations to both exact own source models. batch_plan/check/execute require and restore evidence;native MixedBatch independently validates complete typed CLIENT FAMILY and chained SERVER FAMILY suffix/order/known TEAM references before enforcing source slot-zero/type0 for new targets. Existing source serialization map is reused;no new engine address or live runtime claim. Nonfirst/unknown cases require review,never parent replacement.

Actual pair22actions/13ops EACH passes independent338421PLAYER readback;four resulting DATs are byte-identical to prior checked fixture.27actual-final-writer checks,134targeted tests andsix direct pre-output refusalsPASS. Dispatcher2MiB/operation32MiB mismatch corrected to existing bounded32MiB;common mixed plan parsed once. Bounded immutable frame cache revalidates source/model/code first;cold13.4038s/warm1.4818s is source-binding-only. Full paired regression278.982s,not game simulation/production throughput. Accepted41/40sources,8legacyfiles,16targetinputs+matrix exact;no FM/launcher/save access. Preserved standalone legacy/probe paths are not newly admitted;otherTEAM/initialruntime/retention,C06actualSI/finalpackage,D05activity remain. Full goal ACTIVE.

Current mixed planner additions: `--classic-teams <CLASSIC-source-model/RESULT.json> --ext-teams <EXT-source-model/RESULT.json>` whenever new destinations occur. Use `batch_plan.py prepare/check` then `batch_execute.py`;do not substitute an old standalone fixture writer. New target nonfirst/unknown cases need an explicit real decision;never change the requested UID to its parent. Source model and full table preservation are not live sporting approval.


## C06 fresh source gates and actual SI review - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/C06_SOURCE_GATES_SI_DELIVERY_20261201.json`; run `runs/c06-source-gates-20261201-a`. Fresh C05 stage/readback preserves all protected exports and all four DATs are byte-identical to the earlier technical copy. `consumer_closure.py` restores all nine producer pins while allowing only the two reviewed Python seed-producer changes; compiled full controller remains e2ebf801fd6be58705467ad87a2066e2cf8f71a9d557de2ded2df7ed0899eb44. Four new managed seed checks each pass245checks/15negative cases. Historical unchanged-controller save/read regressions are hash-verified reused evidence, not fresh FM tests.

The USER copied WorkbenchConvertedEXT into the normal folder `J:/FM08dev/Dane/db/WorkbenchConvertedEXT`, then explicitly confirmed SI open/save and editor close. `review_location.py` writes only a new review report binding this exact requested path to the unchanged original review/source/seed/controller; it does not copy/edit databases or infer SI acceptance from hashes. Current review: `runs/c06-source-gates-20261201-a/review-normal-db/REVIEW.json`. Actual user declaration: `USER_SI_CONFIRMATION.json` in the same run root. Original isolated review stays unchanged. Native post-SI structural checks pass all24290TEAM,230NATION,stage labels,20language competition labels and domestic roles.

FULL identity bridge remains HELD: six protected CSVs are identical; among338421PLAYER rows only UID7740741 has a displayed FirstName change Vugar->Elcin (Unicode spelling recorded in JSON). It was already REVIEW_MISSING_NAME_REFS. Independent three complete NAME-table readbacks show the same352658UID/text/reference-count entries before/after, with SI reordering3259/2158/333rows across the three tables. Exact legacy fallback reproduction uses unchanged PEOPLE offset10698560/index46870 but resolves different first-NAME records after reordering. This proves unstable heuristic display, not a trusted actual first-name change or completed global PERSON layout. Do not silently whitelist this UID, rewrite the person, accept the CSV difference or claim final conversion-ready. Preserve failed post-si-native output and all diagnostics. Next: correct/independently resolve untrusted NAME display comparison, then rerun the complete identity bridge with current producer evidence.

24targeted tests PASS. Protected CLASSIC41/EXT40files,eight legacy sources,16oldruntime inputs+matrix,original C05/private review remain exact. Tools made zero writes to the user-copy database and did not access current FM/process/save/launcher. New code/catalogue64components;full goal ACTIVE. Portable final metadata/world binding,runtime pair/catalog admission,actual foreign-source facts,otherTEAM/runtime retention and only-superleague D05 remain open. No new engine addresses are inferred;existing source-vs-runtime map applies.


## Confirmed NAME export and actual post-SI identity bridge - 1 December 2026

Current evidence: `FM08-Database-Workbench/runs/CONFIRMED_NAME_EXPORT_POST_SI_DELIVERY_20261201.json`; run `runs/name-readback-fix-20261201-a`. This supersedes only the HELD identity status in the earlier C06 SI delivery; all original reports and failed attempts remain preserved. `native/ExportPlayers.cs` now exports first/last text only from an available native reference. Missing/out-of-range/unlocated references export empty text instead of retaining the legacy scan's guessed name. NameStatus remains REVIEW_MISSING_NAME_REFS, so UID queue/registry/write review guards do not become permissive. No UID-specific exception, person edit or data whitelist was added. The optional/variable full PERSON NAME layout is not declared complete.

Actual current reader checks:26 reflection checks against the compiled final read-only binary. Both own sources still contain338421PLAYER rows;1508 previously unconfirmed display rows lose guessed text (1492first-name fields,69surname fields;some overlap). All other columns and six relation CSVs are exact. UID7740741 now has empty unconfirmed first name and confirmed surname/common name Ispriyanto in both branches and after SI. All seven protected post-SI CSVs match the newly read CLASSIC baseline exactly;the previous CLASSIC/EXT displayed-name difference was a parser artifact,not permission to modify database identities. New hash-bound player/relation indexes are in the same run root for each branch.

Fresh C05 stage/readback again preserves all native buffers and protected fields. Current club overviews and schema2 TEAM models are regenerated in the run root;all24290model rows EACH match the previous source facts exactly. The compiler correctly refused an old overview's binary pin after the reader build changed;fresh candidates/four native2006/2007seeds replace that lineage without editing frozen pins. All candidate payloads and seed JSON/binary bytes remain exact to their preceding verified versions. Four actual managed checks pass245checks/15negative cases EACH against the unchanged e2ebf801 controller.76targeted Python tests PASS (indexes,queue,registry,relations,conversion,source gates,batch plan).

Current actual SI review: `runs/name-readback-fix-20261201-a/current-normal-review/REVIEW.json`; full post-SI result: `post-si-native/RESULT.json`. The USER's existing open/save/close declaration was reused ONLY after proving the exact45file inventory is still unchanged;no new editor action was invented or requested. Both full PLAYER/relations and COMP/STAGE/20LANG/NATION/domestic readbacks PASS. Original source SERVER identity and final current world inventory remain distinct: current post-SI world hash94c46f925121cb8c4095363a02bd0eddfa3685c6f7cd4a2a308477500a4605cb is the canonical all-file inventory,not SERVER hash. Inventory artifact is outside the database. Source-era policy/history unchanged;no native/game address or new runtime fact inferred.

CLASSIC41/EXT40files,eight legacy sources,16oldruntime artifacts+matrix,and original C05/private review copies are unchanged. Tools wrote zero bytes into the USER's normal-folder SI copy and did not access current FM/process/save/launcher. SI format/readback gate is accepted for this exact snapshot;runtime/catalog/conversion-ready remain FALSE. Fresh compiled writer regression/remaining standalone and same-person coverage,final portable metadata/new target admission,foreign-era facts,otherTEAM/runtime retention and D05 only-superleague activity remain open. Full goal ACTIVE.


## C06 final metadata copy and database/runtime binding - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/CONVERSION_FINAL_DATABASE_BINDING_DELIVERY_20261201.json`. New `conversion_database.py prepare/verify` restores the actual USER-confirmed post-SI review, original/current source and producer pins, complete current reader exports, COMP/STAGE/20LANG/NATION/domestic readbacks, and source-era seed/controller evidence before copying. Output is new `runs/conversion-final-database-20261201-a/database/WorkbenchConvertedEXT`:46files. Native DAT/history/directives/XML are byte-identical to the reviewed SI input. Three old root metadata files are copied under `_workbench_conversion_provenance/SI_INPUT/`;new explicit root manifest declares SI verified but runtime/catalog pending. No source file was deleted, moved or rewritten. Metadata is frozen first;canonical DATABASE_INPUT.json stays OUTSIDE the database,avoiding self-hashing or stale root checksum claims.

Three identities are deliberately distinct: ORIGINAL source SERVER9948ec2ff92f9f517065b632697e8f3992ad9d03a748cb76d90508210a61679a;post-SI canonical inventory94c46f925121cb8c4095363a02bd0eddfa3685c6f7cd4a2a308477500a4605cb;final metadata-copy canonical inventorya3be0e4a573526b843fd99c1bf70d45f5f3a8ae73706efe7a5e39f9ce1b0d48b. Original SourceEra binding remains original SERVER;new DatabaseSourceSha256 is final ALL-file canonical inventory. This defines a NEW world,never rebinding existing paid/frozen companions. WindowsPath ordering and legacy canonical JSON semantics are reused unchanged.

Fresh owned runtime pair: `runs/conversion-final-runtime-pair-20261201-a/RESULT.json`,unchanged full controllere2ebf801/native3f174909. Actual native checks83stage/1150scope/2115finance pass;managed approved-policy/money/save barriers also pass with their existing exact pair checks. New relative16role input bundle `runs/conversion-final-runtime-inputs-20261201-a` passes77checks with the actual controller. These are OWNED protocol/mock checks,not an FM process/interprocess/cash test.

New `conversion_binding.py prepare/verify` physically copies that finalized database and runtime input bundle into `runs/conversion-final-binding-20261201-a`. The binding manifest uses contained relative paths and a deterministic candidate target revision bound to SourceEra,final world hash and all runtime rules/input hashes. Candidate revision is UEFA_SOURCE_ERA_V1_ab6395dbe39e7e682db41b5071e20919b7f81f89a421b4c603b7cdee75740dc2. It is NOT inserted into protected config/uefa_targets.json or any active launcher/catalog. Runtime Game remains an opaque .image and no active apphost/catalog is exposed.

Independent managed `FinalDatabaseBindingChecks.cs`,compiled against the actual complete controller,passes156checks plus2negative cases on the copied bundle: all46DB files and16runtime inputs match,original source-era datasets/bootstrap pair,technical396fixture/108club graph uses final UefaWorldKey.DatabaseSha256,and actual UefaDomainCodec Encode/Decode roundtrip preserves it. Decoding against ORIGINAL SERVER as world hash and using FINAL inventory as source-era hash are both refused. Data loads resolve copied paths rather than original inputs. This tests schema-owned managed state,not native FM world registration or an existing .fm/.uefa career restore. No native DLL is loaded by these managed checks;separate owned native checks execute their own test harnesses.

86targeted Python tests PASS,including stale/technical SI declaration refusal,nonowned output refusal,metadata/native/inventory/admission/era/destination tampering and source/world/revision separation. Actual copied bytes and manifests pass independent verification. Protected CLASSIC41/EXT40files,eight legacy sources,16oldruntime artifacts+matrix,and the USER45file SI copy remain unchanged. Current career/process/save/launcher not accessed. Catalogue66components. Full tooling goal ACTIVE;runtime/catalog/conversion-ready remain FALSE until full owned game assets/stock-game prerequisite,new exact target/catalog/private deployment and FM acceptance. Foreign facts/TEAM runtime-retention,remaining writer/globalPERSON/same-person cases and only-superleague D05 remain open.


New C06 commands (all outputs NEW under Workbench/runs):

`python -B conversion_database.py prepare --post-si <actual-post-SI/RESULT.json> --confirmation <actual-USER-ack.json> --output <NEW-final-copy>`

`python -B conversion_database.py verify --folder <final-copy>`

`python -B conversion_binding.py prepare --final-database <final-copy> --runtime-bundle <verified-relative-runtime-inputs> --output <NEW-binding-copy>`

`python -B conversion_binding.py verify --folder <binding-copy>`

Do not pass BINDING.json as a game deployment or mark its candidate revision compatible in the protected target matrix. C06 still needs full assets,exact new runtime/catalog admission and actual FM tests. The copied old metadata is historical;the current root manifest and external inventory are the new candidate's facts.


## C06 full game footprint, catalog and existing GUI entry - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/CONVERSION_ASSETS_CATALOG_GUI_DELIVERY_20261201.json`. `conversion_assets.py prepare/verify` copied590files EACH for modern and stock modes to `runs/conversion-full-game-assets-20261201-a/{modern,stock}-game`,2062490980bytes combined. The modern footprint is the exact reviewed runtime game relative file set. Stock reads those same required relative paths from the supplied original installation root;it never recursively copies the whole development workspace or unrelated files. Both EXEs match157f484b;modern update-EFA matches the16role binding. Stock base/update-EFA match preserved original hashes and independent archive counts15/7. This is the reviewed game footprint,not a promise to bundle unrelated optional graphics or operating-system runtimes. All mapped source files are rehashed after copy and stay unchanged.

`conversion_catalog.py prepare/verify` creates a schema2 CANDIDATE catalog with one explicit46file EXT identity,exact current rules digest,and an explicit modern-only directory. Output `runs/conversion-catalog-20261201-a/database-catalog.candidate.json` is not an active package/catalog or protected target-matrix update. Actual compiled controller `GameDatabaseCatalog.Read` checks4positive cases/3negative cases: ON selects only the exact converted EXT path;OFF returns a modern-only DENY selection (`ExcludeMatches=true`) rather than a classic allow-list. Wrong catalog hash,wrong rules and changed file hash refuse ON;the changed EXT file hash does not block OFF. This validates the owned catalog/filter contract,not native FM picker UI enumeration.

Correction to the initial GUI-entry assumption: ec.recipe already selects `/target:winexe` and `/main:FmLauncher.Program`. The attempted alternate-entry preparation refused BEFORE producing a new controller. Its original proposal source is retained under `runs/conversion-gui-entrypoint-20261201-a/before`. `source_era_gui.py` now INSPECTS/reuses the existing reviewed controller;it does not rebuild or switch its entry point. Independent `GuiEntryChecks.cs` confirms5actual CLR metadata conditions: Program.Main,static,STAThread,and string[] signature. Main was NOT invoked,no form opened. Existing helper hash remains e2ebf801fd6be58705467ad87a2066e2cf8f71a9d557de2ded2df7ed0899eb44;all previous source-era/native-policy proofs remain unchanged. `UefaPrivateProgram.Main` is a diagnostic route present in the assembly,not this assembly's selected entry point. No new native address/runtime FM behavior is inferred.

92targeted Python tests PASS. New standalone game copies/catalog candidates/GUI metadata checks preserve protected CLASSIC41/EXT40files,eight legacy sources,16oldruntime artifacts+matrix,and the USER45file SI copy. Current career/process/save/launcher not accessed or started;no source edits/deletion. Catalogue69components. Full tooling goal ACTIVE. NEXT assemble the full game copies,converted database,current runtime/helper/apphost/deployment/catalog and isolated compatible INI into ONE private test package;perform package/preflight/relocation/ON-OFF checks before requesting any FM test. Source-era exact target admission and actual own-source C07 FM tests,foreign sporting facts,otherTEAM/runtime retention,remaining writer/globalPERSON/same-person cases and only-superleague D05 remain open.


New commands (NEW outputs under Workbench/runs only):

`python -B conversion_assets.py prepare --binding-folder <verified-binding> --modern-source <reviewed-game-root> --stock-source <original-install-root> --output <NEW-assets>`

`python -B conversion_catalog.py prepare --binding-folder <verified-binding> --output <NEW-catalog-candidate>`

`python -B source_era_gui.py --consumer <reviewed-consumer/RESULT.json> --output <NEW-entrypoint-report>`

Each copier has a verify subcommand. GUI inspector never invokes Main. Do not copy candidate files over current launcher inputs or ask the USER to close the ongoing career until the separate assembled package and its startup checks are actually ready.


## Current historical duplicate guard

Canonical queue/reuse/batch entry points now require the source-bound policy for the four approved Olmo/Zabarnyi/Muniz/Danso pairs. Keep rejected profiles visible,but refuse selection or non-retirement PLAYER edits. Explicit retained selection is still required. Regenerate stale queues/plans;never edit pins to force them through. New sources require reviewed rebinding,foreign lineages never inherit these UID decisions. Other historical decisions/generalPERSON/CREATE/legacy direct helpers remain pending. See ../FmLauncher/documentation/DATABASE_HISTORICAL_DUPLICATE_GUARD_20261201.md and runs/HISTORICAL_DUPLICATE_GUARD_DELIVERY_20261201.json.


## Current135 historical PLAYER decisions

Use the canonical queue/reuse/batch guard with the current source-bound config.134 pairs confirmed;Johan Arath Yilmaz pair83 is held on BOTH endpoints for missing native NAME references. Never bypass that state with a UID/name whitelist. Six archived approvals/reviews are hash-checked;old129candidate labels require the exact parent user approval. Other entity/globalPERSON/CREATE/directlegacy paths remain pending. See runs/HISTORICAL_DUPLICATE_IMPORT_DELIVERY_20261201.json and ../FmLauncher/documentation/DATABASE_HISTORICAL_DUPLICATE_GUARD_20261201.md.


## Explicit identity correction

Use a fresh queue with an explicit replacement UID,then identity_registry.py revise with expected old UID,reason,actor and evidence. Ordinary collect still refuses a conflicting mapping. Preserve prior queue/registry files;do not alter their pins. Queue and registry outputs must stay outside native sources. Current135historical guards remain mandatory. See ../FmLauncher/documentation/DATABASE_IDENTITY_REGISTRY_REVISION_20261201.md and runs/IDENTITY_REGISTRY_REVISION_DELIVERY_20261201.json.


## D05 two original bootstrap paths — 1 December 2026

New-career edge0046DDF1 passes ECX01B1FAB0,arg1=0,arg2=1; archive edgeDA19B4 passes manager-this,arg1=1,second LOW BYTE version>=100 (upper bytes preserved,meaning unknown). Exact native DA17DD gate registers for the new path and skips the load path.112 owned x86 checks,12 Python tests and9 direct compiled raw-input refusals PASS. The actual DA12F0 body/allocator/resolver and FM are not executed. This narrows the old flag-unknown statement only for these two checked direct callers; it does not establish a complete lifecycle adapter or group map. Source41/40,legacy8,runtime16+matrix,userSI45 exact. See SUPERLEAGUE_BOOTSTRAP_ABI_20261201.md and runs/SUPERLEAGUE_BOOTSTRAP_ABI_DELIVERY_20261201.json. Goal ACTIVE; global suppression/map/host/5-12-3/TV-save acceptance remain pending. Initial /WX comparison failure retained and corrected without weakening warnings.


## Bounded master group decoder — 1 December 2026

`superleague_group_map.snapshot` now decodes the complete master BYTE-list through a caller-owned reader. It opens no process and installs no hooks. It authenticates the unchanged executable plus nine exact original layout instructions, checks the BYTE getter and all accessed RTTI against the pinned image, bounds count/regions/bytes, preserves original list order, verifies group vtable/kind/ordinal, typed NATION/CONTINENT owners and their separate backlinks, and rejects duplicate pointers/owners/shared kinds or incomplete initial shared groups. A country's continent reference is checked against NATION+C8;it must not replace the continent's own group backlink. All captured regions and the caller-owned world generation are checked again before returning. There is no persistent cache or automatic native callback invocation.

Ten tests pass on a synthetic 11-group memory fixture using the original EXE's real RTTI/getter bytes. Tests reject stale/changing generations, zero/negative counts,null/duplicate pointers,bad vtables/ordinals/kinds,wrong owner types/backlinks/UIDs,changed memory,image tampering and incomplete shared groups. Nine guarded native field operands are independently authenticated,not inferred solely from decompiler signatures. These are decoder tests,NOT observation of a live FM master map. The generation source remains the caller's responsibility;no lifecycle owner/refusal transport/policy adapter or global suppression is installed. No FM access under this delivery. Protected source41/40,legacy8,runtime16+matrix,userSI45 unchanged.

Evidence: `FM08-Database-Workbench/runs/SUPERLEAGUE_GROUP_MAP_DECODER_DELIVERY_20261201.json`. Next controlled group-map acceptance and coherent creation/reset/load/seeding/callup adaptation;do not claim a ready superleague runtime.


## D05 registration owner — 1 December 2026

New native owner copies a validated pointer map,binds world digest/monotonic generation,and retires old maps only after leased host callbacks finish. Unknown/stale acquisitions,foreign/duplicate/malformed releases,and counter/capacity overflow refuse. Nonblocking DRAINING requires the future native adapter to stop world destruction;the core does not install that adapter. Final -d24,236 assertions:8stressworkers/8000callbacks plus1separate heldworker/callback.2Python output guards PASS. Existing registration filter/protected41/40,8legacy,16roles+matrix,userSI45 exact. OFF/unrelatedkeys remain native. No FM/game/career access under tooling delivery. See SUPERLEAGUE_REGISTRATION_OWNER_20261201.md and runs/SUPERLEAGUE_REGISTRATION_OWNER_DELIVERY_20261201.json. Global creation/reset/load/seeding/callup suppression,hold transport,live map/host admission and actual5-12-3/TV-save acceptance remain pending;fullgoal ACTIVE.


## Master map observed in existing UEFA career — 1 December2026

A bounded passive read of paused PID24216 on6June2008 now validates the decoder against the actual master RULE_GROUP_MANAGER:61 ordered groups,51 country groups,native world_epoch2. The snapshot rechecks every captured region and generation. It makes602 ReadProcessMemory calls for13,196bytes;no native functions,injection,suspension,hooks or writes. The existing pinned f797 module and its matching build map locate the native runtime epoch. The world tag combines previously authenticated C career context and deployment world hash;this is diagnostic context,not new source/package admission. All pointers belong ONLY to this process/epoch and must never be copied into another source/world or persisted as reusable policy pointers.

The first real capture correctly refused an overly broad160-byte RTTI window comparison. Root evidence shows the exact `.?AVSTREAMABLE@@` name is17bytes including NUL;differences are at offsets80..83,absolute0187F8B8,OUTSIDE that name. Their writer/meaning is unproven;do not invent a type_info-cache repair. The current decoder validates each exact NUL-terminated name and structural RTTI fields against the pinned EXE without comparing neighboring mutable image data. Getter and name tampering still refuse. The synthetic reader now overlays partial image patches correctly;11tests pass including the actual overlapping-window pattern. The original shared read_annual_inputs.py remains unchanged. One initial new test had an incomplete four-byte name fixture and refused as unreadable;the complete name-tamper fixture and overlap behavior are checked in final3448ab.

Final live evidence: runs/superleague-master-live-diagnostic-20261201T194620110325Z/RESULT.json. Earlier refusal and preliminary live read retained. New delivery: runs/SUPERLEAGUE_MASTER_MAP_LIVE_DELIVERY_20261201.json. Old10-test decoder delivery retains its original source pins and is historical;do not rewrite those pins to current code.

This accepts decoder behavior on ONE existing UEFA world. It does NOT accept the separate superleague source/host,create/reset/load/seeding/callup hooks or native hold transport. The registration owner remains an owned-process core. Protected source41/40,8legacy,16runtime+matrix,userSI45 rehash exact. The user's awards UI test remains paused/pending;no career controls were changed.


## D05 captured map/owner bridge — 1 December2026

Full61group captured numeric values pass owned x86 owner integration for ALL51hypothetical country hosts:7,621 assertions/153 OWN callbacks;captured pointers never dereferenced. Owner generation1 deliberately distinct from observed FM epoch2.7Python tests and12direct compiled malformed-payload refusals PASS. TESTONLY fixture,not FM payload/host approval. Protected41/40,8legacy,16roles+matrix,userSI45 exact. See SUPERLEAGUE_MAP_OWNER_BRIDGE_20261201.md and runs/SUPERLEAGUE_MAP_OWNER_BRIDGE_DELIVERY_20261201.json. Native lifecycle/hold adapter and global suppression remain pending;full tooling goal ACTIVE.


## D05 inactive empty-group initialization ? 1 December2026

Original D68CB0 510bytes executed in an owned x86 harness:225 checks/26cases,5Python tests and7direct compiled malformed-input refusals PASS. Original method is thiscall RET4 with boolean result in AL;upper EAX is not normalized. Active byte+14=0 AND signed count+8=0 safely bypass the creation/resolver callouts in this tested path. Owned string-helper stubs and owned SEH handler mean native helper semantics/exception handling are not validated. Raw manager callers D9D43A/D9DB9A independently confirm active-byte guards;they ignore the returned AL. No flag changes,hooks or competition suppression were installed. A country-host callback could still create old host cups:per-COMP host selection plus coordinated reset/load/seeding/callup remain necessary.

Evidence:runs/SUPERLEAGUE_EMPTY_GROUP_ABI_DELIVERY_20261201.json and mirrored SUPERLEAGUE_EMPTY_GROUP_ABI_20261201.md. Protected41/40source files,8legacy sources,16runtime roles+matrix and45user-SI files unchanged. Catalogue79;full goal ACTIVE,not ready for an only-superleague FM career.


## D05 original reset/seeding ABI ? 1 December2026

New owned x86 harness executes original E47D20 dispatch,its D63370 mode getter,DAEB50 owner getter and D69D74 reset-caller edge.20,749 assertions/4,096cases,5Python guards and8direct compiled malformed-input refusals PASS. Native caller loads manager from01B1FAB8,obtains owner+5F4 and calls E47D20 with THAT owner in ECX and group on stack;E47D20 RET4. The frozen decompiler's one-argument prototype omits this and is not hook ABI. Five E47390 callbacks use thiscall RET12 and are replaced by owned recorders. All256masks,four mode bytes,missing/present mask and direct/reset paths checked. Dispatch can happen with group COMP count0;mode2 skips it without reading poisoned settings. No permission to write mode2 or replace whole reset.

Evidence:runs/SUPERLEAGUE_SEEDING_ABI_DELIVERY_20261201.json and mirrored SUPERLEAGUE_SEEDING_ABI_20261201.md. Real E47390 allocation/list semantics and actual FM hook/hold/lifecycle are not implemented. Host-only COMP selection,national callups and TV remain separate. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue80;goal ACTIVE,incomplete.


## Shared group lifetime for scoped activity adapters - 1 December2026

The existing native registration owner now exposes sg_owner_enter_group for identity/lifetime leases used by initializer/seeding adapters. It returns OFF/HOST/OTHER only after current immutable map/generation checks. It does NOT classify a TEAM kind or mutate a native group. HOST and OTHER both obtain a serial/lease with callback=NULL:release is mandatory whenever serial is nonzero,even without a callback. Registration and group scopes share one64-slot lease pool and world drain;OFF/unrelated resolver behavior remains unchanged. One private locked allocator serves both.

Final owner48,399assertions with8stressworkers holding mixed registration/group tickets plus1heldworker;captured61numeric groups tested under all51hypothetical hosts:16,954assertions/3,111scoped group leases. NinePython guards and12direct compiled malformed captured-input refusals PASS. Existing owner sources and harnesses preserved under runs/superleague-group-scope-20261201-a/before. Previous owner/bridge reports retain their original code pins and are historical;do not rewrite them. Current delivery:runs/SUPERLEAGUE_GROUP_SCOPE_DELIVERY_20261201.json.

No actual init/reset/load/seeding/callup hooks or native hold transport installed. Every future adapter must honor DRAINING and release on every normal/error/exception exit;classification alone never authorizes mode/active writes or COMP removal. Captured pointers remain numeric test data,never dereferenced. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue remains80,full goal ACTIVE.


## Original plan traceability - 1 December2026

STAGES.json now includes ALL37 original A01-D10 plan cards and exact per-section requirements/hashes. Nine missing tracking cards restored as PLANNED_ACCEPTANCE_NOT_YET_PROVEN:A09,B02,B07,B09,C07,C08,D06,D07,D10. This repairs tracking coverage,not their implementation. No neighboring partial delivery or absent status can imply acceptance. Actual converted-source FM trials,production cadence and global suppression remain separate open work. Evidence:runs/plan-scope-traceability-20261201-a/RESULT.json. Full goal remains ACTIVE and incomplete.


## D05 scoped activity adapter implementation - 1 December2026

New SuperleagueActivity.c binds reviewed COMP UID to existing world/generation/map owner. NEW initializer refuses any pre-populated group;host must finish with exactly1expectedCOMP and active1. Known nonhost groups become active0 and must remain empty. Original D68CB0 result is preserved as full EAX while only AL controls success. No invented deletion/rollback on bad state;REFUSE holds owner and requires outer native hold/abort transport. Global E47D20 allocation dispatch is suppressed for all known groups includinghost;OFF preserves native call/result without group-field reads or writes. Unrelated registration/transfer setup remains separate.

SEH finally releases leases on all exits,holds enabledowner on abnormal termination and propagates the original software exception to the caller;it does not swallow an engine fault or claim recovery. Final owned policy84checks/23cases;actual original510byte D68CB0 through adapter333checks/52cases,all kinds0-10,metadata variants/null output and incomingactive0/1. Only group+14 changes in this inactive/empty branch;native call executes while lease held. String helpers/SEH handler remain owned stubs and native host construction is NOT executed.4Python dependency guards and7direct compiled malformed raw refusals PASS. Earlier policy-only -a preserved.

Evidence:runs/SUPERLEAGUE_ACTIVITY_ADAPTER_DELIVERY_20261201.json;source/header/tests/runner in Workbench/native and superleague_activity_checks.py. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue81. No FM hooks/process/save/source changes. Optional settings+60 continental owner,archive consumption,reset/national callups and actual native hold transport still required. Do not install while REFUSE could be mistaken for an ordinary AL result ignored by the native manager. Full goal ACTIVE,incomplete.


## B02 SDK/source binding and retained raw fixture - 1 December2026

New tm_source.py/config/transfermarkt_sdk.json pin installed transfermarkt-api5.0.0 against all66original Python files from the retained9November sample,plusHTTPX0.28.1 version. No install/upgrade/network fetch. Exact retained HTTP manifest and all60raw bodies verify;all60requests unique,including32transfer-history endpoints fetched internally while constructing squads. Six tests cover current SDK/file/proof tampering,raw manifest/body corruption and output ownership. Retained headers were not recorded and aggregate probe time is not an exact per-response timestamp.

Evidence:runs/TM_SDK_BINDING_DELIVERY_20261201.json. Durable raw cache/retry/rate/timeout/resume and real collector integration are NOT implemented yet. B02 remains partial,not complete. Live pilot remains forbidden until the separately agreed post-winter scope/date decision;offline retained replay is allowed. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue82.


## Retained Transfermarkt replay

Use `python -X utf8 -B tm_replay.py --output runs/<new-owned-run>` from Workbench for the offline SDK/cache regression. It creates a new cache,starts a second Python process and refuses any required uncached response there. Do not repurpose this old fixture as fresh transfer data or rewrite its namespace/source age. Failed or absent responses never authorize a release. Do not inject a live backend or run the old live probe while transfer_cycle_policy.json leaves real_pilot_collection_now=false. Later real cycles require an explicit cutoff/job scope and a separate namespace;manual collector remains pending. Preserve all old runs/files.


## Manual retained collection

Use `python -X utf8 -B tm_collect.py --plan config/transfermarkt_retained_jobs.json --output runs/<new-run>/first` for the reviewed old sample only. Repeat into a DIFFERENT new report folder with `--cache runs/<old-run>/first/cache --cache-only`;keep exactly the same plan/cycle/source/code binding. A different cycle/source/job plan requires a different cache. Exit0 means every requested SDK observation succeeded;exit2 means partial coverage/errors,NOT missing players or authorized departures. Inspect job receipts and source age. This command has no edit/import mode;do not pass observation files straight to a native writer. Future ingestion must independently authenticate/rebuild facts before explicit UID review. Actual collection remains deferred.
