# Player knowledge, manager discovery and national pools

Investigation date: 18 November 2026. Scope: both mechanisms requested by the user: recognition/discovery of players by managers and the national manager's player lists. This is **STATIC evidence**, with selected raw x86 checks. No live-game observation, hook, database edit or launcher feature was performed.

Target executable SHA256: `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`; image base `0x00400000`. Frozen source: `data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions`. Evidence manifest and raw excerpts: `data/research/PLAYER_KNOWLEDGE_NATIONAL_POOLS_20261118`.

## These are separate mechanisms

1. **Geographical knowledge** is a collection of country knowledge entries, with a percentage and source information. Individual staff knowledge and combined club knowledge have separate owners. It is not an array containing every known player's UID.
2. **Discovery/recognition predicates** decide whether a particular player can be considered in a particular manager context. Country knowledge matters, but so do recognition-related player values, nationality/team context and exceptions.
3. **The national pool** is a separate national-team shortlist/view, with explicit add/remove actions and its own helper. It is not identical to every eligible national player, the selected squad, club knowledge or a club transfer shortlist.
4. **Database population** is separate again. A player omitted when a small career database was created cannot be made available merely by changing a knowledge percentage or a UI list.

The earlier preliminary message calling `+0x10C` in the club-knowledge calculation a TEAM field is corrected here: the collection at DATABASE `+0x30`, accessed by `C21810`, is the NATION collection in this path. `+0x10C` belongs to NATION. The calculation groups countries through their continent context, rather than summing individual club reputations.

## Geographical knowledge and aggregation

| Function/structure | Static finding | Limit |
|---|---|---|
| `C6AD60` | Lazy getter of the combined knowledge object at owning CLUB context `+0x1E0`; allocation size `0x14`, constructor `88BA50`. | Label follows the team/club property path `A8CAB0`, property `Tknw`; not a new per-player field. |
| `CE5A20` | Separate lazy getter for an individual NON_PLAYER knowledge object at `+0x28`, using the same `0x14` constructor. | A staff member and their club must not be treated as the same owner. |
| `88BA50` | Knowledge-list header: array interface at `+4`, storage pointer at `+8`, signed short count at `+0x0C`; initializes list and date state. | Do not serialize raw pointers outside their native save context. |
| `D2C080`, metadata registration `88AFB0` | Knowledge entry allocation is `0x20` bytes; registration name `KNOWLEDGE`. Entry has subject pointer at `+0`, source contexts `+4/+8`, byte level at `+0x0C`, date state and another source at `+0x18`. | Exact ownership/meaning of each source context requires further type validation. |
| `D2C440` | Inserts/updates an entry for an identical subject pointer. A lower or equal incoming level does not replace a higher one. Accepted levels are clamped to **1..100**; source/date fields are updated on improvement. | It does not sum all scouts' levels. Decompiled function arguments include implicit `this`; do not copy its C signature into a hook without ABI checks. |
| `D2C5D0` | Looks up a subject by pointer and returns its stored level; absent entry returns zero. | No UID comparison in this loop. |
| `C6D880` | Rebuild path clears combined knowledge, incorporates club context and staff-related sources, then merges through `D2C440`. | Branches include nonhuman/other contexts; exact scheduling/caching cadence not yet mapped. |
| `C686A0`, `C6DA00` | Home country and secondary nationality knowledge contribute. The home-country path returns100; a secondary nationality entry can return its stored value times5. Combined knowledge is used on the appropriate managed-club branch. | This is country awareness, not national-team eligibility. |
| `D2C620` / `D2C990` | Export the list to UI properties. Combined view includes `Tknn`, `Tknp`, `Tknc`, `Tkfp`, `valu`; individual view includes `Pkno`, `Tkfp`, `valu`. | UI property IDs are not on-disk DAT offsets. |

