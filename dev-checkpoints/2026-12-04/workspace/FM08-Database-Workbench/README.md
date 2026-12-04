# FM08 Database Workbench

<!-- current-workbench-status -->
## Current verified tool status - 1 December 2026

- Technical writes: `batch_plan.py prepare/check` -> `batch_execute.py`; own CLASSIC and EXT sources stay separate. Native-tail paired22actions/13operations passed;accepted source databases unchanged.
- Current TEAM source model/preview and superleague source gate: `runs/TEAM_SHARED_SOURCE_MODEL_DELIVERY_20261201.json`;current schema2 models/overviews under `runs/name-readback-fix-20261201-a` (source list proof retained from `runs/team-shared-model-20261201-b`).43tests and266346independent readback checks each. Source facts never stand in for observed runtime eligibility.
- Exact stage map:`STAGES.json`;catalogue:`config/tool_catalog.json` (69components). Older status paragraphs below are historical and superseded only within the explicit scope of later evidence.
- New superleague draft requires `--teams`;native preparation restores its gate. Fixed20membership unchanged;new buffer hashes match earlier technical copy. No playable-superleague/runtime admission.
- Remaining:other TEAM kinds and source-target/transfer/EXT/retention consumers,global PERSON/chronology,C06 final portable/runtime/catalog admission after actual SI readback PASS,and D05 exclusively-superleague activity/runtime. Actual foreign-era facts and FM acceptance remain open. Real transfer pilot deferred until after winter window.
- Continuous tooling goal ACTIVE. No current career/FM access under this delivery,no deletion or accepted-source edits.
- EXT source consumers: `runs/CONVERTER_TEAM_SOURCE_GATE_DELIVERY_20261201.json`;both schema2 candidates,seven named roles,four source-bound seeds and C06 gate checks PASS. Full tables retain secondary TEAMs;84tests. Current guarded source inputs and actual SI/native readback are refreshed;final deployment/runtime and remaining writer gates remain pending.
- Common destination gate: `runs/TRANSFER_TEAM_SOURCE_GATE_DELIVERY_20261201.json`;both source-model flags required for new transfer/loan/manager targets,native full source-frame checks.22actions/13ops each,fourDATs exactoldfixture,134tests/27binarychecks/6pre-output refusals. Historical standalone probes not newly admitted.
- Latest C06:full modern/stock game footprints590files EACH copied;actual catalog ON/OFF contract and existing Program.Main GUI entry verified. See `runs/CONVERSION_ASSETS_CATALOG_GUI_DELIVERY_20261201.json`. One assembled private package/configuration/startup and actual FM/target admission remain pending.
<!-- end-current-workbench-status -->


Nowy warsztat, rozpoczęty 30 listopada 2026. Stare narzędzia pozostają zachowane w FM08-Database-Tools. Ten katalog zawiera nowe wejścia, rejestry, testy i wyniki; nie jest kopią starych badań ani nowym formatem bazy FM.

Pierwsze polecenie jest wyłącznie odczytowe względem baz:

```powershell
python -B FM08-Database-Workbench/workbench.py snapshot
```

Wynik w nowym `runs/<unikalny-id>`: rejestr źródeł z hashami i dowodami, katalog aktualnych komponentów i pomiar czasu. Brak zgodności źródła z dowodem daje odmowę akceptacji. Sam snapshot nie daje statusu SI/FM dla nowego importu.

Katalog rozróżnia sprawdzone wcześniejsze funkcje od dopuszczenia do nowego wykonawcy. Stary edytor zawiera ścieżkę usuwającą XML metadanych; nowy warsztat nie uruchamia go ani starych writerów. Przed wykonaniem zapisów potrzebny będzie osobny bezpieczny adapter i audyt helperów.

Plan nadrzędny: `../FmLauncher/documentation/DATABASE_WORK_PACKAGES_20261130.md`.
Instrukcja pracy: `OPERATOR_RULES.md`. Status etapów: `STAGES.json`.

Nie usuwać plików, katalogów ani nie dodawać cleanup. Wyniki, także nieudane, zachować. Wspólne zmiany baz kierować do nowych kopii obu własnych źródeł CLASSIC i EXT.


## Odczytowy indeks zawodnik?w

`native_export.py --source <jawna-baza> --output <nowy-katalog>` przygotowuje odizolowany build parsera ze starych ?r?de?, blokuj?c metadane-delete i uruchamianie zewn?trznych proces?w w kopii. Starych ?r?de? nie zmienia. Nie u?ywa BuildPlayerList z polami przyk?adowymi. Eksport obejmuje odczytane profile PLAYER, nie ca?y ?wiat os?b/staff.

`player_index.py build --export <eksport> --output <nowy-indeks.sqlite>` buduje indeks. `player_index.py find --index <indeks.sqlite> --query <UID-lub-nazwisko>` sprawdza zgodno?? ?r?d?a i wyszukuje rekordy. Aktualny indeks schema2: runs/x54-player-export-20261130-c/players.sqlite. Starsze pr?by zachowano; ich schema1 nie jest przyjmowana przez bie??c? wyszukiwark?.

338421 odczytanych profili X54; w 1551 brakuje obu potwierdzonych referencji imion, co wida? w NameStatus. Relacja klubu ma status kandydata i nie upowa?nia do transferu. Por?wnanie wcze?niejszych eksport?w obu ga??zi wykaza?o jedn? r??nic? imienia UID7740741 ? do dalszej weryfikacji, bez samowolnej korekty. Zobacz runs/PLAYER_INDEX_PAIR_REVIEW_20261130.json. B??dy kompilacji/odmowy i fixtures pozostaj? na dysku.


## Kolejka wskazywania UID (CLI)

`uid_queue.py prepare --delta <delta.json> --index <schema2.sqlite> --lineage <jawna-linia-bazy> --output <nowa-kolejka.json>` przyjmuje istniej?cy wynik transfer_delta.py. Zachowuje kandydat?w, przysz?e ruchy i przypadki do sprawdzenia jako odr?bne typy.

`uid_queue.py export-csv --queue <kolejka.json> --output <nowy-arkusz.csv>` daje kolumny action_id;UID. Po wpisaniu UID: `uid_queue.py resolve --queue <kolejka.json> --assignments <arkusz.csv> --output <nowa-wersja.json> --actor <?r?d?o-rzeczywistej-decyzji>`.

Resolve wymaga UID w ka?dym przekazanym wierszu; dla cz??ciowego rozstrzygni?cia nale?y przekaza? podzbi?r wierszy z UID. Kolejka i historia pozostaj? w kolejnych plikach, stara wersja nie jest nadpisywana. Wskazanie to?samo?ci nie zatwierdza transferu/umowy. Nie wpisywa? actor=user bez rzeczywistej decyzji u?ytkownika. Przypadki z niepewnymi imionami i zapisanym konfliktem ga??zi s? blokowane.

Zarchiwizowany rzeczywisty odczyt da? kolejk? runs/transfer-uid-queue-real-capture-20261130.json i arkusz runs/transfer-uid-review-real-capture-20261130.csv, bez ?adnego przypisania UID. To test techniczny na dawnych danych, nie nowa miesi?czna paczka transfer?w. GUI oraz rejestr mapowa? mi?dzy kolejnymi cyklami pozostaj? do wdro?enia.


## Panel kolejki i rejestr mapowa?

`python -B FM08-Database-Workbench/queue_view.py --queue <kolejka.json>` otwiera panel dzia?a? i wyszukiwanie po nazwie/UID z kopiowaniem. Przycisk zapisuje now? wersj? wskazania to?samo?ci; ?cie?ka jest w statusie. Stary plik pozostaje. Zadania wyszukiwania/walidacji dzia?aj? w jednym w?tku roboczym, GUI nie uruchamia FM. To nowy panel kolejki, nie uko?czona przebudowa dawnego edytora WinForms. Nie ma przycisku zapisu transfer?w.

`identity_registry.py collect --queue <zatwierdzone-wskazania.json> --output <nowy-rejestr.json> [--previous <poprzedni.json>]` zachowuje wybrane to?samo?ci. `identity_registry.py reuse --registry <rejestr.json> --queue <nowa-kolejka.json> --output <nowa-wersja.json>` odtwarza wskazania dla tej samej jawnej linii bazy po sprawdzeniu UID/imion/dat. Zmieniona to?samo?? wymaga decyzji. Rejestr nie zmienia um?w i nie zatwierdza transfer?w. Nie zaimportowano jeszcze starych emerytur dubli ani rzeczywistych mapowa? z wcze?niejszych aktualizacji.

14 test?w PASS, w tym ukryty test GUI z zapisaniem i odtworzeniem decyzji na izolowanych danych oraz wyszukiwanie prawdziwego Kevina na pe?nym indeksie X54 (bez wskazania go w rzeczywistej kolejce). Dow?d runs/QUEUE_GUI_REGISTRY_VALIDATION_20261130.json.


## Relacje i stan przed zmian?

Nowy eksport `native_export.py` obejmuje tak?e kluby, kadry, w?a?cicieli/kontrakty, po?yczki, przysz?e transfery i emerytury. Aktualne kontrolowane pr?bki: runs/x54-relations-20261130-d i runs/x54ext-relations-20261130-d. Starsze relacyjne pr?by a/b s? historyczne; zawiera?y b??dne za?o?enie o OWNER/FAMILY i nie mog? by? u?ywane jako autorytet zapisu.

`relation_snapshot.py audit --export <katalog>` kontroluje powi?zanie plik?w ze ?r?d?em i pokrycie odczytanych graczy. `relation_snapshot.py inspect --export <katalog> --uid <UID> --as-of <data-FM>` pokazuje w?a?ciciela, kadry, po?yczki, przysz?e ruchy, emerytur? oraz powody sprawdzenia. Wynik zawsze ma write_authorized=false. Podgl?d u?ywa domkni?tego przedzia?u dat loan; nie dowodzi dziennego egzekwowania granic w FM.

