# Modern UEFA competitions in FM08: porting plan

Date: 17 November 2026. Target database: accepted TEST_X38. Target engine: our existing FM08 8.0.2f117931 executable, SHA256 157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d. No alternative EXE is required for this proposal.

Status: source review, regulation comparison and implementation design completed; FM08 implementation NOT started. No game, launcher, skin, database or saved-career files were changed. New reference files and reports only. This is an engineering plan, not a claim of a working UEFA port.

## 1. Reference update and corrected earlier findings

Old reference: 8395779d64019385153ce2cf451a6621db6db393. New reference: 3b52c1aee4a7e1421fb03ec31c23574262948a3e, dated 2026-11-15. The old working copy was preserved. New Git repository: J:/FM08dev/reference/OpenFM2007_20261117. Selected source/documentation files were materialized from git archive without running upstream scripts. reference-snapshot.json records 767 regular files, 7,492,678 bytes and their hashes. It is a selected-file working tree, not a full checkout; do not mistake absent local paths for absent upstream files.

The previous report's T47.1=next finding is now historical. phase-ends/phase-1.5.1/PHASE_PLAN.md:193 marks T47.1 done; tasks/T47.1.md:1-7 identifies retry21. The qualifying stall came from Sweden having no newly completed calendar-year season before the annual move. The correction freezes the last available completed table and adds a vacancy-filling safety net. It also resets state at new game/load, fixes the log being disturbed by a refused second process, and adds the openfm07c stream for pending qualifying-draw bindings.

This does NOT close persistence. Current PHASE_PLAN.md:19 explicitly excludes mid-season save/load from its sitting because of the hosted-European-comp load crash I66; phase1.7 owns that work. compcoef.c:870-876 clears accrued points and seen bonuses at load. docs/ops/fm07_comp_contract.md:924-928 still documents memory-only season coefficient state. comphost_generic.c:4436-4497 serializes extra-draw selections and qualifying bindings, not the entire UEFA world.

Our review did not run FM07 or reproduce its developer's gameplay. An upstream task marked done is upstream-reported evidence. Selected-source hashes are in selected-source-comparison.json.

## 2. Intended product

Rebuild the men's Champions League, Europa League and Conference League in their 2026/27 format, with the Super Cup continuing to use the CL/EL winners. Use our launcher to load an FM08-specific native competition module; retain FM08's match engine, fixture objects, native league/cup stages, tables and statistics where verified. Do not port the whole OpenFM framework, its database converter, start-year changes, international competitions or 26-player squads as dependencies.

| Competition | Native identity policy | League clubs | Opponents per club | Home/away | League fixtures |
|---|---|---:|---:|---:|---:|
| Champions League | Preserve UID1301394 | 36 | 8 | 4/4 | 144 |
| Europa League | Preserve UID1301396 | 36 | 8 | 4/4 | 144 |
| Conference League | Proposed UID31051584, after COMP collision/inventory check | 36 | 6 | 3/3 | 108 |

A new COMP record alone does not make Conference playable. Its active object, group registration, history/statistics and load reconstruction are required. Disable active Intertoto scheduling only together with replacing its seeding consumers; retain historical database records. Preserve the winner/runner-up data read by the Super Cup. Check Royal League consumers without automatically changing Scandinavian domestic competitions.

League positions1-8 enter the round of16;9-24 play eight two-leg play-offs;25-36 leave Europe. No league-phase drop-down into another cup. The remaining knockout phase has45 matches per competition, including play-offs and a single neutral final:16+16+8+4+1. These are counts after qualifying, not whole-season totals. [U1]

CL/EL pots:4x9, two opponents from each pot, one at home and one away. Conference:6x6, one opponent per pot; paired pots1/2,3/4,5/6 each supply one home and one away match. Association constraints belong to the rule profile. [U2,U3]