The `922920` club-knowledge panel groups countries and computes weighted coverage. For a country with weight `w = trunc(NATION+0x10C / 10)^2`, its known contribution is `trunc(w * knowledge / 100)`. The surrounding code sums these in 64-bit accumulators; `885E20` supplies the matching global weight sum. It is therefore **not a simple percentage of known players or a flat count of known countries**. Display labels are selected by `CEB4A0`: levels100,80,60,45,30,25,20,15,10,5 separate the label bands. The alternative wording is controlled separately.

## Manager recognition and why CA alone is insufficient

`A3B040` is a nontrivial predicate taking a manager/club context and a PLAYER interface. Raw x86 confirms a `thiscall`-shaped entry (`ECX` context, one stack player argument, `ret 4`). A related predicate `A3B3A0` handles a parallel person/staff path. They are called from AI candidate-selection paths, including `40BD10`, `896CE0`, `D01360`, and from other person-search/context paths. These call sites establish use beyond the knowledge display panel; they do not prove one universal filter controls every search and transfer decision.

Observed conditions in `A3B040` include:

- Reject null player or missing effective country context (`C8C710`). That country resolver tries national-team and other country contexts before its fallback; do not reduce it to one unchecked nationality field.
- Early acceptance for the player's virtual short getter at `+0x08` above7000.
- Additional acceptance tests combine country `+0x10C`, country byte `+0xF7`, the player's other virtual getters and the querying club's first-team reputation. `C61060` reads the first TEAM's `+0x70` and falls back to1500.
- Exemptions precede the knowledge threshold, including current/home context and related national-team conditions.
- For the remaining country-aware branch, knowledge `K<=0` rejects and `K>=100` accepts. With partial knowledge, the raw code requires the player's virtual short getter `+0x0C` to be at least `trunc(int16(NATION+0x128) * (100-K) * 0.01)`.
- On one branch, a floor to `K` is computed from querying-club reputation and the player's virtual getter `+0x08`: `x=trunc(trunc(club_rep/100)*player_getter08/10000)`, then `floor=clamp(trunc(x*x/100),0,100)`; `K=max(K,floor)`.

This predicate is **deterministic** for the inputs examined. The apparent `FUN_0112F26C` in the decompilation is a floating-point conversion helper here, not evidence of a random draw. Raw instructions at `A3B33E..A3B378` and the double constant at `01483850 = 0.01` confirm the threshold.

The exact editor labels of NATION `+0xF7/+0x128` and all player virtual getters are intentionally left unresolved. In particular, neither the7000 test nor the partial-knowledge threshold is a CA/PA threshold. Replacing these values with CA would invent a model that the examined code does not implement.

**Implication for imported players:** correct CA/PA, contract and club assignment alone do not guarantee equal discoverability to an established high-profile player. Recognition/reputation, country data, knowledge and report/index state are additional candidates to verify. This is a plausible mechanism to inspect when modern imported stars attract little AI interest, **not a confirmed diagnosis of the user's existing save**.

## Player search and database reference indexing

`7762C0` labels distinct search modes: shortlist, well-known players in your region, regional staff, scout results, draft, released players and recently viewed players. A result in one mode does not imply that the player belongs in every other mode.

`7535B0` builds person properties using PERSON `+0x18` as `Pers`, while `753B80` retrieves `Pers` and resolves through `C21650`. `C21650` accesses the DATABASE `+0x38` array by **index**, including bounds checks. This differs from a permanent person UID. `C2F270` decodes a typed object reference using the high byte as the object kind and the low23 bits as its index (for example kind1 resolves via `C21650`, kind9 via `C21810`).

Consequently, a future knowledge/pool importer must not write player UIDs directly into slots expecting database indices or tagged references. A large modern UID is not itself a problem; substituting it for an index is. Native list insertion, object type, canonical pointer and index mapping must be preserved. This report supplies no new writer and does not establish that the existing imports violated this contract.

## National pool and selection lists