Pole HUMAN w?a?ciciela jest indeksem TEAM, g??wny CONTRACT+31 referencj? FAMILY. Kandydaci FAMILY nie s? scalani. Zweryfikowany UID wymaga zgodno?ci indeksu, kontraktu i jednej typowanej to?samo?ci NAME-TREE. ReserveHeuristicOnly jest wskaz?wk? starego parsera i nie wyklucza dru?yn z mapowania. Wiele kontrakt?w/niepe?ne dane wymagaj? sprawdzenia, nie domy?lnej korekty.

16 test?w PASS i206342 niezale?nych kontroli surowych kontrakt?w. Pozostaje10703 nierozpoznanych uk?ad?w w?a?ciciela,121 wielokontraktowych oraz referencje os?b spoza eksportu PLAYER (17 loan,14 future). Jeden loan nie ma rozpoznanego celu TEAM. Pe?na obs?uga wszystkich typ?w PERSON nie jest jeszcze uko?czona. Ga??zie r??ni? si? pensj? Ronaldinho1683001569 (1500/2649 GBP tygodniowo), pytanie u?ytkownika dotyczy przysz?ych kopii; brak zmiany danych.


## Szybki podgl?d relacji w panelu

`relation_index.py build --export <eksport-relacji> --output <nowy-indeks.sqlite>` tworzy indeks klub?w, kadr, um?w, po?yczek, przysz?ych ruch?w i emerytur. `relation_index.py inspect --index <indeks> --uid <UID> --as-of <data-FM>` daje ten sam podgl?d co relation_snapshot.py.

Panel uruchomisz z `--relations <indeks-relacji.sqlite> --as-of <data-FM>`. Przy UID pojawi si? przycisk ?Klub / kontrakt / wypo?yczenie?. Kontrola wymaga dok?adnie tych samych plik?w ?r?d?a co kolejka UID; nie pozwala ??czy? podgl?du CLASSIC z innym snapshotem EXT. Nowy indeks u?ywa MEMORY journal/temp, ?adnego cleanup. Przy zmienionym ?r?dle lub eksporcie wymaga odbudowy.

Aktualny plik: runs/x54-relations-20261130-d/relations.sqlite. Przyk?ad panelu: `python -B FM08-Database-Workbench/queue_view.py --queue FM08-Database-Workbench/runs/transfer-uid-queue-real-capture-20261130.json --relations FM08-Database-Workbench/runs/x54-relations-20261130-d/relations.sqlite --as-of 2007-07-01`. Kolejka jest archiwaln? pr?b? techniczn?, a data s?u?y wy??cznie odczytowemu podgl?dowi.

Podgl?d Kevina na pe?nym indeksie da? wynik identyczny z CSV:3,1975s?0,5014s przy kontroli ?r?d?a. To jeden pomiar warsztatu, nie pomiar szybko?ci kariery FM. Dwa nowe RelationIndexTests i ukryty panel PASS. Pe?ny discovery zosta? odrzucony przez auto-review z obawy przed niezweryfikowanym cleanup; po kontroli zale?no?ci uruchomiono konkretn? klas? bez kasowania. Pozosta?e wcze?niejsze wyniki test?w zachowano.


## Pierwszy adapter zapisu ? wy??cznie pr?by techniczne

`transfer_fixture.execute(...)` przyjmuje jawne akcje z UID, oczekiwanym w?a?cicielem, celem i dat? FM. Nie jest poleceniem produkcyjnej aktualizacji. Plan wymaga purpose=TECHNICAL_FIXTURE_NOT_FOR_RELEASE; wynik zostaje poza katalogiem baz gry i ma WORKBENCH_TECHNICAL_FIXTURE.json z NOT_FOR_GAME_OR_RELEASE. Nie przekazywa? tych folder?w jako nowej wersji bazy.

native/BatchWriter.cs u?ywa istniej?cego SyncClubAssignmentsBulk w odizolowanym buildzie bez kasowania metadanych i zewn?trznych uruchomie?. Pierwszy zakres: istniej?cy gracz z jednym kontraktem, potwierdzonym w?a?cicielem i pojedyncz? kadr?, bez wypo?ycze?, przysz?ych ruch?w, emerytury i zaleg?ej daty kontraktu. Nieobslugiwany przypadek daje odmow?; pe?ny zakres nadal obejmie go w kolejnych etapach. Nie ma tworzenia PERSON ani domy?lnego nowego kontraktu.

Kontrola inverse sprawdza ca?y PEOPLE poza HUMAN TEAM/dat? do??czenia i FAMILY kontraktu. SERVER jest hashowany po wy??czeniu wy??cznie obszar?w kadr, a dok?adna delta cz?onkostwa jest sprawdzana niezale?nie. Pozosta?e umowy/p?ace/CA/PA/loan/future/retirement zachowane.

Pr?by: transfer-native-probe-20261130-a (jeden profil), transfer-native-probe-20261130-b i transfer-native-probe-ext-20261130-b (dwa profile, w?asne ?r?d?a obu wariant?w). Niezale?ny verify_transfer_fixture.py sprawdzi? wszystkie338421odczytane profile ka?dego wariantu. Zbiorczy dow?d runs/PAIRED_TRANSFER_PROBE_20261130.json. SI/kariera nadal PENDING. Cztery nowe czyste testy BeforeStateTests PASS, bez cleanup. Historyczne raporty skopiowane ze ?r?d?a do fixture nie s? akceptacj? nowej zawarto?ci; autorytatywny status jest w WORKBENCH_TECHNICAL_FIXTURE.json i raporcie pr?by.


## Techniczne pr?by po?yczki i powrotu

loan_fixture.execute(index, actions, new_run, operation) u?ywa tego samego fixture-only adaptera i nowych kopii. operation: loan albo loan-return. Nowa po?yczka wymaga jawnego UID rekordu, docelowego TEAM UID, dat FM, recall, numeru koszulki, udzia?u p?ac i raw opcji wykupu. Nie odgaduje tych warunk?w z op?aty transferowej. Powr?t wskazuje dok?adny istniej?cy rekord; nie usuwa przysz?ych transfer?w i nie przenosi w?asno?ci.

Native ApplyNativeLoans/RemoveNativeLoans to zmiany rekord?w w kopii bazy, nie kasowanie plik?w. Stare ?r?d?a zachowane. Wymagana pojedyncza zgodna kadra w?a?ciciela i jeden kontrakt. Uk?ady wielokrotne, nielogiczne daty, nieznany w?a?ciciel i nak?adanie na przysz?y transfer daj? odmow?. Globalny UID nowego rekordu sprawdzany w PEOPLE/SERVER/CLIENT i w tej paczce. Brak tworzenia PERSON.

verify_loan_fixture.py niezale?nie por?wnuje ca?y rozwini?ty PEOPLE, wszystkie kadry/kontrakty/profile/futures/retirements i dok?adne wiersze/warunki loan. Usuni?cie ?rodkowego rekordu dopuszcza wy??cznie reindeksacj? pozosta?ych RecordIndex. Create?return odtworzy? ca?e rozwini?te PEOPLE i SERVER. Tworzenie przetestowano na CLASSIC/EXT, powroty dot?d tylko CLASSIC. Dow?d runs/LOAN_PROBE_VALIDATION_20261130.json. Ka?da pr?ba ma w?asny hash faktycznie u?ytego writera; p??niejsze wzmocnienia nie s? automatycznie dowodem ponownego przebiegu wszystkich wcze?niejszych scenariuszy. Aktualizacja istniej?cej po?yczki oraz SI/FM pozostaj? do wykonania.

Przy ?a?cuchu fixture poprzedni marker techniczny jest kopiowany do nowej historii, nie kasowany i nie nadpisywany w ?r?dle. Wyniki nie s? bazami do gry ani gotow? paczk? aktualizacji.


## Release and existing loan update (technical fixtures)

`release_fixture.execute(index, actions, new_run)` requires action_id, uid, expected_owner_uid, effective_date_fm. It leaves an active free player, without retirement. `loan_fixture.execute(index, actions, new_run, "loan-update")` requires expected_loan_record_index/expected_loan_uid and all new loan terms instead of loan_record_uid. The existing record identity is preserved, including legacy -1. No default contract, new PERSON or inferred fee.

These API calls remain TECHNICAL_FIXTURE_NOT_FOR_RELEASE. Dates describe the requested snapshot; release/return are not scheduled future events. Complex loans/futures are refused for review. Sources and old tools remain unchanged. Paired release proof: runs/PAIRED_RELEASE_PROBE_20261130.json; update proof: runs/LOAN_UPDATE_PROBE_VALIDATION_20261130.json. SI/FM and common mixed production plans pending. `relation_index.inspect_many` shares one pinned-source validation for a group; per-UID inspect remains compatible.


## Mixed technical package

`python batch_plan.py prepare --registry <sources.json> --classic-index <CLASSIC.sqlite> --ext-index <EXT.sqlite> --lineage <lineage> --batch-id <id> --actions <actions.json> --output <new-plan.json>` creates a new pinned plan. `python batch_plan.py check --plan <plan.json>` reconstructs its expected states without native writes. Every action has operation and depends_on, plus the explicit fields of its existing fixture operation. Five operations currently supported: transfer, release, loan, loan-update, loan-return. One action per UID; chronological same-player planning is not yet implemented.

`python batch_execute.py --plan <plan.json> --output <new-paired-run>` performs technical copies of both own sources and independent readback; failure retains logs and never admits a partial pair. NOT a production import command. Actual example plan: runs/mixed-fixture-plan-20261130-a.json, five fictional operations. Pair proof: runs/mixed-native-pair-20261130-a/RESULT.json. SI/FM pending. No real transfer pilot now: see config/transfer_cycle_policy.json, deferred until after the winter window. Exact cutoff and leagues are not selected.


## Offline movement timeline

`python movement_timeline.py --queue <UID-queue.json> --relations <relations.sqlite> --club-map <reviewed-map.json> --baseline-real YYYY-MM-DD --cutoff-real YYYY-MM-DD --as-of-fm YYYY-MM-DD --output <new-report.json> [--fm-dates <real-to-FM-dates.json>]` prepares current-owner/playing-club timelines. Club map: schema1,lineage,entries keyed by TM club ID, each with kind CLUB,uid,evidence (or explicitly reviewed FREE_AGENT,uid null). No automatic free-agent ID/name guessing. FM map is an explicit ISO-date object, never an automatic calendar shift. A UID selection alone does not approve a transfer.

