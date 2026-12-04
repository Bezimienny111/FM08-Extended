# AI transfer discovery, recruitment and recorded interest

18 November2026. **STATIC FM08 evidence; no gameplay patch or live test.** Executable SHA256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`, preferred base400000. Evidence: `data/research/PLAYER_TRANSFER_INTEREST_20261118`, `ACTIVE_EVIDENCE.txt` and the hashed manifest. This extends the preserved16November market/renewal checkpoint; it does not repeat or reverse its runtime observations.

## Interest is a pipeline, not one CA threshold

The inspected paths distinguish:

1. A player exists in the loaded career and can be resolved through the canonical person table. Search/candidate lists store native indexes, not modern database UIDs.
2. The querying club can discover/recognize the player (`A3B040`, and another context-specific `A3B3A0` predicate). Country knowledge and recognition-related reputations matter. See chapter19.
3. Club requirements build candidates for particular needs, evaluate them and compare a score with a threshold.
4. A move/contract-context evaluator can reject a candidate independently of football ability. A subsequent offer/transfer validation path can reject again.
5. A separate dated interested-club list is recorded/renewed and exported to the interface. Membership in that list alone is not a promise that an offer will follow.

The actor in the recruitment code is a **club-requirements thread**, not simply the UI manager knowledge panel: constructor417C60 installs vtable0121B86C; native RTTI COL016C0470/type01880248 names `CLUB_REQUIREMENTS_THREAD`.417A80 stores its TEAM context at+24 and requirements input at+B4, prepares the job and marks it active.40FD50 runs the requirements processing. This exact name is proven by PE RTTI, not guessed from a neighbouring function.

## Verified screening path

40BD10 resolves candidate person indexes using C21650, obtains the PLAYER via the person interface and checks several availability/status predicates. The decisive sequence is also present in original instructions:

- `40C084` calls `A3B040`, ECX=querying CLUB, stack=PLAYER. A false result skips this candidate.
- `40C097` invokes primary PLAYER virtual+F0 with0; a true result skips the candidate. The helper CB7BB0 examines dated records including kind25. The exact user-facing status name is not assigned here.
- `40C0B7` calls `A2CC50` with ECX=PLAYER and the querying club as its first stack argument. A negative result skips the candidate. This is a separate move-attraction/context evaluation, not proof that a club dislikes the player's CA.
- The requirements comparison then invokes primary PLAYER virtual+230. PE table015AB414 resolves it to **A6BE20**. That substantial scoring function reads position/attribute state and many context flags; its numerical result is compared against the requirements threshold. No single universal CA-only formula was established.
- Only after passing those checks does the path call8F68C0, which in turn includes8EF1F0 validation. Failed checks here still prevent selection. A successful candidate's person index and score are retained by the requirements job.

40DEE0 provides another candidate path: recognition, suitability, contract/price estimates and move-attraction evaluation remain distinct. There are explicit comparisons with caller-provided monetary limits. The exact interpretation of every flag and limit still requires controlled tracing; the caller's currency/time basis must not be invented from a decompiler integer.

**Important correction:** primary PLAYER vtable015AB414 and its virtual-base PERSON vtable015AB12C have different methods at the same offset. An exploratory raw inventory of the latter yielded CBAB70->C81A70 at+230, which is a personality-byte getter, **not** the recruitment score. No implementation used it; `VIRTUAL_CONTEXT_CORRECTION.json` preserves this correction. Only the verified primary-table binding A6BE20 is used above.

## Country knowledge and player reputation

Primary PLAYER getters confirmed in original instructions:

| Offset | Address | Native field |
|---|---|---|
| +0 | CBA270 | wordPLAYER+14 (CA) |
| +4 | CAE910 | argument-dependent estimate; argument1 calls CBBE80, not a raw PA read |
| +8 | D3F3D0 | wordPLAYER+12 |
| +C | CBA280 | wordPLAYER+10 |
| +10 | CDB3C0 | wordPLAYER+0E |

The last three are the reputation family, separate from CA/PA. Exact current/home/world names are not reassigned without the corresponding proven loader/editor mapping. A3B040's early recognition test uses getter+8>7000; its partial-country-knowledge branch uses getter+C against a country-scaled threshold. More CA cannot be assumed to substitute for either field.

`D01360` rebuilds a candidate/search cache by iterating the canonical person table, testing person/contract contexts and recognition, and preserving a distinct specialized branch. `D02430` consults a cached date before rebuilding and evaluates rows into a result collection. These caches do not mean every possible transfer candidate is reconsidered from scratch at every screen opening.

## Where visible interested clubs come from

C81E40 registers native metadata **INTERESTED_CLUB** using C81D20. The registration declares element size0x0C. C801E0 initializes a record with invalid indexFFFFFFFF and date state.

C88CC0 maintains a context-owned array at+98, storage+9C, signed-short count+A0. It searches using the supplied CLUB's native index+18, updates the dated existing record when found, otherwise creates one, appends it and sorts it. A related counter+52 changes; C87820 recomputes a separate reputation-derived cache from the recorded clubs. No permanent player UID is written into the club-index field.

Typed call context matters:88F710 obtains a context through PERSON virtual+2A0 and passes that returned context as ECX to C88CC0, with CLUB on the stack; it also notifies the club through C67470. This report does not call the array PERSON+98 indiscriminately. D008E0 and D00BF0 update the same interested-club record from specialized list-management branches. Their type/status guards mean adding to an arbitrary UI list is not equivalent to asking the AI to buy the player.

Thus manually populating interested-club records would at most create recorded/visible interest; it would not satisfy discovery, requirements, willingness, price, wages, registration and offer validation. A blanket interested=true patch is not a justified fix.

## Existing imported-player evidence remains important

The preserved `research/PLAYER_MARKET_AND_RENEWALS_20261116/CHECKPOINT.md` records76357 matched imported UIDs,76132 database reputation0/0/0 and76261 main contracts ending30June2010. Actual read-only runtime samples showed initialized reputations (e.g. Cambiaso8190, Bremer8509, MarcusThuram8380) and several of the released players subsequently hired by other clubs. Therefore **zero database reputation is not proof of zero runtime reputation**, and the release wave is not proof that imported players cannot transfer.

CAFA20 writes the displayed-value cache at PLAYER+24 through the player's value routine (A36D90); asking price is a different path. Contract expiry synchronizes releases but does not establish whether AI made no offer, the player refused, or the club could not afford the deal. A pre-expiry trace is still required for a concrete renewal diagnosis. No new money/reputation multiplier or database migration was applied.

## Proposed first useful observation

A bounded observer for one actual recruitment job should record the querying club/manager, candidate PERSON UID and index, country knowledge, recognition pass/fail, requirements entry, A6BE20 score/threshold, A2CC50 result, subsequent offer-validation outcome and interested-record changes. Each event must identify game date and career generation. Read-only snapshots after a transfer window cannot reconstruct all earlier rejection reasons.

Possible future changes are separate: correct recognition data, improve country knowledge, change recruitment scoring, change move attractiveness or relax one registration restriction. The user's England-to-England permit proposal belongs to the last category; chapter18 explains why it should preserve the actual permit grant rather than globally disable the requirement.

## Remaining limits

Full score weights, every move-refusal reason, budget/weekly-wage units at each callsite and every renewal trigger are not completely mapped. No controlled runtime transfer sample was collected for this report. The source findings are a map for a focused observation, not a shipped AI update or a diagnosed corruption of the modern database.


### 19 November 2026 - actual startup manager shortlist step and current Real sample

STATIC pinned157f484b, report data/research/AI_MANAGER_WISHLISTS_20261119/REPORT.md,14 original-byte boundary assertions PASS: 9BDAA0 formats the exact Preparing to set up manager shortlists / Setting up manager shortlists progress labels6/4. Startup46B707->8A61F0->890B20 builds candidate indexes, then8A3DB0->8A25B0->8A1E40->417A80/40FD50 builds club requirements. RTTI identifies global SHORTLIST_MAN019235A0/vtable015488E0,41 PERSON-index categories and0x8C records per club index; save section shortlist_man. Handler8A6110 (virtual+10) receives GDAT, runs club batches through8A4B50 and calls890B20(0) on day-of-month1. This is not proof that every club's entire wishlist is rebuilt monthly, and it disproves assuming the initial lists remain frozen for the entire career. No import/high-UID blacklist found in the inspected paths, not proof all possible recruitment gates pass. Agent did no live access or deployment.

RUNTIME READ ONLY31December2008/rootFM16812: Spain playable user-confirmed. Real1736 reputation9480;28 current canonical PERSON/PLAYER owner records,16CA>=150,20CA>=140, none with zero current reputation. United22/Juve25 included as context, not a quantitative transfer-activity comparison. Current strong squad and nonzero reputations do not diagnose prior rejected deals, budget sufficiency or manager job execution. Read evidence PLAYER_TRANSFER_INTEREST_20261118/real-context-read-20261119-133726591636 and club-rosters-read-20261119-134356075899. No native calls/writes/advance.

Two explicit probe corrections retained: C8C710 inside A3B040 is called with the candidate PLAYER's adjusted PERSON base (A3B059..064), NOT the querying CLUB. Probing its virtual offsets on the plain CLUB hit table-tail ASCII and was refused; no such indirect pointer was accepted. Separately payroll CSV OwnerTEAM is a database TEAM INDEX, not permanent UID; exploratory SOURCE_OWNER_COMPARISON.json is INVALID/SUPERSEDED by SOURCE_OWNER_COMPARISON_CORRECTED.json using inventory TeamIndex->TeamUID. Of28 current Real players,25 are covered by that scoped base export and all25 already belong to Real in the source. The other3 lack coverage; this is not a complete incoming/outgoing transfer history and proves neither zero purchases nor an AI failure. No player/club changes applied. New player names decoded from existing verified PERSON name-thunk layout, no identities created.



### 19 November 2026 - bounded runtime Real shortlist record

RUNTIME READ ONLY, not a transfer-job/rejection trace. Evidence AI_MANAGER_WISHLISTS_REAL_20261119/capture-20261119-144714779202/SUMMARY.json and SNAPSHOT.json, ordinary pinned FM16812 on31December2008. Actual CLUB UID1736 resolves to database club index789. SHORTLIST_MAN has55 requirement rows for that index, category byte0 (not FF), with structurally enabled requirement storage. PERSON database indexes in raw row fields+1C/+20 resolve to canonical PLAYER and NON_PLAYER records, including imported/high UIDs. These are NOT55 purchases or necessarily55 external targets: field roles remain raw and may include current squad/staff evaluations. This rules out describing this captured Real record as empty, and supplies narrower positive evidence that imported profiles can be represented there. It does not diagnose why a bid or contract renewal was rejected or how many transfers occurred. Capture493 VM_READ/QUERY reads,649004bytes; no native calls, game/date writes or interventions. Further classification uses only the retained capture.
