# Native table load refusal -227, 30 November 2026

The actual held FM20316 load of GraTestowaFull 15.fm (19 November 2009) authenticated its companion, then failed complete-table validation before coefficient acknowledgement. Belarus COMP7483354 has 16 correctly sorted rows. TEAM1800260030 is canonical but not the CLUB first TEAM; the read-only native prefix reports DWORD+3C=3. It must remain in the complete sporting table and outside UEFA qualification eligibility.

The two-source correction reads compact UID/type byte pairs from already captured canonical TEAM prefixes. It validates positive unique UID/pointer, type1..255, first-team separation and container bounds. Complete and retained rows accept these observed excluded TEAMs; missing senior type0, unbound/duplicate IDs and invalid order still refuse. The eligible club map is unchanged. TableRow and retention/archive/INI formats are unchanged; the actual old table merges without rewriting rows or provenance. No source DB or user save was modified.

Evidence: RESULT.json; SNAPSHOT_FINAL.json; TABLE_CHECKS_FINAL_RESULT.json (20); barrier-cases/RESULT.json (14); COMPATIBILITY_INITIAL_RESULT.json (32). The legacy initial-evidence compatibility fixture is not applicable to the active 2009 plan; the two original initial-season saves pass. An initial row-metadata design conflicted with the old immutable archive and was discarded before packaging.

Package: `J:\FM08dev\Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653\FM08-Extended-Launcher-X54-TableReadFix`. Actual ReadOptional/private Resolve17 pins pass; controller/native/rates/approval match. Native DLL is unchanged from FinanceMemoryFix. Build-only copies restore three original UI source hashes and reconstruct the fourth with identical decoded IL, locals and exception regions. No unrelated new viewer behaviour is included.

STATIC/OWNED and read-only live observation PASS. Fresh FM reload PENDING. The earlier -72 failure still needs replay and its detailed subcause has not been established. This fix does not claim to resolve it. Do not hotpatch or save the held attempt; use a fresh process and existing GraTestowaFull15. User-facing error-dialog redesign remains pending.

Evidence directory: `FmLauncher/data/research/UEFA_MODERN_FINANCE_20261120/load-table-hold-20261130`.

## Follow-up: shared canonical team classification ? user requested 30 November

TODO, not a completed universal implementation. Reuse one source-bound model across consumers: CLUB identity, canonical TEAM identity, CLUB first-TEAM relation, observed native TEAM type, and separately derived eligibility for the requested competition. A complete domestic sporting table retains all canonical participants, including secondary teams. Eligibility filters must never truncate the sporting table, rewrite history, promote a secondary team to first-team identity or silently replace it with its parent. Never infer team type from a name, UID range/suffix or the heuristic ReserveHeuristicOnly. Do not equate every nonzero native type with a specific reserve/youth category without evidence. Unknown type/relations require a precise diagnostic, not silent exclusion or automatic creation.

Planned scope: allocation and retained domestic tables; database TEAM/CLUB exports and indexes; manager/player club-target selection; era-preserving EXT conversion and source retention; superleague membership. Existing UID-specific decisions remain identity decisions, not general classification rules. Technical matrix must cover a secondary team in a completed league, several teams of one CLUB, missing first-TEAM entries, unknown/senior type0, actual roster target versus owner, restart and old companion readback. Apply fixes to shared classifiers and consumers as evidence warrants; this is not authorization to edit accepted database records.

Runtime confirmation: user reported loaded; owner-20261130-155003963.log for FM22712 under controller95fd57fb reports authenticated world/date, coefficient readiness and `UEFA native/managed restore complete; gameplay released` at 15:50:54Z. This proves the -227 load block is passed. It does not prove resolution of the earlier -72 financial hold.

Separate open observation: at 15:50:54.449Z the passive domestic table retention probe logged `Nonunique completed domestic ranking` and postponed the observation. No game block was reported. Competition UID and exact duplicate keys are not yet known; capture them and determine native ordering semantics before changing guards. Do not assume duplicate qualification keys imply duplicate TEAMs or loosen identity/complete-table checks. Include COMP UID/season and problematic keys in future diagnostics.


30November follow-up outside FM: shared TEAM01 model and source/frozen-snapshot diagnostics are implemented in Workbench/team_identity.py,optional queue preview. Evidence Workbench/runs/TEAM_IDENTITY_DELIVERY_20261130.json. Frozen40855canonical rows match the production reader;all72sporting rows retained including the exact Belarus secondary case. This does not update the active launcher or complete DAT firstTEAM/type mapping;700legacy source FAMILY tail fallbacks remain unproved.