Report candidate_actions may feed batch_plan.prepare only after operation/date/terms review. Multi-event histories stay in players[].trace/source_events; the native writer currently accepts one final supported relation operation per UID. An existing baseline loan followed by a permanent move, active loan terms and free-agent contract creation remain explicit review/pending cases. No history import or complete-source guarantee. Actual transfer pilot is still deferred. Evidence runs/MOVEMENT_TIMELINE_VALIDATION_20261130.json.

## Converter intake only

`python database_inspect.py --source <FM08-db-folder> --output <new-report.json>` reads full source hashes, metadata, type-specific headers and main compression. It refuses actual FM07/single save files/incomplete inputs, uses explicit declarations rather than suffix and never converts or changes source data. recognized_format=true is still only a candidate; conversion_ready stays false. Native tables, target UEFA profile and safe apply/finalize remain next. Evidence runs/CONVERTER_INTAKE_VALIDATION_20261130.json. Reports without -b from the first real matrix retain the superseded uniform history-header hypothesis.


## Exact EXT target profile

`python ext_profile.py build --package <reviewed-launcher-folder> --reference-ext <known-reference-EXT> --output <new-profile.json>` freezes the target16active inputs, two initial seasons,359required club UIDs, COMP/name/retention requirements and catalog/source component pins. `python ext_profile.py check --profile <profile.json>` reconstructs and compares the complete artifact. The current matrix supports one exact reviewed TransferGuard revision; changes require new reviewed source/input revision rather than hash replacement. Existing pure data validators run in a separate managed checker, without FM.

CURRENT profile: runs/EXT_TARGET_TRANSFERGUARD_X54_V1_20261130-c.json. Older unsuffixed/-b profiles are superseded and refused by the refined producer. Evidence runs/EXT_TARGET_PROFILE_VALIDATION_20261130.json; per-requirement gates in runs/EXT_TARGET_REQUIREMENT_GATES_20261130.json. This is requirements/input validation, not database conversion. conversion_ready=false until typed native checks, foreign UID/era decisions, new copy/readback, SI and finalization/runtime gates pass.

Preserve original SPORTING stage-name UIDs in target XML.186..199 are presentation aliases in CLIENT/SERVER/LANG; never install the legacy stage_uefa_round_names.py rewritten XML output. Known source functions may be reused only through an audited data-only adapter. The target records exact20-language writer constraints and all source hashes; unknown layouts remain explicit review cases. Real transfer pilot remains deferred until after the winter window.

## Typed conversion audit and UID plan

`python conversion_audit.py --source <database> --relations <bound-relation-export-folder> --profile <exact-target-profile.json> --output <new-report.json>` checks complete CLIENT/SERVER COMP mirrors, typed STAGE_NAME identities, twenty LANG blocks and the initial359 TEAM-to-FAMILY/name bindings. It reuses only the audited pure COMP/name readers, not historical import CLIs. Source inventories and parser hashes are retained. LANG trailing payload is hashed/preserved but not decoded; country indices remain source-local, never assumed NATION UIDs.

`python conversion_plan.py --source-audit <source-report> --reference-audit <EXT-report> --profile <profile.json> --output <new-plan.json>` rebuilds both audits and the exact profile before producing requirements. A conflicting occupied Conference/display UID blocks; another UID is never allocated silently. Existing exact EXT records are reused rather than duplicated. UID/name matches are identity candidates, not approval to inject modern clubs into foreign historical databases. This is a read-only requirements plan, not an apply command.

Current actual audits: runs/converter-typed-{classic,ext}-20261130-b.json; plan: runs/converter-uid-plan-20261130-a.json; evidence: runs/CONVERTER_TYPED_UID_VALIDATION_20261130.json. X54 has1332 COMP/185 STAGE_NAME, EXT1333/199, all359 required club bindings match, no occupied alias collisions. Ten targeted tests pass. Native NATION/domestic relation proof, era policy, copy-only transform/inverse, SI/catalog/package and FM acceptance still remain; conversion_ready=false. No source/database/game/launcher changes.

`python nation_export.py --source <database> --output <new-report-folder>` exposes complete230 NATION UID/index/name references using the existing guarded native reader, isolated as ReadOnlyNations. Generated projection changes only return fields, retaining all original name/table/footer checks. Independent Python readback verifies CLIENT/SERVER raw footers and LANG UID coverage. `python domestic_refs.py --audit <typed-report> --nations <nation-folder/RESULT.json> --profile <profile.json> --output <new-report.json>` rebuilds the audit and checks71 reviewed primary country roles plus359 FAMILY country references. Both actual X54 variants pass. Evidence: runs/CONVERTER_NATION_DOMESTIC_VALIDATION_20261130.json. Earlier pending native NATION/primary-role gate is closed for this own pair only; wider role/eligibility and foreign-era gates remain. COMP+24 is the observed local NATION-index field, uniquely matching all71 reviewed roles; the discarded+23 hypothesis is preserved in the candidate report. No new FM/runtime proof.

Foreign conversion policy is now approved: preserve source era and club identities (config/conversion_era_policy.json). Current requirement plan is runs/converter-uid-plan-20261130-b.json; earlier-a remains preserved. The modern X54 initial cohort is not a default for foreign/historical databases. Existing own modern inputs remain unchanged. A source-era input builder and reviewed compatible target revision are still needed before foreign conversion.

## Only-superleague resource inventory

`python competition_inventory.py --profile <exact-profile.json> --source <CLASSIC-folder> --output <new-report.json>` reads pinned original base/update802 EFA archives and native COMP IDs. It does not use the active modern runtime as a classic resource source. Actual base15/update7members share7paths; the union is15paths with10 standalone competition identities. CLASSIC contains1332 COMP IDs,1322 without a standalone original XML identity. Resource/menu absence is never interpreted as inactive simulation.

Evidence: runs/SUPERLEAGUE_RESOURCE_VALIDATION_20261130.json; source/owner matrix: runs/SUPERLEAGUE_ACTIVITY_MATRIX_20261130.json. The retained53-UEFA registry yields70 constructor edges plus1 Scottish XML-derived league role; it is not worldwide/current-live coverage. Three reader tests PASS. Global factories/resets/callups and actual suppression remain pending; deactivation_ready=false. User-approved scope is only superleagues without UEFA/national competitions. Pilot20club format remains a question, not approval.

Later decision: the user APPROVED the first pilot of one20club league,double round robin/38matchdays,no promotion/relegation. config/superleague_pilot_policy.json supersedes the pending-format sentence above. Club selection,host,finances,registration and friendlies/training remain unset. It does not approve a nationality rewrite or a finished multi-level system.

## C05 transformation proof in memory

`python conversion_probe.py --plan <current-plan.json> --profile <current-profile.json> --output <new-proof.json>` validates bound inputs and prepares CLIENT/SERVER/LANG buffers only. conversion_native.py adds the reviewed simple Conference record with a source-local new index and the14 typed aliases; every unchanged source byte must survive a complete inverse. conversion_language.py uses the reviewed label definitions and COMP record helpers while streaming one source/reference language pair at a time. It verifies alias payload AND flags against the reference, three target competition names, untouched suffixes and the complete per-language inverse including undecoded tail bytes.

Actual own X54 pair passed20languages and both native buffers, with zero DAT files written. Evidence runs/CONVERTER_NATIVE_LANG_IN_MEMORY_VALIDATION_20261130-a.json. Eight targeted tests include synthetic full-language idempotence/no duplicate, occupied-UID refusal and changed-era-policy refusal. Measured transform work: native7.61s,LANG28.72s; not total end-to-end conversion or FM performance. Whole reference buffers differ because the independently saved source variants also differ outside additions. Those baseline differences are preserved from SOURCE, not copied from reference or assumed semantically decoded; see runs/CONVERTER_REFERENCE_SOURCE_DELTAS_20261130.json. New payloads match the reference and full source-byte inverse remains mandatory. Actual database copy/readback,SI/catalog/package/FM and foreign sporting inputs are still pending.

## C05 technical copy and independent file readback

`python conversion_stage.py --plan <plan-b.json> --profile <profile-c.json> --source-registry <sources.json> --output <new-run-under-Workbench/runs>` creates one technical own-CLASSIC-to-EXT candidate outside game folders. Only CLIENT/SERVER/LANG are transformed; all other DAT/history/directive files remain exact copies. Native metadata changes only the display name. Old source manifest/checksums/report/XML remain under `_workbench_source_provenance`; newly written root metadata explicitly says NOT_FOR_GAME_OR_RELEASE, SI/runtime/catalog unverified. Files use exclusive creation; failed stages are retained and not admitted. Do not use this technical entry for foreign inputs or convert an EXT again.

`python verify_conversion_stage.py --run <stage-run> --baseline-export <source-relations-folder>` rehashes the candidate, binds actual DAT bytes to the full inverse proof, then invokes the isolated C# parser. All seven complete CSVs must equal the source baseline. Typed native COMP/LANG/STAGE/requiredTEAM and230NATION/71domestic checks run independently on files. Actual run `runs/conversion-stage-x54-20261130-a/RESULT.json` PASS:338421 parsed players,clubs/ownership/rosters/loans/future/retirement CSVs exact; PEOPLE/history unchanged;1333COMP/199stage names/20languages/359required teams. Eight targeted stage/readback guard tests PASS. Native copy gate closes for this own-source case only; SI,portable catalog/deployment,FM and foreign-era sporting inputs remain pending. Current result stays conversion_ready=false. No source or running game changes.

## Closed parallel superleagues and club overview

`python -B club_overview.py --source <CLASSIC> --nations <bound-nation-RESULT.json> --output <new-folder>` performs the isolated full-range type10 TEAM export and identity joins. Actual own X54:24290 full-range rows,all legacy rows exact,zero lower-bound omissions. This is not full coverage of other TEAM/PERSON types. TEAM/FAMILY differences remain reviews; the reserve heuristic is not an exclusion rule.