The RTTI `NATIONAL_POOL_HELPER` is separate from `TEAM_SQUAD_HELPER`. Static PE lookup gives the helper primary vtable `01231D9C`; constructor `433B20` calls the shared helper constructor with mode8. The helper is allocated as `0x38` bytes in `9DFEE0`, while other squad modes use other helpers/sizes.

Confirmed UI paths:

- `76B990`: national-manager menu entry **National Pool**, property `tcnp` (`0x74636E70`).
- `531C50`: explicit **Add To National Pool** action (`ntca`, mode3/job1) and **Remove From National Pool** action (`rnp?`). Availability flags are separate from the displayed player attributes.
- `433D90` / `434320`: explicit remove-all confirmation/event handling for the national pool. These are game-internal record actions; no file deletion was executed or created by this investigation.
- `9E1E20`: dynamic cast to `NATIONAL_POOL_HELPER` before its specialized view operation.
- `NATION_SHORTLIST_PANEL`: widget registration `47BB50` (ID `tcns`) and primary panel vtable `015609CC`. The panel routes actions separately from the generic club shortlist.
- `45A3C0`: selects a `TEAM_FILTER_LIST` using the active team/national-team context, including the national-pool `tcnp` case. Filter reuse and stored source context matter; a stale UI list need not mean a missing global person record.

**Boundaries:** a shortlist entry, actual nationality/eligibility and selection to a match squad are different facts. The follow-up below supersedes the initial gaps concerning the owned pool, automatic candidate indexing and insertion. Exact UI request dispatch and all dual-nationality side effects remain incomplete. Adding to the pool does not itself force an international call-up.

## Useful modification points and remaining proof

The lowest-risk first feature would be an **observer report**: identify the queried manager/team and player, show country awareness and which recognition gate passed, and compare that with pool membership and eligibility. It would explain missing players without globally exposing every player or altering AI rules.

Potential future changes are distinct: changing geographical knowledge, changing the recognition predicate, refreshing a national pool, or correcting imported player recognition fields. They must not be implemented as one global 'knowledge index' patch.

Remaining narrow checks:

1. Bind the virtual PLAYER getters and NATION `+0x128` to their actual names using getter disassembly and one controlled sample. Do not assume CA/current reputation/world reputation labels.
2. The national-pool owned list and add/remove backend are now mapped below. Finish the request0x17 receiver and refresh notification before implementing a button; preserve canonical person/index mapping.
3. Observe a small controlled before/after sample: same player and manager, known-country list, player-search mode and national-pool membership. Separate cache refresh from a simulation-day update.

No open FM process is needed for this static report. A runtime comparison will be useful only after agreeing which concrete behaviour to change.

## OpenFM2007 reference

Selected snapshot: `reference/OpenFM2007_20261117`, commit `3b52c1aee4a7e1421fb03ec31c23574262948a3e`. The supplied selected `mod/src` snapshot has no dedicated knowledge/national-pool implementation discovered in the scoped source search. Its UEFA/staff/manager helpers do not establish these FM08 rules. No FM07 address was reused as an FM08 binding.

## Follow-up: how the national pool is created and whether it can be refreshed

This section supersedes the initial automatic-fill gap. Evidence remains **STATIC**, not a live-game test. Additional evidence: `data/research/PLAYER_KNOWLEDGE_NATIONAL_POOLS_20261118/pool-fill-static-20261118-203338`, containing raw x86 spans,31 frozen-source hashes and the preceding report. The executable identity above is unchanged.

### Two different persisted collections

The NATION object owns the editable **National Pool** at `+0x23C`: native array interface, backing storage at `+0x240`, signed-short count at `+0x244`. Entries are **PERSON database indices**, not permanent UIDs or raw PLAYER pointers. Nation load `CA8E20` reads this collection and the candidate buckets, so these are persistent world data rather than just widgets.

