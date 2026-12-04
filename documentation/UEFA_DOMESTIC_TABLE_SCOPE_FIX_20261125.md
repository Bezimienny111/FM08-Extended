# Completed domestic table scope correction


## 25 November 2026: completed non-UEFA table blocked G reload

Actual reopened GUI2132/FM14144, original EXE157f484b, nativea7b4d790,
managed935b0cc1. Native load path is UEFA_CLUBINFO_G.fm,20July2010.
Envelope/world/date authentication succeeded; matched-load coefficient restoration
then failed with "Unproven completed full domestic table" and native hold-227.
Passive evidence found one completed kind0 table, COMP102421/season2009/20rows,
NATION1649 outside the53ranked UEFA associations. The collector exported it as a
European completed table; the strict decoder correctly rejected the missing UEFA
association identity. This is a collector scope bug, not proof of save corruption.
Raw evidence: UEFA_LAUNCHER_INTEGRATION_20261124/LOAD_DOMESTIC_FAILURE_20261125_222914/.

Correction only in UefaAnnualNativeInputReader.Capture: read the actual existing
53-association seeder first, scope completed-table extraction to those canonical
NATION pointers before touching foreign COMP_STATS, and report excluded UIDs.
All COMP/TEAM/CLUB inventories, native roles, rankings and retained histories stay
identical. European completion, canonical owner/pointer/rows checks remain strict;
UefaAnnualInputSnapshot decoder was not weakened. Native COMP fields remain
+D8season,+E4completed,+E9kind,+E0stats; no new address discovery, ABI or save schema.
No club, database, salary, sporting-plan, native patch or payout policy change.

Unchanged source baseline rebuilt exactly935b0cc1. New managed SHA256:
7c88528384f7b93c33a7301617a34adfa015896287a97e9975371f0459c99e4a.
Actual passive comparison20checks PASS: old reader/decoder reproduces rejection,
fixed reader/decoder accepts same held world without reading the foreign table;
inventories/histories unchanged. Detached owned European table remains accepted;
wrong pointer, missing completion and duplicate teams still refuse. One initial
test fixture expected identical foreign TableStatus despite intentionally omitted
foreign table reads; corrected that expectation only, retained failed evidence.
Existing managed save/load barrier14checks PASS with actual G companion1511credits.
These are collector/decoder and owned barrier proofs, NOT a complete corrected FM
reload or future2011holiday acceptance. Evidence: domestic-scope-fix-20261125_223129/
checks2/actual/RESULT.json and save-load-checks/run.stdout.log.

New private package DomesticScope_20261125_223650 prepared under the existing
portable parent. Nativea7b4 unchanged;16typed runtime pins and25EXTdatabase members
verified. Existing INI/JSON copied byte-identically; no schema change. Proof/helper
hashes updated in NEW manifests; previous package retained. Full live load PENDING.
User close requested for FM14144 without saving; then gracefully close only own
old GUI, recheck current settings, open new GUI and load existing G. No fresh
career/editor or repetition of earlier seasons required. Do not reset the held
live process or hotpatch it. Long-holiday target4September2011 remains unproven.


### Corrected scope GUI opened after user closed FM

User confirmed FM closed; verified no fm.exe. Previous own GUI2132 closed
normally; final INI/JSON rechecked/copied without schema changes. Corrected
DomesticScope_20261125_223650 GUI16448 opened, controller7c885283/nativea7b4.
No automatic FM start. GUI_START_20261125_223840_7301.json records launch.
User NEXT: PLAY, load existing UEFA_CLUBINFO_G.fm, pause without save/holiday;
verify native load release and1511receipts. Full corrected FM reload still PENDING.


## Corrected G reload accepted in FM - 25 November 2026

User loaded UEFA_CLUBINFO_G.fm under corrected7c885283 GUI16448/FM17084 and
unchanged nativea7b4. Actual journal confirms world/date match, coefficient
readiness, completed native/managed restore and gameplay release. Passive capture
annual-progress-retry-20261125-224039-317068 confirms20July2010, completed inactive
loadphase7, runtime last_error0. Actual compiled store/domain/world validators
accepted G SHA c7db8b01007587f23f304e4e2bcae4e096ca6062ab17f1525eb637d80430f3c0,
316149914B. Matched compressedV2companion1363418B contains23496644logical bytes.
All finance/qualifying/cards bytes EXACT to the loaded process. Financial years
2007/2008/2009 retain505/502/504credits (1511total), with108TV receipts each and
unchanged853m/198m/57mEUR pools. No repeat payout. New qualifiers are season2010;
last completed phase remains2009 until2010phase activation, as designed.
Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/CLUBINFO_G_AUTH_20261125_224154/RESULT.json.
An earlier helper incorrectly required phase year2010 rather than completed2009
alongside new qualifier2010; corrected only the helper assertion, failed output
preserved. No production sporting/year conversion change.

The non-UEFA completed-table scope correction now has actual FM reload proof,
not just passive decoder/owned test evidence. Further annual play with the new
managed reader remains pending. User may continue the approved long holiday
from G to4September2011, preserving G; no intermediate saves/reloads requested.
Pause at target before a final new save; on error leave process open for readout.
Four secondary topics have not resumed in this correction turn.


## 26 November 2026: long holiday reached 4 September 2011

RUNTIME a7b4/FM12236 with corrected managed7c885283/GUI8368, pinned original
EXE157f484b. Exact date4September2011, last_error0. Current2011qualifiers:
all19nodes complete,208native decided ties match recorded winners/routes and
native participant statistic unions. Three earned fields36each,108globally
unique clubs. Rooted native calendar has all396phase fixtures exactly
(144CL/144EL/108Conference), including resident2012; no gaps/duplicates.

Frozen allocation summaries retain2007..2011 and current233unique entrants.
Italy uses actual completed career table (not reputation fallback):5CL/2EL/1CF;
EPS previous-season rank2/access rank2,20375milli. Italy's current selected clubs
and places differ from first season. All53federations represented:7actual,
46approved frozen reputation fallback; do not label those46as actual league results.
Native spring2011 trophy records (phase season2010) identify CL1099Milan,
EL1135Inter, CF1518. All three received correct2011entry routes: CL/ELholders
inCL, CFholder inEL, each once. SuperCup2011 has Inter/Milan and is completed.
DATABASE+8C currently exposes latest native annual records only. A first review
incorrectly expected every prior year there; corrected observation scope rather
than altering history. Full older physical/UI match histories were not re-audited.

Finance2 has completed years2007/2008/2009/2010 with505/502/504/504credits;
new2011field has286credits: total2301. All first1511receipt-year bytes from
G remain exact. Each completed year paid108TV receipts at frozen853m/198m/57mEUR
pools.2011has108entry receipts,178qualifying receipts, frozen matching36-club
TV quotes and zeroTVpaid before season end. This is receipt/quote evidence,
not fresh per-club bank delta or every native XML prize audit.
Evidence: UEFA_MODERN_FINANCE_20261120/annual-progress-retry-20261126-101218-696808/
LONG_TEST_REVIEW.json; qualifier-read-20261126-101300-693580/RESULT.json;
annual-calendar-hold-20261126-101300-122669/RESULT.json. Passive reads only.
Next: final long-test checkpoint NEW UEFA_CLUBINFO_H.fm, preserve G, pause;
actual H pair authentication pending. No further intermediate holiday checkpoints.