Preserve the rank-based knockout route. In CL the9/10 pair meets23/24,11/12 meets21/22,13/14 meets19/20,15/16 meets17/18. Retain the path's seeded position after an upset rather than reranking survivors. CL/EL/Conference2026/27 Article19.04 also controls quarter-final/semi-final return-leg hosting. No away-goals rule in two-leg knockout ties; extra time and penalties resolve aggregate draws. [U4,U5,U6,U7]

## 3. What we can reuse, and what needs an FM08 adapter

| OpenFM component | Reuse | FM08 work |
|---|---|---|
| compdraw.c / compdraw.h | Placement solver, independent verifier, fixed fixture plans | Feed verified club/association IDs, coefficient snapshot, RNG and holder; handle failure before publishing fixtures |
| Competition records / complg | Stage-chain and draw/prize definitions; provenance labels | Lower a restricted UEFA model into FM08 settings; no copying FM07 addresses, vtable lengths or date fields |
| comphost / comphost_generic | Lifecycle design, stage transitions, winner/loser bindings and bracket | Rebuild against FM08 registration, ABI, allocation/destruction, stages and serialization |
| compseed | Place accounting, titleholders, cup winners, rebalancing, calendar-year lessons | Current access list, first-season UID map, loaded/inactive leagues and all domestic consumers |
| compcoef | Separate sporting coefficient ledger, bonus and season rollover design | Correct ranking-year snapshots, complete save state, FM08 history layouts and once-only updates |
| savearc / openfm07c | Versioned payload and callback order, UID-based binding idea | FM08 archive hooks or verified companion transaction; include all five state families, not only qualifying draws |
| compdump / fm07compare | Event vocabulary and season invariants | Adapt identifiers/readers and retain a small UEFA checker; do not build another world importer |

compdraw.c is byte-identical between the two reviewed commits. Other principal modules changed. This makes the solver a relatively contained reuse candidate; host/lifecycle integration remains the main cost.

## 4. Known FM08 anchors and the remaining binary work

These are existing static findings for our pinned FM08, not newly tested hooks. Sources: FMExt/Status.md and FMExt/fm08_compendium.md.

| Area | Known FM08 evidence | Still required |
|---|---|---|
| CL identity/factory | ctor0x00E1A890, UID1301394; initialization0x00E219F0; transition0x00E27AC0 | Replace old fixed group-stage assumptions and all outgoing UEFA links |
| League phase | LEAGUE_STAGE vtable0x015FF21C; rules+0x3C, rows+0x34, row size0x50 | Prove construction/load/destruction and36-row UI in a private pilot |
| Match count | max_league_games at rules+0x10; default resolver0x00DC40E0; state0x00DD3330 | Supply exactly8/6 fixtures per club and prove completion, not just edit the limit |
| Explicit fixtures | ACTUAL_COMP slot+0x194, reader0x00D763A0, stage receiver0x00DD2960 | Calendar integration and correct IDs; prove no hidden round-robin fallback |
| Native save | rule writer0x00DC7520/reader0x00DC7AB0; stage writer0x00DC9850/loader0x00DD3AE0 | Full mod state plus native stage reconstruction, not only rules |
| European seeding | EUR_SEEDING vtable0x0160E5E4, callback0x00E25F30, annual computation0x00E20E20 | Registry/setup/load sites, entry slots and all domestic qualification consumers |
| Season date | Existing FM08 annual branch is15 June | Do not copy OpenFM's30 May constant; finalize after all relevant finals and before next-year allocation |
| Bracket | map constructors0x00E0B9F0/0x00E0BBB0 | Native chain integration, pending participants, home-leg inheritance |
| Save notification | Launcher SaveCompleted currently uses0x00467F23 | This common epilogue is not a verified final disk-save commit. Map archive completion/path/error first |

No FM07 virtual-slot number is an FM08 byte offset. Allocation size and the corresponding destructor/pool must be paired; upstream's old0x1C8/0x1C4 mismatch is a concrete warning, not FM08 sizes. Validate signatures before installation and recreate the registration changes after load. Keep the simulation on its own thread.

## 5. Corrections to make rather than copy literally