The20 pilot clubs are now APPROVED and frozen in config/superleague_pilot_policy.json. `python -B pilot_candidates.py --overview runs/x54-club-overview-20261130-a --output <new-check-folder> --check-approved` checks exact bindings/source/proposal without reranking or applying changes. Normal proposal mode refuses after approval. Seven targeted tests pass; runs/SUPERLEAGUE_CLUB_OVERVIEW_DELIVERY_20261130.json. Earlier notes saying club selection is pending are superseded.

Expanded leagues must be parallel,closed,and have no promotion/relegation.4x20/common80pool is an example; fixed membership versus draw/cadence and future custom-cup places/format remain undecided. First pilot remains one20club league without cup. See config/superleague_future_design.json and FmLauncher/documentation/SUPERLEAGUE_HOST_DESIGN_20261130.md. Original XML shape evidence does not establish runtime host/suppression support. No career or launcher changes.

## Superleague pilot draft and EFA override copy

`python -B superleague_pilot.py --overview <overview-folder> --source-audit <bound-native-audit.json> --competition-uid <unoccupied-UID> --output <new-runs-folder>` validates the approved20UIDs and source hashes. It prepares PLAN.json,league-stage.fragment.xml and fixture-count-model.csv. Actual run: runs/superleague-pilot-draft-20261130-a (draft UID1900000001,not allocated). The380-game/38-round model is not the FM fixture draw. The fragment is NOT installable without host/calendar/rule decisions and native membership changes.

`python -B efa_override.py --source <archive> --source-sha256 <pin> --plan <schema1-plan.json> --output <new-runs-folder>` stages existing XML overrides in a NEW comps.efa. Each overrides row declares member,expected_old_sha256,replacement_file,replacement_sha256. Exact case/path and old archive/content pins required. Old payload bytes remain; index entries retarget appended XML. Original archive never rewritten; no installer/deletion. Actual original802 comment-only probe: runs/efa-override-probe-20261130-a.

Seven new pure tests and actual occupied-UID refusal pass; runs/SUPERLEAGUE_PILOT_DRAFT_DELIVERY_20261130.json. Static frozen export E3BAC0 accepts2..100groups,so single-league pilot uses type=league. Generic parallel host and full suppression still unproved.

## Mixed batch: ability operation

Names are now also admitted to this same technical executor; see the NAME section below. Historical ability evidence remains unchanged.

The shared `batch_plan.py prepare/check` and `batch_execute.py` now accept `operation: "ability"` alongside the five relation operations. Exact fields besides operation/depends_on: action_id,uid,expected_ca,expected_pa,ca,pa,effective_date_fm. Dates are FM snapshot dates,not scheduled events. New CA0..200/PA-10..200,positive PA>=CA; negative/random PA meanings preserved. Existing inconsistent CA/PA can be explicitly repaired with verified expected values. No wage recalculation,attribute rewrite,PERSON creation or retirement change. Existing typed PLAYER profiles only;staff/other PERSON layouts and repeated actions on the same UID still require further integration.

Actual paired fixture `runs/mixed-ability-pair-20261130-a/RESULT.json` passes8actions per own CLASSIC/EXT:transfer,release,new/update/returnloan plus3ability changes on owned/free/loaned players. All338421profiles and exact full PEOPLE delta verified each;unrequested relation/salary/identity data preserved. Real native stale-CA probe refuses before DAT output. Nine targeted AbilityTests/MixedPlanTests PASS. New technical writes are restricted to Workbench/runs;Dane/db cannot be used as a fixture output. Sources and current career unchanged. SI/FM/production acceptance remain pending. Evidence runs/MIXED_ABILITY_DELIVERY_20261130.json. The existing quick tools remain preserved,not silently replaced or approved for their unreviewed external-build paths.

## Actual technical SUPERLEAGUE database copy

Latest receipt component: native/SuperleagueMoneyYear.h/.c validates a pointer-free4832byte year:world/policy/schedule,20UIDs,13frozen groups,immutable GBP/base quotes and returned flags. It rebinds fresh pointers without FX and denies receipt snapshots during native callbacks/partial-batch merge. Current x86 fixture runs/superleague-money-ledger-x86-20261130-a passed1307checks/full260mock credits plus74fresh-process checks restoring2paid and executing18remaining without FX. Exact approved total2917700000GBP. No FM save channel or runtime producer installed. Earlier source preserved under prechange-native.

`python -B superleague_money_archive.py --native <EXACT-opaque-native-snapshot> --year <native-year-block> --world <64hex> --policy <64hex> --schedule <64hex> --output <NEW-runs-folder>` writes a new technical ARCHIVE.json plus readback report. Repeat --year for complete chronological history. Exact native SHA/size and each full raw block are checked,not filename guesses. Current partial/complete fixture outputs runs/superleague-finance-archive-20261130-a/b;fixture fingerprints are NOT actual deployment policy hashes. Six named tests PASS. This is file/container mechanics only:matching .fm cash/receipt atomicity,game-thread ownership,bootstrap and live save/load still need integration. Never install/reuse this fixture as a live companion or silently discard old years.

`native/SuperleagueMoneyNative.h/.c` is a separate20club scoped native-call adapter,not a deployed writer. Build direct MSVCx86 /O2 /MT /W4 /WX with native/SuperleagueMoneyChecks.c and run the mock harness. Current runs/superleague-money-native-x86-20261130-b:177checks PASS. GBP0->nativebase0 uses explicit converter;returned callbacks alone set in-memory paid flags;partial retry does not requote or repay. Rejects wrong world/stage/finance,overflow and reentry. Actual pinned API binding,game thread,authenticated obligations/paid archive/save boundary and live acceptance are REQUIRED;no installer or native FM credits. Do not treat in-memory paid flags as companion persistence or reconstruct a paid batch by quoting it anew. Evidence runs/SUPERLEAGUE_NATIVE_MONEY_ADAPTER_20261130.json.

New resource staging: `python -B superleague_resources.py --native-run runs/superleague-native-copy-20261130-a --output <NEW-runs-folder>` produces both original-format EFA copies,host/league XML and20club retention DDT. Actual run: runs/superleague-resources-20261130-a. Original member/payload preservation and four pure tests PASS; not installed. Always runtime-blocked until5/12/3native adapters,approved TV credit logic,global suppression and SI/FM acceptance. Stock3/7 XML carrier and zero fallback guards are not approved gameplay/economic values.

Approved monthly schedule: `python -B superleague_tv_schedule.py --native-run runs/superleague-native-copy-20261130-a --season 2007 --output <NEW-runs-folder>` creates240equal-GBP obligations only. Actual runs/superleague-tv-schedule-20261130-a;5pure tests PASS. Merit requires an explicitly completed20club final table,not approved membership order. Stable obligation IDs are not native paid receipts;no FM credit writer or automatic arrears catch-up exists. User approved12monthly installments plus final merit; project dates July1..June1 and exact rounding in config/superleague_tv_schedule_20261130.json.

`python -B superleague_native.py --draft <PLAN.json> --overview <club-overview> --source-audit <typed-audit> --nations <nation-RESULT.json> --source-registry <sources.json> --output <new-runs-folder>` transforms only one COMP and20approved currentdivisions,plus20LANG labels. Registry admits own CLASSIC only. Actual copy runs/superleague-native-copy-20261130-a/WorkbenchSuperleague contains COMP1900000001 (now allocated ONLY in this new technical fixture),source-local index1332,technical Scottish donor45/nation793. No club nationality/history changes; previous/euro refs intentionally retained. Full source-byte inverses required.

`python -B verify_superleague_native.py --run <stage-run> --baseline-export <original-relation-export>` checks written source inverses,all copied files/metadata and C# readback. Actual PASS:1333COMP,24290TEAM,exact20newmembers,230NATION,20languages; all338421PLAYER and six full protected CSVs exact. Three targeted tests pass. Evidence runs/SUPERLEAGUE_NATIVE_COPY_DELIVERY_20261130.json.

This is NOT_FOR_GAME_OR_RELEASE and separate SUPERLEAGUE mode,not the normal CLASSIC/EXT pair. HostXML/calendar/substitutions/registration/discipline/economics and coherent suppression of old leagues/UEFA/reserves/internationals remain pending. Do not install or launch this data-only fixture.

## Modern substitution requirement and approved TV model

User now requires current CL2026/27 limits5substitutions/12bench/3in-play windows,half-time free,and no lineup nationality limit. Existing MatchRulePatch getter overrides do NOT enforce windows. native/SubstitutionWindowCore.cs is a reusable pure C# policy core with27isolatedx86 checks,including last-window batches,half-time,rejections,replay,scope,snapshot and concurrency. It has NO FM08 hook;adapter must supply verified phase/series IDs for both human/AI and serialize confirmed native actions. No clock-tick shortcut.

`python -B superleague_tv.py --facts config/premierleague_tv_source_2025_26.json --output <new-runs-folder>` prepares the20annualGBP entitlement rows. Original proposal retained in runs/superleague-tv-proposal-20261130-a. User APPROVED config/superleague_tv_approved_20261130.json: publishedTVpool2917.7m excluding224mcommercial,equal106.405mperclub plus3.76mshares20..1 by position. Equal facility distribution is an APPROVED PROJECT approximation,not actual English match selections. Source is the retained official2025/26PNG;rounded0.1mGBP precision. Three tests pass. No per-match win/draw bonus;no native credits,schedule or currency conversion yet. Future multi-league pool scaling undecided.

Current evidence runs/SUPERLEAGUE_RULES_FINANCE_PROGRESS_20261130.json. Host gates report runs/SUPERLEAGUE_HOST_GATES_20261130.json records existing mandatory native discipline;do not repeat historical Thai XML-only failure or zero actualTV proposal.


## Mixed batch: NAME references and shared tables

`name_snapshot.py --source <own-DB> --requests <UID/name-text-requests.json> --output <new-runs-folder>` reads all three NAME tables, both SERVER/CLIENT mirrors and requested existing PLAYER references. Independent Python verifies the complete 352658 NAME rows per current source plus selected raw PEOPLE references. Current snapshots: runs/x54-name-snapshot-20261130-c and x54ext-name-snapshot-20261130-c. Earlier a/b reports remain historical; b introduced preserving the exact current reference on text no-op. This is read-only,not all-PERSON reference coverage.