Separately, NATION owns **12 candidate buckets** starting at `+0x25C`, each header0x14 bytes: three bands times four position families. A bucket has its index storage at header+4 and byte count at header+8. The bands have senior, age<=21 and age<=19 selection paths. `CAF7F0` assigns a position family through position data, including virtual getters `+0x168/+0x16C/+0x170/+0x178`; it handles a separate detailed-position object when present. Bucket capacities are5 for the first family and15 for each of the other three. The first family uses the native goalkeeper-position path; these are candidate-index limits, **not a limit of5 goalkeepers in the editable national pool**.

`NATIONAL_TEAM+0x198` is a different replacement/call-up bookkeeping collection. It must not be confused with NATION+0x23C.

### The initial candidate-index rebuild

`DDDDC0` is a native rebuild routine with an engine/context in ECX and one stack argument: optional NATION pointer, or0 for all nations (`ret4`). The decompiled signature omits the context; use the raw call at `7E05F3..7E05FD` as ABI evidence.

The routine first clears the selected nations'12 buckets, then scans the available PLAYER database for eligible candidates. Even a single-nation invocation traverses the NATION collection and scans the full loaded PLAYER collection; the filter reduces affected nations, not the scan to one prefiltered list. A whole-world call repeats candidate processing for multiple nations and can be substantially more expensive. Only players actually loaded into the career can enter these lists.

Observed gates include PERSON virtual+0x114 and, where assigned to a national team, virtual+0x100 bit0, PLAYER virtual+0xFC, nationality/eligibility collection `CB5200`, dual-nationality choice `CB8930`, and NATION+0x12C. For nations with the latter value below500, `DD7B70` supplies additional reputation/age/ability criteria. Their exact editor-facing names are not all bound; do not replace these gates with a single primary-nationality comparison. `CBD4A0` is the eligibility predicate used by `CB5200`: it checks existing international team/country context, team-type age limits, primary nationality, other eligibility and nationality-change constraints.

Candidate sorting is not uniform:

| Band | Static sort and selection |
|---|---|
| Senior | Comparator `CA62C0` calls `CB5F30`. Raw `CB5F30` multiplies trunc(PLAYER virtual+0x10 /100) by signed adjustment from `CB5BD0(0)`. That adjustment examines age, CA-related getters, club/country context and eligibility/status. This is a compound score, not simply descending CA. Its entire formula remains unsuitable for a source-level rewrite because the frozen decompilation loses intermediate floating-point values. |
| Age<=21 | `CA62F0` calls `CAE930(1)`: CA plus an evaluated potential component (`CBBE80`), reduced for players younger than19. Raw under19 adjustment is `-8*(19-age)*trunc(component/100)` before adding CA. The exact meaning of that evaluated component is shared with the separate PLAYER reputation/potential investigation. |
| Age<=19 | `CA6320` compares PLAYER virtual0, the CA getter bound in the parallel investigation. |

The rebuild scans these ascending-sorted arrays from the end, filling the highest scores first. Bucket boundaries therefore create legitimate omissions even when a player exists and has eligible nationality. Missing from a bucket does not establish broken player indexing.

**Side effects:** `DDDDC0` also creates/updates dual-nationality-related PLAYER state through virtual+0x1F8/+0x1FC and `CDD7A0`, and changes aggregate team candidate statistics. It is not a purely visual refresh. Calls are visible in national manager/team-context setup `7E0050`, initialization path `DE7390`, and periodic path `DE7E30`. The periodic condition is signed low-word `[1B1EE14] %120 ==0`, guarded by `[1B1EE28]`. `1B1EE14` is the current packed date; this is a date-field modulus condition, not proof of an independent120-tick timer. No exact real-world scheduling claim is made without runtime observation.

### Seeding and updating the editable National Pool

`CABF50` has **ECX=NATION**, one stack **NATIONAL_TEAM pointer**, and `ret4`; the decompiler incorrectly presents a one-context fastcall. Raw caller `7E0625..7E062F` pushes the team, resolves its nation via `C7C7B0`, and invokes the routine with that nation in ECX.