1. **Persistence first.** openfm07c currently stores g_xd/g_qd only. Our payload must cover stage-run state, drawn pair tables or proven native reconstruction, disciplinary totals, seeding/held-size/frozen-table state, and season coefficient/seen-event state. Match and award events need durable identifiers. A reload must neither lose nor double-count points/money.
2. **Complete table ordering.** The three source records use phase rank_by0,1,5,2,away_won,cards,7. Their comparator has no opponent-result aggregate keys. UEFA2026/27 Article18 inserts opponents' collective points, goal difference and goals before disciplinary points and coefficient. Add these aggregates from the actual distinct league-phase opponent list. [U8]
3. **Discipline units.** Source code adds stats[0x1C]+2*stats[0x1D] per team. That is not sufficient evidence of the official1/3/3 weighting or staff coverage. Map direct reds and second-yellow dismissals without double counting; determine whether FM08 records officials' cards. If it cannot, document the reduced rule and obtain a decision rather than claim exact compliance. [U8]
4. **No silent standard schedule.** Upstream's refusal path can retain list order and let stock pairing run. For36/8 that can create the wrong tournament. Refuse the draw before committing partial fixtures, preserve a recoverable state, and report the exact conflict. Retry policy must be bounded and must not reroll an already saved draw.
5. **Separate ranking periods.** The2026/27 access ranking uses2020/21-2024/25; draw coefficients use2021/22-2025/26. EPS is a distinct previous-season measure. Preserve each snapshot separately. A five-year sporting ranking is not the ten-year revenue coefficient. [U9]
6. **Explicit vacancy policy.** Upstream's low-reputation filler pool and simulated inactive leagues include developer-defined approximations. They are not automatically UEFA admission rules. Use known completed tables/cup results, then the verified rebalancing rules. Unresolved identity/missing federations or clubs must enter an exception list, not become arbitrary teams.
7. **Dates and calendar leagues.** Freeze the appropriate final table when Sweden/Norway/etc. finish, then use it at European allocation. Distinguish no season played since career start from an unfinished current season. Do not choose today's table. Use relative engine-calendar rules and real weekdays, not a blanket19-year subtraction of dates in FM27 records.

## 6. Qualifying and the first season

Treat the three competitions as one entrant-flow graph. Distinguish champions/non-champions paths and winner/loser references. Early draws can name an unresolved tie: store competition, season, stage, round and tie identity, resolve once results exist, and never use a raw pointer as persistent identity.

The baseline source graph includes CL champions Q1 losers to Conference champions Q2, with an explicit extra draw promoting the selected subset directly to Q3; CL champions Q2 losers to EL champions Q3; CL champions Q3 losers to EL play-offs; CL play-off losers to EL league phase; CL league-path Q2 losers to EL main Q3 and Q3 losers to EL league phase; EL Q1/Q2/Q3 losers to Conference Q2/Q3/play-offs as appropriate; EL play-off losers to Conference league phase. Check all round totals against current AnnexA/B and actual vacancy rebalancing; source round sizes vary and some records explicitly correct inconsistent counts.

Initial participants: prepare a reviewed2026/27 official entrant-to-TEAM-UID ledger and entry round for the enhanced variant. Do not reuse the classic32/40-team allocation from X38 as if it were a modern access list. Future participants come from the career's league/cup outcomes, titleholders and rankings. Current real-world results are only the initial seed, not a recurring fixed list.

Check Kosovo/Gibraltar and every European association against FM08's nation/club affiliation model, including previously mapped club origins. Missing representation needs an explicit sporting-association mapping or an approved approximation. No automatic reassignment of nations or invented clubs. Liechtenstein's cup entry and eligibility of reserve/B teams also require explicit rules.

Our base still runs on the FM08 calendar. A late career start may already be past qualifying dates; test the earliest supported start and creation-time simulation. A first private pilot may start with a fixed field of36 to prove the stage; that is not acceptance of complete first-season qualifying.

## 7. Persistence and existing careers

Keep the earlier SAVE_COMPANION_CONTRACT.md requirements. Prefer native archive integration if the FM08 module reader/writer can be verified with bounded work. Otherwise the existing companion design remains a candidate; decide after the save spike, not by assuming either backend already works. Keep competition logic independent of the storage backend.