The SAME `batch_plan.py prepare/check` and `batch_execute.py` now admit operation `names`. Required terms: action_id,uid,expected_names containing all first_name/last_name/common_name strings,effective_date_fm,and at least one requested first_name/last_name/common_name. Add operation/depends_on in shared action. Empty common_name clears the alias; first/last names cannot be blank. Provide both `--classic-names <CLASSIC-RESULT.json>` and `--ext-names <EXT-RESULT.json>` when preparing. Exact requested names/order/source inventories must match the snapshots. No hidden native build for each CSV row.

New shared NAME rows receive one common collision-checked UID in both branches; never create a PERSON. Existing identical NAME strings can have multiple valid rows; unchanged text keeps its exact current index/UID and counters. Do not merge or reorder baseline rows. Explicit changed text reuses the reviewed existing target; differing paired target references require review. All counter deltas are aggregated; underflow/overflow refuses rather than clamping. NAME UIDs can historically overlap PERSON UIDs or other NAME kinds; that alone is not duplicate-person evidence.

Actual runs/mixed-names-pair-20261130-a passed BOTH own X54/X54EXT:10actions each covering all7supported operations. Four NAME profiles test existing-name reuse,two players sharing one new surname,new common name,clearing an existing common name and a duplicate-text no-op. UID8 tests ability;five earlier relation operations are included. Full338421PLAYER export,exact PEOPLE bytes,relations,complete NAME tables/mirrors and whole CLIENT outside NAME ranges pass. Each native input/output buffer is read/written once; CLIENT is now written only for NAME batches. Three direct-native stale-name/table-pin/UID-collision refusals happen BEFORE output creation;18 targeted tests PASS. Evidence runs/NAME_READER_AND_MIXED_DELIVERY_20261130.json. Technical copies only,not source/production edits;SI and new-career gates remain PENDING. Retirement,club rename,managers,same-UID composition and full identity coverage remain open.


## Mixed batch: retirement with selected relation cleanup

`operation=retirement` uses the SAME paired planner/executor. Terms: action_id,uid,expected_owner_uid (positive TEAM UID or -1 for typed free PLAYER),expected_retirement_date_fm (explicit previous active date or null),effective_date_fm (requested FM calendar date). Default project retirement date is2007-01-01 but must be explicit in a technical plan. Both sources and expected states are rebuilt before execution. No new PERSON. Ambiguous owner/multiple contracts/stray roster still refuse. Cancel all loans/future moves for the selected PLAYER and remove their owned contract/owner roster;all other people and rows remain unchanged. Existing retirement date can be explicitly replaced after matching its expected value.

Use the prior quick retirement flow,not RetireNativePlayersBulk's preserve-existing-date semantics. Native whole-PEOPLE delta and SERVER outside scoped tables remain mandatory. Independent Python verifies all338421PLAYER/owner/roster/loan records and exact raw retirement/future table differences,including padding/inactive rows. The original source table has53199records including275 repeated -1 empty slots;these are NOT duplicate persons and remain verbatim. Positive duplicate UIDs or broken row identities refuse. Prior failed probe-a is preserved;the corrected probe-b passes.

Actual runs/mixed-retirement-pair-20261130-b:14actions per own CLASSIC/EXT across8operations. Four retirement cases:ownedUID13,free24,loaned120410,future37 with prior date2008-06-30 explicitly changed to2007-01-01. Three new retirement rows,one existing update;future239->238;only selected loan removed. Other rows and both sources exact. Native stale prior retirement date refuses BEFORE output.25 targeted tests PASS. Evidence runs/MIXED_RETIREMENT_DELIVERY_20261130.json. Technical copies only;SI/new-career/production pending. Club rename and manager club change remain to integrate;full A/B/C/D goal unchanged.


## Mixed batch: club names in both native mirrors and20languages

`club_names.py --source <own-DB> --relations <source-bound-export> --actions <mixed-actions.json> --output <new-runs-folder>` prepares a read-only source-bound patch snapshot and prospective language payload. It modifies no source DB. Operation `club-name` terms:action_id,uid,expected_name/expected_short_name (English source labels),name/short_name,effective_date_fm. Request both full and short explicitly;this is a snapshot transformation,not a scheduled future rename. First reserved FAMILY,missing/different TEAM/FAMILY identities or ambiguous mirror boundaries refuse.

Pass snapshots through `batch_plan.py prepare --classic-club-names <own-RESULT> --ext-club-names <own-RESULT>`,alongside existing PLAYER NAME snapshots if needed. The SAME native executor combines source-coordinate FAMILY and shared-NAME edits in one SERVER/CLIENT transformation,then applies existing relation operations. Native verifies typed TEAM/FAMILY bindings,old bytes,replacement UTF16 values and prepared language hash before output. Club names alter native FAMILY full/short plus the first two CLUB label fields in all20languages;other3labels,flags,kits,history andUIDs remain exact. CLUB and PLAYER numeric UIDs are separate subjects;equal numbers do not imply the same entity. Two renames of one CLUB still refuse.

Actual runs/mixed-club-name-pair-20261130-a PASS both ownCLASSIC/EXT:16actions each,including fictional name changes for Fulham654/Juventus1139 together with transfer/loan/retirement/player-name/ability actions. Native buffers read/written once;language file written once. Independent full SERVER FAMILY prefix,whole CLIENT combined with PLAYER NAME edits and every complete expanded language block match exact planned changes. Full338421PLAYER and relation checks remain.29targeted tests and3direct-native wrong-old-name/old-slot/payload-pin refusals BEFOREoutput PASS. Evidence runs/MIXED_CLUB_NAME_DELIVERY_20261130.json. Production/SI/newcareer remain PENDING. Last original quick operation to integrate is manager movement;chronology/globalcoverage/otherC/D gates remain open.


## Scoped manager snapshots

`manager_snapshot.py --source <own-DB> --team-uids <explicit TEAM UIDs> --output <new-runs-folder>` reads only source files. Native TEAM head field+23 is PERSONindex;resolve through a complete typed head employment frame before using the public UID. Preserve unknown/complex/non-type1 profiles as explicit assignment reviews,no conversion or new PERSON. The isolated NativeStaff profile decoder supplies53attributes only for supported existingtype1 records. Independent Python validates source PERSONcount,TEAM footer/head/staff list,PERSONheader/footer/whole-record hash,HUMANowner/date,CA/PA andall selected attribute bytes. Disjoint raw reads coalesce overlapping fields;no launch or memory access to FM.

Actual runs/x54-manager-snapshot-20261130-b andx54ext-manager-snapshot-20261130-b eachpass4heads/212attribute bytes forArsenal602/Fulham654/Juve1139/Real1736. Three tests cover mismatchedhead/publicUID/attributes/count andbounded ranges. Evidence runs/MANAGER_SNAPSHOT_DELIVERY_20261130.json. This is a prerequisite for manager movement,not implemented assignment/all-STAFF coverage. Current native helper also touchesTEAMstaff membership,contracts anddisplaced-manager auxiliary confidence;new executor must cover all those inverses andexplicit prior/incumbent/terms,not only TEAM+23. Do not silently manufacture joined/expiry dates from old quick defaults.


## Manager move preflight and complete confidence-table reader

`manager_plan.py --registry <sources.json> --classic <own-manager-RESULT.json> --ext <own-manager-RESULT.json> --actions <actions.json> --output <new-runs-PLAN.json>` prepares a READ-ONLY paired plan. `manager_plan.py check <PLAN.json>` rebuilds it from current pinned sources/reports/producers and refuses any difference. This is not a native writer and does not add a supported operation to the mixed executor yet.

Every action supplies action_id,uid,expected_owner_uid,target_uid,expected_target_manager_uid,expected_weekly_wage_raw,expected_joined_date_fm,expected_end_date_fm,weekly_wage_raw,joined_date_fm,end_date_fm,displaced_action. Positive incumbent requires explicit RELEASE_CONTRACT;vacant -1 requires VACANT. No old quick-script date defaults. Existing supported currenttype1 heads/65byte contracts only in this step;unsupported/free or complex profiles require extension/review. PERSON and PLAYER share the identity namespace: incoming/displaced overlap with player edits or other manager moves refuses until chronological planning. CLUB UIDs remain a separate namespace.

The source reader also locates the UNIQUE complete17byte confidence table after TEAM records,validating every tag/PERSONindex/ordinal/-1terminator and preserving unknown shorts/rawbytes. Independent Python checks every row and whole table hash. Actual ownX54/EXT ...manager-snapshot-20261130-c:8483rows each plus4heads/212attributes;8focused/31selected shared testsPASS. Two fictional moves produce exact paired PLAN_B.json under runs/manager-move-plan-20261130-a,not DB changes. Both cases currently displace profiles without confidence rows;this is NOT written cleanup proof. Native executor/whole-PEOPLE+SERVER composed inverse/retirement checks/independent output and SI/FM remain pending. Evidence runs/MANAGER_PLAN_DELIVERY_20261130.json. Old snapshots/plans preserved;new parser source pins make earlier snapshots historical.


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


## Private source-era consumer - 30 November 2026

Versioned SourceEra input readers are compiled in Workbench/runtime/SourceEra using the authenticated frozen TableReadFix source set, not installed in the active launcher. DOM schema2 and DRAW schema3 require matching explicit original-source hash, two declared season mappings and SourceEraDatabaseSha256 deployment declaration. DatabaseSourceSha256 remains the separate final world identity. Missing/mixed bindings refuse before starting the private controller flow. Legacy DOM1/DRAW1/2 retain their original contracts and serialization; no extra full paired parse is imposed on legacy frozen inputs. SuperCup ABI stays1/72bytes; save-envelope/INI/native formats unchanged.

Evidence runs/SOURCE_ERA_CONSUMER_DELIVERY_20261130.json: complete130source controller,349compiler-input pins,133output pins;2577checks including2509actual draw rows,106country-seasons and34negative cases. Additional82legacy checks cover explicit draw seasons,SuperCup,readonly roundtrips of two real initial saves and owned save/load barriers. Synthetic2006/07 and2007/08 labels test generic mapping only, not historical sporting facts. All16old deployment artifacts remain unchanged. Native/managed policy-pair admission,source-era seed JSON/binary,C06original-to-final database bridge,new target/SI/catalog/package and actual FM tests remain open. No game process/memory/source-save or accepted-database changes.

