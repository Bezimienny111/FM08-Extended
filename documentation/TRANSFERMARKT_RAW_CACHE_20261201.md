# Transfermarkt raw transport work

1December2026. B02 is partial;no current live pilot or importer.

Implemented:tm_source.checked_sdk verifies the exact66Python source files of installed transfermarkt-api5.0.0 against the retained9November capability proof. HTTPX0.28.1 is version-pinned;transitive dependencies/native modules are not claimed fully audited. tm_source.retained_http_fixture verifies the pinned HTTP manifest,each indexed body length/SHA256,and refuses conflicting duplicate request bodies. The old60public GET responses include32transfer-history endpoints used internally by the SDK. No responses were refetched.

Six tests and actual retained fixture read PASS. Delivery:runs/TM_SDK_BINDING_DELIVERY_20261201.json. Source config/test/preflight code is in the new Workbench;old probe and raw bodies remain untouched. Original headers are absent. The source-recorded timestamp is the aggregate original report time,not an invented exact receipt timestamp.

## Original transport requirements (implemented offline below)

- Inject one httpx.AsyncBaseTransport below the SDK so internal roster/history requests are captured before normalization.
- Durable raw bodies and immutable attempt receipts,request/status/hash/byte limits and original fetch metadata. Do not silently replace an HTTP error with an empty roster/history.
- One explicit cycle namespace binds SDK/source version and collection cutoff. Resume reuses validated responses of THAT cycle;new monthly cycles must not silently reuse old current-roster responses as fresh data.
- Bound request count,parallelism,start spacing,per-request timeout,retries/backoff;403/429/WAF stop further upstream attempts and remain recorded.
- Keep failure/retry/partial responses,distinguish valid-empty from missing/failed,show coverage/request costs. Failed/missing HTTP never authorizes a PLAYER release.
- Deduplicate concurrent identical requests and guard one writer per cycle. Use a standard OS-released lock with a persistent file;do not delete project/cache files. Cache/body corruption refuses before reuse.
- Offline replay uses the authenticated60responses and a transport that cannot open sockets. Verify an actual SDK club_players call captures its internal histories,then restart a client and prove cache reuse without upstream requests. Retained JSON replay headers must be explicitly synthetic,not presented as observed original headers. Preserve source age through the SDK transfermarkt_fetched_at datetime extension.
- Real collection remains gated OFF by config/transfer_cycle_policy.json;no automatic schedule/publication or real pilot before the user's post-winter decision.

This transport will feed the existing source movement/UID review flow. It does not replace explicit PLAYER identity selection,contract facts or independent paired native readback.


## B02 durable raw transport and actual SDK restart - 1 December2026

New tm_transport.py records each attempt before invoking the injected backend,then retains raw/partial bytes,HTTP status,errors,source time and receipts before normalized data reaches the SDK. Append-only receipt hash commit markers separate complete records from interrupted attempts;interrupted attempts still consume the request budget. One OS-released cycle lock prevents concurrent writers. Identical concurrent requests share one response. SDK/source/cycle/limits are pinned in the immutable namespace;different cycles require different folders. Raw/body corruption refuses reuse.403/429/WAF stop future attempts,including restart after interruption between receipt and block-file write. Cache hits remain available. Transport close cancels/drains attempts and records cancellations before releasing the cycle lease.

Defaults:100attempts per cycle,3attempts per request,0.5second start spacing,20second request timeout,1second exponential retry backoff,8MiB retained body cap,3concurrent calls.21transport tests plus6SDK/source tests PASS,including HTTP retry/body retention,timeout,cancellation,partial cap,compression,writer crash release,namespace/corruption refusal and fresh cache use. Production decoded-memory bounds and live backend admission remain pending;this version only accepts explicit offline backends.

Actual installed transfermarkt-api5.0.0 club_players(9510,season_id=2026) consumed36of the authenticated old responses,including32transfer histories. A separate new Python process repeated the SDK call with a cache-only backend:36hits,0upstream attempts and byte-identical normalized output. Socket connect and default HTTP transport construction were blocked during both calls. Source fetch time remains9November2026;synthetic JSON replay headers are explicitly labeled because original headers were not retained. No claim of current roster freshness or broad live coverage.

Evidence:runs/TM_RAW_TRANSPORT_DELIVERY_20261201.json;final SDK proof runs/tm-raw-transport-20261201-b/sdk-replay/RESULT.json. Earlier -a/source versions are preserved. Protected41/40 source files,8legacy sources,16runtime roles+matrix and45user-SI files reverified unchanged. No FM access,network calls or database writes. Catalogue84. B02 stays partial:manual multi-club collector/coverage and UID-review integration remain next. Real collection/import stays OFF until the user's post-winter decision. Full original tooling goal remains ACTIVE and incomplete.


## B02 manual offline batch collector - 1 December2026

New tm_collect.py consumes an explicit schema1 RETAINED_OFFLINE plan with cycle,actual retained source_snapshot_date and named source-ID jobs. Supported SDK methods:competition_clubs,club_players andplayer_transfers. Repeated jobs,unsafe Windows device names,unsupported/live modes,foreign output/cache and source dates claiming newer freshness are refused. No name-to-FM-UID guessing,monthly scheduling or automatic import. Each job persists normalized observations with source time/output hash,request/cache cost and the underlying response references,including shared cached dependencies. VALID_EMPTY,MISSING_FIXTURE,NOT_FOUND,provider block,SDK failure and fatal/not-run remain distinct. An optional404dependency marks a source gap even when reused from another job. Fatal identity mismatch stops later jobs. None of these statuses authorizes a PLAYER release.

Ten collector tests PASS,including two independent roster outputs,source-age/cache attribution,partial coverage,HTTP404/block and plan/output refusals. Actual pinned SDK batch produced20league clubs,32squad players andtwo player histories with4/14movements from the old9November sample.45retained backend reads+4cachehits in the first process;49cachehits/0backend reads in a separate new process,with identical normalized outputs/source times. A separate actual missing-fixture batch retained one successful job and one explicit missing job,produced no empty replacement/releases and exited2;complete batches exited0. The socket/default-network transport guards remained enabled. This is observation/job coverage,not independent proof of all real source entities/contracts.

Evidence:runs/TM_BATCH_COLLECTOR_DELIVERY_20261201.json and final runs/tm-collector-20261201-b/RESULT.json. Earlier-a/code versions retained. Protected41/40source files,8legacy sources,16runtime roles+matrix and45user-SI files reverified unchanged. Catalogue85. Current next step is an independently authenticated observation consumer before movement/UID planning. Live backend,production decode memory bounds and actual post-winter cycle remain pending. The full A01-D10 goal remains ACTIVE and incomplete;current FM was not accessed.
