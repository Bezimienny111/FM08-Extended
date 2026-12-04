# Incremental squad and transfer update pipeline

19 November 2026. Analysis and offline prototype; no database migration.

## Suggested canonical knowledge-base / engine-map status entry

###19November2026 — incremental transfer source updates (SOURCE/LIVE HTTP/OFFLINE; no FM engine change)

Investigation: `FmLauncher/data/research/TRANSFER_DELTA_UPDATES_20261119/REPORT.md`. Pinned external source felipeall/transfermarkt-api HEAD `71aa75ecd708e5c8c283c4af5968dd370777b3f8`; installed SDK5.0.0 hashes in LOCAL_SOURCE_MANIFEST.json. No new FM EXE address, binary edit or engine behavior is inferred.

Public demo history returned503/upstream403, while one direct local request to the SDK's `/transfer/history/player/123220` returned200 and14 events. Genuine response/hash retained in local-upstream-probe-115741104999. Local SDK/recording transport is the recommended primary route; demo is not a working primary collector. This is one live history, not global coverage proof. No credentials or API-FOOTBALL calls used.

Installed club_players automatically fetches per-player histories: include that fan-out in request estimates and retain raw responses. Lower-level club_squad can support cheaper membership discovery. No club-wide transfer-history or global changed-since method was found in the inspected SDK. Net membership differences miss a loan plus return between releases. Complete tracked-person ledgers need each tracked history per cycle; previously unknown arrival-and-departure between snapshots still requires a club registration/transfer feed. Do not claim all-world completeness.

Offline transfer_delta.py accepts SDK aliases and raw internal history captures, keys events by(playerTMID,eventID), separates pending/revised/missing events, never treats an omitted source record as retirement and never infers loan buy prices from transfer fees. Current-parser validation is in VALIDATION_FINAL_*.json; real-capture CLI replay is retained separately. The derived before-fixture is not a historical monthly observation. No FM writer, person creation, network automation, schedule or new database was implemented.

Next: consolidate approved canonical TMID/UID registry including prior duplicate retirements; extend the existing shared append-only transport; calculate guarded final owner/borrower state; batch explicit native transfer/loan operations into separate new CLASSIC and EXT copies. Missing quick operations include proper free-agent release and loan return with unchanged owner; do not misuse retirement or dummy-club transfer. Preserve wages/CA/PA/traits/clauses unless explicitly changed. Real-world event dates and FM-calendar projection remain separate. SI/new-career/season are untested for this feature. No shared map/checkpoint was edited by this subtask; parent integrates this entry into the canonical documentation and mirror.