TEAM01 tracks the user's common second-team requirement in STAGES.json and the main work plan. Existing Belarus-type3 load evidence is a regression case, not a universal reserve/youth mapping or completed index/classifier. No widening of eligibility or table truncation is authorized.


## Source-era technical bootstrap delivery - 30 November 2026

source_era_seed.py rebuilds the bootstrap JSON and existing8256byte native seed from an explicit108slot declaration. Slots must belong to the source compiler's retention cohort and declared native-year coefficient dataset;all source inputs are independently reproduced before output. The original reviewed XML/pair graph remains exact:3cups,108distinctclubs,396unplayedfixtures,equal home/away. Coefficient ties use stableUID only for this technical template,not UEFA sporting seeding. Output removes old modern sporting provenance and does not create results,matchstats,money,clubs or real qualification assignments.

Two ownX54 variants(native2007->2026/27 and native2006->2025/26) pass245managed checks each,including15negative cases and full domain serialization roundtrip. These are technical reference datasets,not a foreign historical conversion or earlier-start FM test.44related Python unit tests PASS;3actual changed-slot declarations refuse BEFOREoutput(wrong source hash,club outside retained source,missing earlier-season coefficient). Broad2577reader and82legacy saved-file/guard checks PASS against the new private controller. Earlier checker compilation/driver argument errors were corrected;failed logs remain preserved.

UefaPrivateProgram now calls UefaSourceEraBinding.RequireBootstrap before journal creation and process start. New source-era mode rejects old/unbound/mixed bootstrap metadata and any slot/coefficient differing from its declared first-draw source. Legacy input/seed semantics stay unchanged. Complete130source controller SHAe2ebf801fd6be58705467ad87a2066e2cf8f71a9d557de2ded2df7ed0899eb44 is PRIVATE,NOTDEPLOYED. The previous4c47a3d8 build/source snapshot and evidence remain history. Both original source inventories(41CLASSIC/40EXTfiles) and16oldtarget artifacts are exact. No FM/launcher or source-save/database writes.

Evidence runs/SOURCE_ERA_SEED_DELIVERY_20261130.json. Next C06must bind original source facts to transformed/post-SI final world identity and assemble a genuinely proved controller/native/policy pair,target/catalog/deployment. Neither matching seed bytes nor compilation authorizes changing runtime proof hashes or admitting a launcher package. TEAM01 and actual foreign-era sporting facts remain separate gates.


## C06 isolated SI review,world identity and fresh owned runtime pair

conversion_finalize.py prepare validates the native C05 transform/readback,all seven protected source CSVs,the source-era candidate/seed and complete private consumer delivery,then makes a separate45file SI review copy. The original CLASSIC/EXT sources and original C05 technical copy remain unchanged. Review: runs/conversion-si-review-x54-20261130-a/REVIEW.json;database under its database/WorkbenchConvertedEXT folder. User has been asked to open/save/close this exact copy in SI;no confirmation received at this checkpoint. post-si requires an actual explicit user declaration bound to the exact current inventory,then runs new native PLAYER/relation/COMP/LANG/NATION checks and all protected CSV comparisons. That complete post-SI path is IMPLEMENTED but NOT ACTUALLY EXECUTED;unit guard tests are not SI acceptance.

Verified hash semantics from prepare_private_deployment.py and UefaPrivateWorldIdentity: Annual.SourceEraDatabaseSha256 identifies the ORIGINAL SERVER used for source-era facts. DatabaseSourceSha256 is the existing private canonical JSON digest of sorted relative Path/Sha256 pairs for ALL final database files. It is NOT the final SERVER hash or arbitrary pretty inventory-file digest. Windows Path ordering and JSON(sort_keys=True) are preserved. The inventory file stays outside the database,avoiding self-reference;finish metadata changes before recomputing final identity/catalog pins. Actual pre-SI copy:45files,SERVERdf05b354...,inventory-worldd1fd5cb6...,originalSERVER9948ec2f.... Both original source inventories41/40files and16oldtarget inputs remain exact.

runtime_pair_checks.py rebuilds checks under Workbench/runs,without running the old scripts that rewrite shared ACTIVE pointers. It authenticates observed TableReadFix native3f174909 plus57originalproductionobjects,uses freshly compiled owned x86 stage/scope/Finance2 checks and the complete private e2ebf801controller. PASS83stage/1150scope/2115nativeFinance2;5exact-policy/43managedmoney/14savebarriers. The fixture carries the exact declared Rates/Approval bytes;331inputs and54outputs are pinned before/after. New proof runs/source-era-runtime-pair-20261130-b/runtime-binding-proof.json is genuinely derived from these runs,not a rewritten old proof hash. Native host/FX/credits and managed native-memory/FX/credits are controlled mocks;this does NOT prove live FM callbacks or native/managed interprocess integration.

51related Python tests PASS,including6finalization tests and4runtime-boundary refusal cases in one test. Earlier native run-a passed checks but failed reporting a barrier result path;repaired and rerun-b fully,failed logs kept. No FM/launcher processes started,attached or modified. No release/catalog/target-matrix admission. Evidence runs/CONVERSION_FINALIZATION_AND_RUNTIME_PAIR_DELIVERY_20261130.json. Still needed: actual SI confirmation/post-SI readback,final metadata and portable target/catalog/deployment assembly,foreign sporting facts/missing-table policy/TEAM01,and FM acceptance. Full A/B/C/D work remains active.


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


## C06 full game footprint, catalog and existing GUI entry - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/CONVERSION_ASSETS_CATALOG_GUI_DELIVERY_20261201.json`. `conversion_assets.py prepare/verify` copied590files EACH for modern and stock modes to `runs/conversion-full-game-assets-20261201-a/{modern,stock}-game`,2062490980bytes combined. The modern footprint is the exact reviewed runtime game relative file set. Stock reads those same required relative paths from the supplied original installation root;it never recursively copies the whole development workspace or unrelated files. Both EXEs match157f484b;modern update-EFA matches the16role binding. Stock base/update-EFA match preserved original hashes and independent archive counts15/7. This is the reviewed game footprint,not a promise to bundle unrelated optional graphics or operating-system runtimes. All mapped source files are rehashed after copy and stay unchanged.

`conversion_catalog.py prepare/verify` creates a schema2 CANDIDATE catalog with one explicit46file EXT identity,exact current rules digest,and an explicit modern-only directory. Output `runs/conversion-catalog-20261201-a/database-catalog.candidate.json` is not an active package/catalog or protected target-matrix update. Actual compiled controller `GameDatabaseCatalog.Read` checks4positive cases/3negative cases: ON selects only the exact converted EXT path;OFF returns a modern-only DENY selection (`ExcludeMatches=true`) rather than a classic allow-list. Wrong catalog hash,wrong rules and changed file hash refuse ON;the changed EXT file hash does not block OFF. This validates the owned catalog/filter contract,not native FM picker UI enumeration.

Correction to the initial GUI-entry assumption: ec.recipe already selects `/target:winexe` and `/main:FmLauncher.Program`. The attempted alternate-entry preparation refused BEFORE producing a new controller. Its original proposal source is retained under `runs/conversion-gui-entrypoint-20261201-a/before`. `source_era_gui.py` now INSPECTS/reuses the existing reviewed controller;it does not rebuild or switch its entry point. Independent `GuiEntryChecks.cs` confirms5actual CLR metadata conditions: Program.Main,static,STAThread,and string[] signature. Main was NOT invoked,no form opened. Existing helper hash remains e2ebf801fd6be58705467ad87a2066e2cf8f71a9d557de2ded2df7ed0899eb44;all previous source-era/native-policy proofs remain unchanged. `UefaPrivateProgram.Main` is a diagnostic route present in the assembly,not this assembly's selected entry point. No new native address/runtime FM behavior is inferred.

92targeted Python tests PASS. New standalone game copies/catalog candidates/GUI metadata checks preserve protected CLASSIC41/EXT40files,eight legacy sources,16oldruntime artifacts+matrix,and the USER45file SI copy. Current career/process/save/launcher not accessed or started;no source edits/deletion. Catalogue69components. Full tooling goal ACTIVE. NEXT assemble the full game copies,converted database,current runtime/helper/apphost/deployment/catalog and isolated compatible INI into ONE private test package;perform package/preflight/relocation/ON-OFF checks before requesting any FM test. Source-era exact target admission and actual own-source C07 FM tests,foreign sporting facts,otherTEAM/runtime retention,remaining writer/globalPERSON/same-person cases and only-superleague D05 remain open.


## C06 private converted-source package - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/CONVERSION_PRIVATE_PACKAGE_DELIVERY_20261201.json`.
The single machine-local package is `FM08-Database-Workbench/runs/conversion-private-package-20261201-a`.
It contains1206files/2097802688bytes: complete copied modern/stock590-file footprints,
the reviewed e2eb GUI controller/apphost,16exact relative runtime roles,private deployment/catalog,
and newly created INI/schema1 plus compatible JSON using the actual ConfigurationStore.
New physical DB folder `Dane/db/WorkbenchConvertedEXT_C06_20261201` contains the exact46finalized files.
Its metadata/XML name remains WorkbenchConvertedEXT;the explicit catalog binds that name and the new
physical Directory independently. No DB metadata/native bytes changed to rename a folder.
The final world remains a3be0e4a573526b843fd99c1bf70d45f5f3a8ae73706efe7a5e39f9ce1b0d48b;
original source-era SERVER9948ec2f and current rules e63f1f7b stay separate.

Actual unchanged compiled controller passes12initial checks and11independent read-only rechecks:
INI/JSON schema1,29rules,modern module ON,unrelated optional features OFF,windowed mode,
stock EXE/resources,relative outer manifest,GUI entry metadata,ON exact converted database and
OFF modern-only exclusion while all other native classic entries remain available.
Separate owned actual-runtime reader checks pass65conditions and5negative cases:
source/world hash crossing,wrong source-era declaration,changed module hash,escaping helper path,
and unfinalized deployment status. It rechecks the helper self hash/native/policy proof pair,
source-era readers/bootstrap and finance policy without loading the native DLL or starting FM.
Ten targeted Python tests cover native preference formats/rejections,relocation and existing
asset/catalog boundaries. These are preparation proofs,not FM acceptance.