A companion requires a snapshot matching FM serialization plus the final save's hash/length and revision ID. Career token and game date alone cannot distinguish Save As branches or two saves on the same day. It must not use today's SaveCompleted event as proof of finalization. Preserve older payloads/staged files; no cleanup/deletion.

Persist: ruleset version/hash, career+revision identity, competition/stage/fixture/club UIDs, frozen access/pot rankings, held entrant counts, unresolved and resolved draw bindings, bracket path seeding, own disciplinary totals, coefficient ledger and processed fixture/bonus/payment IDs. Reconstruct pointers only after native objects are ready.

Default deployment is NEW CAREERS only. Do not change a running old group phase into a league phase. A converted career requires the compatible launcher thereafter. Missing required state must produce a precise incompatibility result, not zero points, new draws or partial stock fallback. A later season-boundary migration is a separate project.

## 8. Finances, UI and database scope

Use one authoritative rule profile for the executable and the league Rules screen. Show actual entrants, league-phase match count, promotion paths, bench/substitutions and tie rules from that model. Keep existing launcher29-rule meanings and INI compatibility. A new optional UEFA switch defaults off in older configurations; format cannot be toggled inside an already created enhanced career. Any skin installation continues to happen only through Skins > Basic.

Preserve historical LM/UEFA Cup identities; give Conference a collision-checked COMP plus all-language names/history support. No players, wages, coaches or domestic memberships need rebuilding. Preserve X38 and produce a new TEST_X only when actual database edits are ready. Runtime-required metadata does not make the enhanced database safe to launch directly in stock FM.

Prizes: separate entry, match, league-position, knockout and commercial distributions, each with explicit currency, native unit and payment date. Resolve source curr IDs and convert once; do not transfer raw FM27 cash numbers into FM08 or count both stock and mod payments. Modern commercial distribution is not one constant TV grant per league. Verify actual2026/27 amounts from UEFA's seasonal distribution circular before publication; source FM27 values are inputs, not proof. Existing COMPETITION_PRIZE_TV_ENGINE_20261114/REPORT.md provides reusable FM08 payer research. No new monetary amounts were selected in this review. [U10]

Squad registration, home-grown quotas, disciplinary suspensions and transfer eligibility are distinct from the competition format. Inventory differences and preserve a stated native rule until explicitly implemented; do not label a stage-only pilot as the complete modern regulations.

## 9. Delivery sequence and acceptance

| Step | Concrete deliverable | Pass condition |
|---|---|---|
| P0: focused FM08 lifecycle/save spike | Registration/load/allocator map and one durable state roundtrip; no reform of live cups | New/load/failure paths separated; state survives restart; no stored raw pointers; current executable signatures pass |
| P1: private36-club stage | Fixed field, native league stage, explicit144 fixtures, table, completion, reload | Each club has8 different opponents and4/4 games; same fixture graph after load; no full round-robin |
| P2: CL knockout chain |1-8 byes,9-24 play-offs, fixed route, no away goals, final/winner record | Exactly45 post-league matches; correct seeded return legs after upsets; Super Cup can read winner |
| P3: complete three-cup entrant graph | EL/Conference, initial clubs, paths, draws, loser transfers, annual allocation | Unique eligible clubs per phase; every seat explained; pending ties resolve; calendar leagues and inactive associations handled |
| P4: rankings, money, presentation | Complete tie-breakers, coefficient histories/EPS, exact-once prizes, Rules/UI/names | Agrees with selected UEFA model; no lost/repeated credit after load; rules shown match rules executed |
| P5: combined release candidate | Full enhanced new career and compatible saved state | At least2 seasons plus2 careers in one process; reload in qualifiers, league and knockout phases; then a longer holiday test |

P0/P1 are deliberately small enough to find a wrong engine assumption early. They do not require a universal competition interpreter, unrelated league imports or repeated audits of all players. Reuse the current source/cache, native stage serialization and established launcher hooks where their evidence is sufficient.