It **clears the current pool first**, then copies candidates from the12 country buckets: all entries of band0, at most the first8 entries per position family in bands1/2, skipping some bands according to the supplied national-team subtype. It then adds eligible nonhuman entries from existing national-team rosters. All additions pass through `CABED0`. This is a replacement/reseed operation and can discard manually curated pool entries; it must never be silently called as an ordinary harmless refresh.

`CABED0` performs **ECX=NATION, one stack player/person interface**, returning whether an entry was added (`ret4`). It extracts the canonical PERSON index, checks membership through `CAB5F0`, ensures auxiliary PLAYER state through `CB74F0` where applicable, and appends the index to NATION+0x23C only when absent. `CABED0` itself does **not** reproduce all nationality/age eligibility checks; callers must supply valid candidates. `CAB5F0` takes an index as its stack argument and returns a short position orFFFF. `CAC160` removes one existing entry; `CA5870` clears the pool. No file or folder deletion is involved in these native record operations, and none was executed by this analysis.

Two incremental sources were found:

- Backend national-team action `598060`: mode3 adds to the pool, mode4 removes, and mode1 call-up processing also adds. This connects the earlier `531C50` Add To National Pool action to an actual owned-list mutation.
- National scouting-result path `52D8B0`, tag `nsct` (`0x6E736374`): merges completed player reports through `8869F0`, resolves the national team/country, and adds result players through `CABED0`. The list can therefore grow through scouting without reseeding every national player.

`CF4CD0` uses these collections differently: an AI national manager draws from the candidate buckets, whereas a human national manager's branch starts from the editable NATION+0x23C pool. Further age, availability, assignment and eligibility checks apply before the final candidate/squad list. This explains why the editable pool and AI candidate discovery are related but not identical.

### UI refresh and a proposed additive implementation

The existing helper virtual+0x5C is `434390`: it creates request0x17, serializes the team and view ID, dispatches via `F66280`, and exposes helper property `nphl`. The panel's init/show path calls this helper. Clear-all uses a different request0x18 through `434240`. Exact backend handling of request0x17 is still unbound; opening a screen is **not proven to rebuild country candidates or add missing players**. UI event `rfnp` enters `9E1E20` and a picking-panel operation, not a demonstrated call to `DDDDC0` or `CABF50`.

Design proposal only, no implemented launcher feature:

1. Capture the existing nation's pool indices and verify every index through the live DATABASE mapping; retain the original membership for comparison.
2. At a safe game-thread point, invoke the optional per-nation candidate rebuild only after validating its dual-nationality side effects and native context. Avoid a global rebuild from an asynchronous launcher/UI polling thread.
3. Read valid bucket indices, apply the correct national-team eligibility checks, and add missing candidates through `CABED0`. Do **not** call `CABF50` or clear the existing pool. Preserve manually added valid entries, even if they are below a bucket threshold.
4. Route through the native UI refresh/notification mechanism after its receiver is verified. `598060` contains subsequent notification/list-cache paths (`8ABF30`, `8ABC10`, `7A7AD0`, `7A7AA0`, `59FFF0`, `7481F0`), but not all apply to a simple pool addition; copying every call would be unjustified.

For observation, read bucket headers/indices directly with bounds checks and the existing person resolver. **Do not call `CA8130` as a read-only getter**: it removes invalid indices from the bucket and retries. `CF4CD0` also writes temporary evaluation scores, so it is not a read-only list enumerator.

The additive design respects the native capped candidate sets; it would not enumerate every eligible loaded player. An explicit 'all eligible players' feature would require a separately agreed broader scan and would change the gameplay meaning of the pool.

### Minimal controlled test still required

Before implementation: one separate save with a human national manager; capture pool membership and buckets, close/reopen the pool and compare without advancing time, then manually add one known eligible player and compare the native list/UI. For the additive prototype, retain that manual entry and verify it survives a per-nation rebuild plus append; confirm the country-only effect, eligibility, UI notification, save/reload and no duplicate indices. The present work does not request or attach to an open game, and does not claim this test passed.