Correction to the previous isolated-data proposal: managed GameLauncher/UefaLauncherPackage use
UserDataPath for the catalog/skins,but do not pass it as a native FM user-data override.
Static original EXE157f:0x01207AB0 registers user_data_location/global0x01B251F4;
0x00F84770 reads it via0x00F830F0/0x00F7EDD0. Frozen R5 evidence and exact source pins are in
`runs/conversion-private-validation-20261201-a/DATA_PATH_FINDING.json`.
No supported command-line override or native redirection was proved by this work.
The first internal test therefore uses the EXISTING native Dane preference unchanged,and copies
only a NEW explicitly cataloged DB child there. `conversion_package.py verify` compares native
UTF16 preference path with package data root and refuses a mismatch without changing preferences.
The package has its OWN INI/JSON,not isolated native settings or a portable absolute INI.
Global preference files,current career/saves/process memory,and active production catalogs/matrix
were not modified/accessed as game state. Both accepted sources41/40files,8legacy sources,
16old runtime roles+matrix and actual USER45file SI copy are independently rechecked unchanged.

First user test,only once the existing career test has finished:
1. Keep current saves/companions. Close FM normally;do not interrupt a running holiday.
2. From J:/FM08dev run `python -B FM08-Database-Workbench/conversion_package.py verify --folder FM08-Database-Workbench/runs/conversion-private-package-20261201-a` before the FIRST launch.
3. Open that package's FmLauncher.exe;keep modern UEFA ON. Create a NEW small Italian career on
   WorkbenchConvertedEXT (new physical folder listed above),standard summer start. Do not load old .fm files.
4. Stop on the manager screen,without holiday/save,for exact new-world initialization readback.
   Only after that check proceed through save/load,qualifying,next season and alternate starts.
The initial package inventory intentionally pins fresh INI/JSON;it is not a verifier for user-mutated
settings/journals after launching. Its deployment/runtime paths are relative;machine-local INI paths
are explicit. Moving the whole package requires new managed configuration/preflight rather than
silently changing frozen world/rules or pretending full portability.

C06 private preparation passes;production target/catalog admission and conversion_ready remain FALSE.
C07 actual own-source FM acceptance is pending. Foreign-source sporting facts,TEAMruntime/retention,
fresh writer/globalPERSON/same-person cases and exclusively-superleague D05 remain open.
The complete tooling goal stays ACTIVE. No automatic FM/launcher start;user readiness question pending.


## Current NAME reader/shared writer regression - 1 December 2026

Evidence:`FM08-Database-Workbench/runs/CURRENT_NAME_READER_WRITER_REGRESSION_DELIVERY_20261201.json`.
Fresh plan/execution at `runs/writer-name-readback-regression-20261201-a` uses current
CLASSIC/EXT relation indexes and source TEAM models from name-readback-fix-20261201-a.
Old manager and manager-NAME native producer pins correctly refused after the shared
ExportPlayers source correction. Regenerated own read-only manager/NAME reports;never rewrote
old receipts or relaxed producer hashes. The 22actions/13operations have exactly the prior
pre/post sporting states and9explicit source-first/type0 destination references per branch.

Actual newly compiled derived WorkbenchBatch SHA256
4bf3e7f50345c91c1659ffae3976102f842e912de3f88da4b4ab4a72e89aa64e
passes both variant writes and independent readback of ALL338421players each,manager confidence,
NAME/club-name fields,contract/roster/loan/future deltas. All FOUR produced DAT files in each
branch are byte-identical to native-team-tail-integration-20261201-a/paired-22-written.
No PERSON was created. Original CLASSIC/EXT inventories and8legacy native source files are
rechecked unchanged. This refreshes the previous pending writer regression after the NAME
reader correction;it does not update the legacy native ExportRelations/writer or prove SI/FM.

The initial validation script accidentally selected a player-only lookup index;it refused before
any plan/write. Corrected to current relation indexes and retained the original script.
The shared batch_plan.branch now returns a descriptive ValueError requiring a relation index,
instead of KeyError('export'). A mocked regression reproduces the old error and passes with the
new check.17targeted tests PASS. Full native paired test preceded this two-line invalid-index
error guard;the actual valid plan was rechecked afterwards with the current guard. Native writer
code/output is unchanged by that Python-only message. An initial receipt script also refused an
unsupported native entry name;canonical existing entry WorkbenchBatch was used for final pinning.
These were operator/test harness corrections,not edits of source databases.

C06 private converted-source package remains prepared and unstarted. It uses unchanged nativeDane
preference plus newDBchild and ownINI,not native data redirection. Waiting for user readiness must
not interrupt the current career. Full goal ACTIVE. Technical mixed fixtures still have separate
SI/newcareer PENDING. GlobalPERSON/chronological repeated-person composition,other TEAM consumers/
runtime retention,own converted-source C07/foreign classes and exclusively-superleague D05 remain.


# Baseline loan return,owner transfer and new loan - 1 December 2026

Evidence:`FM08-Database-Workbench/runs/RETURN_TRANSFER_RELOAN_DELIVERY_20261201.json`.
The canonical mixed technical executor now supports14operations. New operation
`loan-return-transfer-loan` composes three explicit source-validated steps as ONE atomic action
on ONE existing PLAYER:remove its exact stored baseline loan,change the contracting owner while
preserving the existing contract,and append a distinct explicit-term loan to the final playing club.
The source event trace remains complete;no intermediate PERSON/contract is invented or imported.
This transforms a database SNAPSHOT;it does NOT schedule three future events inside a career.
The real transfer pilot remains deferred until the end of the winter window;no real fetch/import ran.

Inputs are the existing transfer-plus-loan fields(action_id,uid,expected_owner_uid,owner_target_uid,
target_uid,effective_date_fm,loan_record_uid,start_date_fm,end_date_fm,can_recall,squad_number,
wage_contribution,fee_to_buy_raw) PLUS expected_loan_record_index,expected_loan_uid,return_date_fm.
`target_uid` means BORROWER;`owner_target_uid` means the NEW CONTRACT OWNER. The owner and borrower
must differ;the borrower may be the previous owner(sale/loan-back). Dates require canonical explicit
FM strings and ordering:return<=transfer<=new loan start<=new loan end<=existing contract expiry.
Exact stored loan identity includes its original row index AND UID;legacy UID-1 is supported only
with that exact source PERSON/row. A NEW distinct loan UID is mandatory and collision-checked across
source/batch. Unknown recall/wage contribution/option/end terms are not filled with defaults.

movement_timeline.py retains source chronology and all original events,requires explicit mapping
of all THREE real event dates to FM dates,then proposes a single technical action. Missing dates,
terms,unsupported baseline/multiple loans,free-to-owned contracts,retirement/future conflicts and
ambiguous history remain review/refusal cases. A selected FM UID never approves operation terms.
General repeated-PERSON edits remain rejected;this is one explicit compound,not arbitrary ordering.

Implementation:movement_compound.py reuses existing return,transfer and loan preflights on COPIED
comparison state. batch_plan.py includes one uid/action and projected owner/playing/loan delta.
transfer_team_gate.py and native/MixedBatch.cs validate BOTH new owner and borrower as separately
recorded source-first/type0 targets. This is source evidence,not runtime senior eligibility proof.
Native writer removes returns BEFORE new additions so it cannot delete the newly appended loan.
It rebases surviving loan-update expected row ordinals after removal;the actual fixture removes
baseline row0 and updates source row1,verifying the shifted row belongs to the same PERSON/UID.
The native loan-term boundary now also refuses null/string/noninteger primitive terms.
Independent verify_mixed_fixture.py reconstructs expected owner,roster,exact loan terms/row order,
all protected PLAYER fields and raw PEOPLE byte deltas independently from the writer.

Actual newly compiled derived WorkbenchBatch SHA256
765a590bda27b2b7b329a5bca4b0f3662e5c0a26147b35869b31e732d961d959.
Paired24actions/14operations retain ALL prior22actions and add TWO source-bound synthetic cases:
UID143067 owner458->1139 with new borrower458;UID143118 owner452->1139 with new borrower915.
Both CLASSIC/EXT pass complete independent338421PLAYER readback,contract/roster/loan/future/
retirement/name/manager confidence checks.13destination references per branch;one PEOPLE/SERVER
read/write each. CLIENT/LANG bytes match the prior22-action regression exactly. No PERSON created.
Cases are technical fixtures under Workbench/runs,not changes to accepted sources or normal DBs.

51targeted tests PASS. Eight DIRECT FINAL-NATIVE bad requests refuse before native output creation:
wrong old-loan UID,return after transfer,new loan before transfer,new loan beyond source contract,
null recall,duplicate new-loan UID,owner==borrower(with coherent source destination proof),and
missing new-owner source proof. Sources41/40files,8legacy sources,16oldruntime roles+matrix and
USER45file SI copy are independently checked unchanged. No FM/process-memory/launcher/save access.
Initial test log naming nonexistent test_transfer_delta is preserved;the corrected six actual
modules produce the51passing tests. Initial RED tests demonstrated the missing compound.

Stage-label correction:the previous writer regression was accidentally put in B04 metadata.
B04 is editor/lookup GUI,so its earlier GUI scope is restored from the preserved snapshot.
Writer evidence belongs to A07/B06/B08;the historical reports/checkpoints remain intact.

Still pending:SI/newcareer acceptance of technical edits;baseline return/new-loan without an owner
change;free-to-owned contract creation with explicit terms;general repeated-PERSON/global identity
coverage;real source completeness and post-winter pilot;converted-source C07 and foreign source
classes;universal TEAM runtime/retention and exclusively-superleague D05 lifecycle/finance/save.
Full tooling goal ACTIVE. The earlier C06 private package remains separate and unchanged;await
user readiness without interrupting the career. No additional launcher/INI or EXE/LAA changes.


## D05 registration ABI checkpoint - 1 December 2026