Acceptance also includes: CL/EL league144 and Conference108 fixture invariants; no duplicate clubs, own-association or pot violations under the selected draw policy; all tie-breakers tested with deliberate ties; failures before a draw commits; failed/cancelled save; Save As/autosave and restart; exactly-once fixtures/bonuses/payments; Sweden's season2 selection; final later than annual allocation boundary; disabled feature leaves stock behavior; no exe-on-disk modification. No dates-to-delivery are justified until P0 closes the specific FM08 integration gaps.

## 10. Immediate next work and decisions to defer

Recommended next coding task: P0, using the existing117931 engine and an isolated test career. Deliver a short FM08 binding list and a proven state save/load before introducing real European entrants. No user editor sample is needed for this design review. A later Conference COMP-record probe may need one controlled SI sample if our verified writer does not cover the necessary record.

Recommendations not yet approved implementation choices: no start-year patch; modern format enabled at new-career creation; new Conference identity rather than relabelling Intertoto; use official first-season entrants and career-derived later ones; finish missing save/tie-break rules rather than copy upstream approximations. Ask for individual decisions only when actual federation/club identity exceptions or engine limitations are found. No proposal here authorizes a release, a main merge or migration of an existing save.

## Sources

Local source paths are relative to reference/OpenFM2007_20261117 at the pinned commit. Source hashes and the selected-file inventory are stored beside this report. Old FM08 anchors: FMExt/Status.md:379-639, FMExt/fm08_compendium.md:353-395, and EUROPEAN_CUPS_FM07_GAP_REVIEW_20261110/SAVE_COMPANION_CONTRACT.md. The earlier November8/10 review remains historical and must not override the new T47.1 status.

- U1: UEFA2026/27 format overview: https://www.uefa.com/uefachampionsleague/news/02a8-216eb10b789e-0768c05cf31b-1000--champions-league-europa-league-and-conference-league-leag/
- U2: CL draw Article16: https://documents.uefa.com/r/Regulations-of-the-UEFA-Champions-League-2026/27/Article-16-Draw-system-league-phase-Online
- U3: Conference draw Article16: https://documents.uefa.com/r/Regulations-of-the-UEFA-Conference-League-2026/27/Article-16-Draw-system-league-phase-Online
- U4: CL knockout draw Article19: https://documents.uefa.com/r/Regulations-of-the-UEFA-Champions-League-2026/27/Article-19-Draw-system-knockout-phase-Online
- U5: EL knockout draw Article19: https://documents.uefa.com/r/Regulations-of-the-UEFA-Europa-League-2026/27/Article-19-Draw-system-knockout-phase-Online
- U6: Conference knockout draw Article19: https://documents.uefa.com/r/Regulations-of-the-UEFA-Conference-League-2026/27/Article-19-Draw-system-knockout-phase-Online
- U7: CL extra-time/penalties Article21: https://documents.uefa.com/r/Regulations-of-the-UEFA-Champions-League-2026/27/Article-21-Knockout-system-extra-time-and-penalty-shoot-outs-Online
- U8: CL table Article18: https://documents.uefa.com/r/Regulations-of-the-UEFA-Champions-League-2026/27/Article-18-Equality-of-points-league-phase-Online
- U9: Ranking periods AnnexD.2: https://documents.uefa.com/r/Regulations-of-the-UEFA-Champions-League-2026/27/D.2-Reference-periods-for-rankings-Online
- U10: Seasonal distribution circular requirement, Article67: https://documents.uefa.com/r/Regulations-of-the-UEFA-Champions-League-2026/27/Article-67-Financial-rules-play-offs-and-UEFA-Champions-League-matches-Online

## Verification performed in this review

Current data plans passed independent static checks: CL144, EL144, Conference108 fixtures; matching pairs and distinct opponents; correct per-pot counts/home split; Conference paired-pot home/away split. current-fixture-template-check.json contains results and source hash. This does not execute compdraw, native stages, tables, save/load or either game. No new FM08 hooks were built or installed.