Evidence: FM08-Database-Workbench/runs/SUPERLEAGUE_REGISTRATION_ABI_DELIVERY_20261201.json.
New superleague_registration.py/native SuperleagueRegistration filter executes original17byte
D64280 dispatcher and17byte DA17DD caller in OWNED x86 process:129checks,6Python tests,
4direct native malformed-input refusals PASS. Exact157f EXE/7frozen functions pinned.
D63120 ECX=this+one stack suffix RET4;ECX not retained as group after resolver. DA12F0
RET8,first stack byte gates registration;decompiler prototype is incomplete,flag meaning
still UNPROVEN. No native group reader/map owner or hook installed. Unknown/stale/malformed
map refuses;owned null-on-refusal is NOT an approved production error transport.
Creating/resetting/loading and optional seeding/transfer/callup activity remain separate;
neither empty XML nor factoryNULL disables all competitions. See SUPERLEAGUE_REGISTRATION_ABI_20261201.md.
Protected41/40,8legacy sources,16runtime roles+matrix,userSI45 and complete private C06
package/46file DB reverified unchanged. No current FM/process/save/launcher access.
Catalogue71components. D05 and full tooling goal ACTIVE,not complete or ready for FM.
Next: native group identity/map generation and coordinated lifecycle/refusal adapter;
host/5-12-3/TV-save acceptance and C07 own converted FM test remain pending. Do not
interrupt current career or silently resolve the pending club-friendlies decision.


## A07/B03/B06 same-owner return/reloan - 1 December 2026

New explicit loan-return-loan handles baseline loan return followed by a NEW loan,
without a transfer or new employment contract. Exact old loan row AND UID required;
new UID collision checked globally/in batch. Both return/start dates mapped explicitly
from source events;start<=end<=original contract expiry. Full new terms required,
borrower distinct from owner,source-first/type0 borrower gate retained. Same borrower
may be renewed only through explicit return/new-loan events with a new record identity.
Whole original owner/contract and roster stay unchanged. No general repeated-PERSON
ordering allowed;this is one atomic snapshot transform,not a future event scheduler.

Canonical native executor now15operations/26actions in BOTH own-source new fixtures,
including ALL prior24 plus UID143356/143613 same-owner reloan. All338421PLAYERs per
branch independently checked,15destination refs each. Whole PEOPLE/CLIENT/LANG equal
the previous24-action fixture byte for byte;only the two new loan replacements differ.
One PEOPLE/SERVER read/write per branch,no PERSON created.57actual targeted tests and
8DIRECT final-native preoutput refusals PASS. Initial runner's nonexistent
test_batch_execute module error is preserved;54actual tests passed,remaining3relation
index tests ran separately. No passing test repeated to inflate the57count.
Native writer SHA256 592c57ed77b4eb31cb7e21bdcae7b0209ea8dd9430c0255f9cb3d0352bc2f4c8.

Evidence FM08-Database-Workbench/runs/BASELINE_RELOAN_DELIVERY_20261201.json;runs/baseline-reloan-20261201-a.
Protected41/40,8legacy sources,16runtime roles+matrix,userSI45 rechecked unchanged.
Fixture did not access FM. Separate user-requested VM_READ reputation audit confirmed
2011inflation and is recorded in UEFA_NEW_CLUB_REPUTATION_AUDIT_20261201.md;it changed
no career/source. C06package still separate,no UI launch. SI/newcareer/production,
free-to-owned explicit contracts,general chronology/globalPERSON,foreign conversion,
TEAM runtime/retention and D05coherent superleague lifecycle/TV/save remain pending.
Full goal ACTIVE. Current user awards concern(2009/10 missing) is being inspected
read-only;no retrospective winners or reputation clamp has been applied.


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


## D05 scoped activity adapter implementation - 1 December2026

New SuperleagueActivity.c binds reviewed COMP UID to existing world/generation/map owner. NEW initializer refuses any pre-populated group;host must finish with exactly1expectedCOMP and active1. Known nonhost groups become active0 and must remain empty. Original D68CB0 result is preserved as full EAX while only AL controls success. No invented deletion/rollback on bad state;REFUSE holds owner and requires outer native hold/abort transport. Global E47D20 allocation dispatch is suppressed for all known groups includinghost;OFF preserves native call/result without group-field reads or writes. Unrelated registration/transfer setup remains separate.

SEH finally releases leases on all exits,holds enabledowner on abnormal termination and propagates the original software exception to the caller;it does not swallow an engine fault or claim recovery. Final owned policy84checks/23cases;actual original510byte D68CB0 through adapter333checks/52cases,all kinds0-10,metadata variants/null output and incomingactive0/1. Only group+14 changes in this inactive/empty branch;native call executes while lease held. String helpers/SEH handler remain owned stubs and native host construction is NOT executed.4Python dependency guards and7direct compiled malformed raw refusals PASS. Earlier policy-only -a preserved.

Evidence:runs/SUPERLEAGUE_ACTIVITY_ADAPTER_DELIVERY_20261201.json;source/header/tests/runner in Workbench/native and superleague_activity_checks.py. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue81. No FM hooks/process/save/source changes. Optional settings+60 continental owner,archive consumption,reset/national callups and actual native hold transport still required. Do not install while REFUSE could be mistaken for an ordinary AL result ignored by the native manager. Full goal ACTIVE,incomplete.


## B02 SDK/source binding and retained raw fixture - 1 December2026

New tm_source.py/config/transfermarkt_sdk.json pin installed transfermarkt-api5.0.0 against all66original Python files from the retained9November sample,plusHTTPX0.28.1 version. No install/upgrade/network fetch. Exact retained HTTP manifest and all60raw bodies verify;all60requests unique,including32transfer-history endpoints fetched internally while constructing squads. Six tests cover current SDK/file/proof tampering,raw manifest/body corruption and output ownership. Retained headers were not recorded and aggregate probe time is not an exact per-response timestamp.

Evidence:runs/TM_SDK_BINDING_DELIVERY_20261201.json. Durable raw cache/retry/rate/timeout/resume and real collector integration are NOT implemented yet. B02 remains partial,not complete. Live pilot remains forbidden until the separately agreed post-winter scope/date decision;offline retained replay is allowed. Protected41/40,8legacy,16roles+matrix,userSI45 exact. Catalogue82.


## B02 durable raw transport and actual SDK restart - 1 December2026

New tm_transport.py records each attempt before invoking the injected backend,then retains raw/partial bytes,HTTP status,errors,source time and receipts before normalized data reaches the SDK. Append-only receipt hash commit markers separate complete records from interrupted attempts;interrupted attempts still consume the request budget. One OS-released cycle lock prevents concurrent writers. Identical concurrent requests share one response. SDK/source/cycle/limits are pinned in the immutable namespace;different cycles require different folders. Raw/body corruption refuses reuse.403/429/WAF stop future attempts,including restart after interruption between receipt and block-file write. Cache hits remain available. Transport close cancels/drains attempts and records cancellations before releasing the cycle lease.

Defaults:100attempts per cycle,3attempts per request,0.5second start spacing,20second request timeout,1second exponential retry backoff,8MiB retained body cap,3concurrent calls.21transport tests plus6SDK/source tests PASS,including HTTP retry/body retention,timeout,cancellation,partial cap,compression,writer crash release,namespace/corruption refusal and fresh cache use. Production decoded-memory bounds and live backend admission remain pending;this version only accepts explicit offline backends.

Actual installed transfermarkt-api5.0.0 club_players(9510,season_id=2026) consumed36of the authenticated old responses,including32transfer histories. A separate new Python process repeated the SDK call with a cache-only backend:36hits,0upstream attempts and byte-identical normalized output. Socket connect and default HTTP transport construction were blocked during both calls. Source fetch time remains9November2026;synthetic JSON replay headers are explicitly labeled because original headers were not retained. No claim of current roster freshness or broad live coverage.

Evidence:runs/TM_RAW_TRANSPORT_DELIVERY_20261201.json;final SDK proof runs/tm-raw-transport-20261201-b/sdk-replay/RESULT.json. Earlier -a/source versions are preserved. Protected41/40 source files,8legacy sources,16runtime roles+matrix and45user-SI files reverified unchanged. No FM access,network calls or database writes. Catalogue84. B02 stays partial:manual multi-club collector/coverage and UID-review integration remain next. Real collection/import stays OFF until the user's post-winter decision. Full original tooling goal remains ACTIVE and incomplete.


## B02 manual offline batch collector - 1 December2026

New tm_collect.py consumes an explicit schema1 RETAINED_OFFLINE plan with cycle,actual retained source_snapshot_date and named source-ID jobs. Supported SDK methods:competition_clubs,club_players andplayer_transfers. Repeated jobs,unsafe Windows device names,unsupported/live modes,foreign output/cache and source dates claiming newer freshness are refused. No name-to-FM-UID guessing,monthly scheduling or automatic import. Each job persists normalized observations with source time/output hash,request/cache cost and the underlying response references,including shared cached dependencies. VALID_EMPTY,MISSING_FIXTURE,NOT_FOUND,provider block,SDK failure and fatal/not-run remain distinct. An optional404dependency marks a source gap even when reused from another job. Fatal identity mismatch stops later jobs. None of these statuses authorizes a PLAYER release.

Ten collector tests PASS,including two independent roster outputs,source-age/cache attribution,partial coverage,HTTP404/block and plan/output refusals. Actual pinned SDK batch produced20league clubs,32squad players andtwo player histories with4/14movements from the old9November sample.45retained backend reads+4cachehits in the first process;49cachehits/0backend reads in a separate new process,with identical normalized outputs/source times. A separate actual missing-fixture batch retained one successful job and one explicit missing job,produced no empty replacement/releases and exited2;complete batches exited0. The socket/default-network transport guards remained enabled. This is observation/job coverage,not independent proof of all real source entities/contracts.

Evidence:runs/TM_BATCH_COLLECTOR_DELIVERY_20261201.json and final runs/tm-collector-20261201-b/RESULT.json. Earlier-a/code versions retained. Protected41/40source files,8legacy sources,16runtime roles+matrix and45user-SI files reverified unchanged. Catalogue85. Current next step is an independently authenticated observation consumer before movement/UID planning. Live backend,production decode memory bounds and actual post-winter cycle remain pending. The full A01-D10 goal remains ACTIVE and incomplete;current FM was not accessed.
