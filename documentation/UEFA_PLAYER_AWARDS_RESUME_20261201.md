# Nagrody indywidualne UEFA — wznowienie 1 grudnia 2026

Użytkownik wznowił naprawę nagród. Osobny cel całego Workbencha pozostaje wstrzymany;
ta próba nie uruchamia konwersji, superlig ani zmian reputacji.

## Dostarczona osobna paczka

`Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/FM08-Extended-Launcher-X54-AwardsDeferralFix/FmLauncher.exe`

Nowa paczka zachowuje kontroler
`95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148`
i używa poprawionego modułu
`f797bd1b94937973c746aead2025a0d34e9867ef7a57cced6dd7f99aaba9cdb2`.
Nie zmieniono starej paczki `PlayerAwardsFix`, EXE, baz, zasiewów, zasad finansowych
ani tożsamości świata. Istniejący wspólny folder `../runtime` pozostaje wymagany;
to osobna lokalna paczka, nie niezależne wydanie przenośne.

Rzeczywisty parser skopiowanego GUI sprawdził nowy manifest, powiązane wejścia,
parę seed JSON/binary i politykę finansową. Wcześniejsze testy nowej DLL obejmują
56 nowych i 31 poprzednich kontroli rdzenia, 25 instalatora oraz pełną parę
moduł/kontroler. To walidacja poza FM, nie potwierdzenie poprawnych laureatów.

Nowy `RC_MANIFEST.json` opisuje rzeczywiste pliki tej kopii. Stary, historyczny
manifest zachowano w `ANCESTRY/pre-deferral-RC_MANIFEST.json`; nie przemianowano
jego starych dowodów na bieżącą akceptację.

## Odczytane istniejące zapisy

Sprawdzone przez rzeczywisty niezmieniony kontroler, bez zapisywania do `.fm` lub
`.uefa`, z uwierzytelnieniem pary według treści pliku:

| Plik | Data | Zachowane wypłaty | Tożsamość kariery |
| --- | --- | --- | --- |
| GraTestowaFull 156.fm | 1 lipca 2010 | 1509 | c5eb224b-1582-49e6-b10f-891a479b9378 |
| UEFA_AWARDS_FIX_A.fm | 28 maja 2011 | 2013 | ta sama |
| UEFA_AWARDS_FIX_A1.fm | 4 czerwca 2011 | 2013 | ta sama |

Ważne: obecny plik A nie jest już starym checkpointem z 2 lipca 2010 opisanym
w poprzedniej sesji. Zmiana zawartości została wykryta; nie użyto starego hasha
do zaakceptowania nowych bajtów. Dwie inne sprawdzone kopie Juve 83 nie mają
pasującego companion i zostały odrzucone, bez prób obchodzenia wiązania.

Użytkownik wybrał `GraTestowaFull 156.fm`, ponieważ nie ma bliższego zapisu sprzed
finału. Otwarto tylko nowe okno launchera. Gra jest uruchamiana przez użytkownika;
następny etap to odczyt na pauzie, bez samoczynnego uruchamiania urlopu.

## Ścieżka statystyk — ustalenia statyczne

Dla EXE `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`:

1. Rzeczywisty vtable YEAR_AWARD_DATA `01580E8C`, slot +10, wskazuje `AAF990`.
   Rozgałęzienie nagrody typu 4 kieruje do natywnego wyboru kandydatów `AAAF70`.
2. `AAAF70` korzysta z COMP slot +1CC. Oryginalny UCL i ogólny ACTUAL_COMP mają tu
   ten sam `D7A1E0`. Nie stwierdzono różnicy tego slotu spowodowanej konwersją LM.
3. `D7A1E0` bierze rekordy z `COMP+E0`, dla okresu 4 z normalnej listy statystyk
   `+0C/count+14`, a nie wskazany indeks etapu XML. Nie jest to dowód, że każdy
   rozegrany mecz faktycznie zaktualizował te rekordy.
4. `AA3870` kopiuje do kandydata sumę ocen z rekordu +10 i występy z +12.
   Bramki używane przez porównanie `AA3C30` trafiają do kandydata +16 z +43 dla
   PERSON_COMP_STATS lub +13 dla BASE_PERSON_COMP_STATS. To korekta pierwszej
   etykiety diagnostycznej; początkowe dwa odczyty miały puste listy, więc nie
   przedstawiono żadnego wyniku zawodnika na podstawie błędnej etykiety.
   Widoczne 3–5 występów nie dowodzą same w sobie ograniczenia do eliminacji.
   Przedwczesny wybór przy błędnej dacie końca eliminacji jest możliwym
   wyjaśnieniem, ale nie odczytano jeszcze historycznych dat wyboru.

Ogólny Europejski Złoty But ma osobną ścieżkę i zakres statystyk. Nie należy
zmieniać go na nagrodę za bramki w LM na podstawie podobnej nazwy ekranów.

## Otwarte kryteria akceptacji

- Sprawdzić nowy moduł po wczytaniu i przy kolejnych natywnych obiegach nagród.
- Zmierzyć rzeczywiste statystyki sezonowe i porównać je z kandydatami/laureatami.
- Potwierdzić wpis laureatów i zachowanie historii po zapisie oraz wczytaniu.
- Oddzielnie zbadać odzyskanie brakującego sezonu 2009/10. Same zespołowe wyniki
  w companion nie wystarczają do wybrania indywidualnych laureatów.
- Nie traktować nowej poprawki terminu jako automatycznego odtworzenia dawnych nagród.

Dowody: `FM08-Database-Workbench/runs/ucl-awards-deferral-resume-20261201-a/`:
`PACKAGE.json`, `PACKAGE_READBACK.json`, `SAVE_CANDIDATES.json`,
`SELECTION_TRACE.json`, `AWARD_SELECTION_RAW.asm`, logi odczytów i manifest źródła.
Poprzednie testy rdzenia/pary: `runs/ucl-awards-deferral-20261201-a/DELIVERY.json`.


## Pierwszy odczyt nowej pr?by FM

PID21768 faktycznie za?adowa? DLL f797 z nowej paczki. Odczyt Toolhelp i kodu
potwierdzi? obecno?? nowego modu?u oraz obu hook?w (7870D0 i slot015F701C).
Na1lipca2010 zapis odtworzy? stare, odwr?cone daty. Natywny obieg do2lipca
naprawi? dok?adnie cztery ko?ce okres?w UID150934?150937 z25sierpnia2010 na
25maja2011, bez zmiany pozosta?ych odczytanych nagr?d. Listy statystyk nowych
puchar?w s? na tym wczesnym etapie puste. U?ytkownik uruchomi? urlop do24maja2011.
Nie potwierdzono jeszcze faktycznego odroczenia przy finale ani laureat?w.
Dowody: FIRST_NATIVE_DAY_PASS.json / FRESH_MODULE.json i oba runtime-stats.

## Oddzielny Europejski Z?oty But

Statyczny kod AAEC70 czyta osobne liczniki PLAYER_STATS+56 (gole), +58
(wynik wa?ony), +5C (wyst?py). DF3250 dopisuje te liczniki w bramce g??wnej
ligi krajowej typu0 i kontynentu3, z osobn? analogiczn? ?cie?k? zast?pcz? bezCOMP.
D89F60/70/80 s? w?a?ciwymi setterami. Nie jest to lista kandydat?w COMP+E0
kr?la strzelc?w LM. Doliczanie bramek LM do og?lnego licznika by?oby zmian?
zasad nagrody, nie poprawk? daty. Rzeczywiste sumy ligowe i historia laureat?w
nadal wymagaj? odczytu po sezonie. EUROPEAN_GOLDEN_BOOT_TRACE.json wi??e ?r?d?a.

Korekta pierwszego opisu p?l: rekord COMP_STATS+10 to suma ocen. Natywny
komparator AA3C30 sortuje bramki z kandydata+16, wype?niane przez AA3870 z
PERSON_COMP_STATS+43 lub bazowego rekordu+13; wyst?py pochodz? z+12.
Pierwsze dwa odczyty mia?y puste listy i nie pos?u?y?y do wyliczenia ?adnego
wyniku zawodnika. Skorygowana interpretacja: SELECTION_TRACE_V2.json; pierwszy
?lad zachowano historycznie.


## Statystyki i dalszy wyb?r pr?by

Pasywne odczyty podczas urlopu zarejestrowa?y niepuste listy COMP_STATS wszystkich
trzech puchar?w. Aktualny czytnik odr??nia zapisane indeksy PERSON/TEAM od ich UID:
oryginalne C21650/C1D550 sprawdzone w24 w?asnych kontrolach x86, bez FM. Native
resolver u?ywa osobno tablicy pocz?tkowej i g??wnej, z tym samym absolutnym indeksem.
Pierwsze dwa puste odczyty nie zawiera?y ?adnych b??dnie opisanych UID zawodnik?w.

Przyk?ad z23lipca2010: UID1610001761 ma3gole w kategorii kontynentalnej, klubowej
zbiorczej i rocznej zbiorczej. Specjalny licznik og?lnego Europejskiego Z?otego Buta
ma0. Jest to obserwacja pr?bki, nie dow?d wszystkich faz/kandydat?w/ko?cowych nagr?d.
PLAYER_STATS_INFO ma te? osobne statystyki dla innego TEAM tego samego CLUB
(D8CCB0); pustej kategorii domy?lnej nie wolno uto?samia? z brakiem wyst?p?w.

Poniewa? du?a kariera bardzo wolno symuluje urlop, u?ytkownik wybra? szybszy test
nowej ma?ej kariery. Nast?pnie zapyta? o reputacje i inne testy. Wyja?niono, ?e
reputacji jeszcze NIE naprawiono. Oczekuje wyb?r pomi?dzy wsp?ln? ma?? pr?b?
reputacji/nagr?d a odczytem istniej?cego zapisu zmaja2011. Nie ma jeszcze potwierdzenia
zamkni?cia FM; nie uruchamia? drugiego procesu i nie przerywa? urlopu samoczynnie.
Nowa ma?a pr?ba: Anglia/PremierLeague only, Small, letni2007, TEST_X54EXT; prawdziw?
dat? fina?u trzeba odczyta? po utworzeniu. Nie przenosi? automatycznie25maja2011
na inny sezon. Przygotowano capture_reputation.py do26 jawnych to?samo?ci,
bez skanowania ca?ej puli PLAYER i bez zapisywania w procesie.

Zbiorczy bie??cy dow?d: runs/ucl-awards-deferral-resume-20261201-a/DELIVERY.json.
Poprawka reputacji i brakuj?ca historia2009/10 pozostaj? niewykonane.


## First live LM award cycle after native deferral fix 1 December 2026

FM24216,new small TEST_X54EXT career354df429-7e6e-4c99-bc24-01b5fbed5616,advanced from20May2008 to23May. All four LM award ends advanced21->22May and stayed advanced. User confirmed both2007/08 history entries and supplied screenshots of GoldenBoot,BestPlayer and DreamTeam. GoldenBoot150936:Diabate1712053777 10goals/16apps,Lautaro1800000020 9/17,Guirassy1607000884 8/10;all three exactly match final COMP_STATS and its goal order. BestPlayer150934:Diony1612002947 5goals/6apps/7.50,Lautaro9/17/7.24,Thuram1800000035 5/14/7.14;all displayed counters match final native records. BestPlayer weighting/eligibility remains open:Kane1607001052 has10apps/7goals/8.00 and cannot be ranked solely by a naive mean-rating rule. DreamTeam is visibly populated.

This validates first-season award publication after the +1day correction,not retrospective2009/10 recovery or all modern award rules. New history/save reload and cold persistence,anotherseason,qualifier-scope policy and globalEuropeanGoldenBoot due5June remain pending. A7July2007 baseline verified all19approved club reputations;by20May2008 Sabah8264/Riga8443/Iberia7370 show substantial growth from4500/4500/4000. Cause is still open;no clamp/new source values applied. Source databases,EXE and package unchanged. B checkpoint20May and companion verified395credits;C23May save requested.

Evidence FM08-Database-Workbench/runs/ucl-awards-deferral-resume-20261201-a/FIRST_SEASON_UI_WINNERS_2007_2008.json and referenced before/after passive reads.


## First LM awards persist after same-process reload — 1 December 2026

User loaded UEFA_AWARDS_SMALL_C.fm and confirmed BOTH LM Golden Boot and Best Player history entries for2007/08 remain visible. Passive PID24216 readback at23May2008 confirms native date22May,history indexes23/24,and ALL1466 UCL PERSON/TEAM appearance/rating/goals tuples unchanged from before the reload. Exact C file SHA246a63ec... remains unchanged and native/managed load completion is logged. Pointer values and unclassified bytes are not archive identities;an overbroad raw-header equality assertion was refused before the check was narrowed to known fields plus actual UI/statistics evidence. No native getter was called.

Evidence: runs/ucl-awards-deferral-resume-20261201-a/C_RELOAD_UI_AND_NATIVE_PASS.json. First-cycle same-process persistence PASS;fresh-process persistence,another annual award cycle,qualification scope/Best Player weighting,missing2009/10 recovery remain OPEN. The GENERAL European Golden Boot's actual deadline in this leap-year career is4June2008,not a copied5June2011 date. User has been asked for a short holiday to6June2008,without another save;await reply/readback. Old C remains the checkpoint. No reputation clamp or source changes.


## 6 June2008 readback

User reached6June2008. Passive24216capture193319529118Z confirms all three native cups now season2008 and current COMP_STATS lists reset for the new year. This is not proof of lost historic statistics. GeneralEuropeanGoldenBoot150967 moved from4June2008 deadline to its next5June2008–5June2009 period;the native history file index alone cannot prove its new laureates. Asked user to open that award and check2007/08;reply pending. LM previous history indexes23/24 remain and new dates targetMay2009. No save/restart requested yet. Evidence JUNE6_NATIVE_ROLLOVER_NOT_GENERAL_LAUREATE_PROOF.json. No historical2009/10 reconstruction.


## User's Golden Boot screen — 6June2008

User said the Golden Boot was open. A PrintWindow capture of FM's own HWND,without changing foreground,shows the LM-specific `Zloty But Pucharu Mistrzow`,not the general European award. It confirms the2007/08entry survives native season rollover:Diabate/MLVitebsk10goals16appearances,Lautaro9/17,Guirassy8/10. Screenshot hash and exact title are recorded in JUNE6_UCL_BOOT_UI_NOT_GENERAL_BOOT.json. The initial foreground pixels were occluded and are explicitly excluded from award evidence. Do not equate any desktop capture with an FM render;prefer the bounded background FM-window capture when another app is foreground.

Asked user to open GENERAL `Europejski Zloty But`,or report that it cannot be found;reply pending. General laureates/history remain unverified. No holiday/save/restart or UI navigation was sent. Missing2009/10 recovery and second/cold cycle remain open.


## General European Golden Boot2008 visible — 1 December2026

User opened the GENERAL `Europejski Zloty But` under Europe/Awards. Bounded PrintWindow capture of FM's own HWND,with executable pinned and foreground unchanged,confirms a NEW2008 history row plus earlier2007and older records. This general award labels the calendar year2008,not the LM-specific2007–2008season label.

Top3visible:Alvaro Marin/Celta29goals33apps58.00points;Andre Miguel Valente da Silva/Porto29goals33apps58.00;Donyell Malen/Roma28goals33apps56.00. The existing2007Totti/Roma row is retained. The6June native period has already rolled to5June2008–5June2009. A passive read of current YEAR_AWARD_DATA+28 finds an empty NEW-period candidate pool;it does not read or disprove the visible historical laureates. No archive getter/native method was called. Do not claim retrospective per-player eligibility/weighted-score proof from that empty current pool.

Evidence: GENERAL_EUROPEAN_GOLDEN_BOOT_2008_UI_AND_CANDIDATES.json and pinned background screenshot general-golden-boot-ui-20261201-c.png under runs/ucl-awards-deferral-resume-20261201-a. General current edition UI PASS. Asked user to save NEW UEFA_AWARDS_SMALL_D.fm at6June2008,preserving C,and leave pause BEFORE reload. Await reply,then verify matched .fm/.uefa and test persistence/cold/second cycle. Old2009/10 recovery,qualifier scope and BestPlayer weighting remain open;no reputation/source changes.


## D fresh-process history persistence ? 1 December2026

UEFA_AWARDS_SMALL_D.fm (6June2008,SHA7e99ce2d...) and matched companion were independently decoded:503 financial confirmations,complete season2007. New FM PID15156 started through the SAME launcher13308;no duplicate launcher or package replacement. Journal owner-20261201-200751321.log confirms authenticated native/managed restoration and gameplay release. Passive capture201357141275Z confirms date and next award periods. User checked all three histories after restart:UCL GoldenBoot and BestPlayer2007?2008 plus GENERAL EuropeanGoldenBoot2008 all retained. DreamTeam is also visible in cold-b PrintWindow capture;that screenshot is not evidence of the other three screens by itself. No native getter or remote write/call used.

Evidence:runs/ucl-awards-deferral-resume-20261201-a/D_FRESH_PROCESS_HISTORY_PASS.json. First-cycle cold persistence PASS. User asked for ONE longer holiday to6June2009,preserving D,to check the second annual award cycle. Waiting for holiday completion;do not restart or interrupt FM. Missing2009/10 historical recovery,BestPlayer weighting and qualification scope remain OPEN. No reputation/source/EXE changes.


## Confirmed qualifier-only UCL Best Player candidate ? 1 December2026

The observed2007/08 UCL BestPlayer winner Lo?sDiony1612002947 belongs to Omonia TEAM460. His final native UCL tuple is6appearances,5goals,ratingSum45. Authenticated C companion proves Omonia won UCL Q1/Q2,lost Q3,then won UEL Q4 and entered the UEL league phase. It is absent from all36UCL league entrants. Thus native award eligibility currently includes qualifier-only players;this is a separate scope issue from the repaired publication deadline. It does NOT prove that UEL goals contaminated UCL counters.

Original D76B60 raw x87 evidence reads signed award+7E percentage and scales stage-derived totals by0.01,with later adjustments. Current BestPlayer/DreamTeam +7E=35;UCL GoldenBoot=0. The precise live minimum and full weighted score are not replayed. User asked whether to exclude qualifications from UCL GoldenBoot,BestPlayer and DreamTeam;decision pending. Merely filtering league-participant clubs is insufficient:qualifying goals of eventual league entrants must also be excluded if approved. No selection policy,history,source or active runtime changed. Current second-cycle holiday continues independently.

Evidence:QUALIFIER_ONLY_UCL_WINNER_SCOPE_CONFIRMED.json and AWARD_MINIMUM_AND_WEIGHT_RAW.asm/json in the awards resume run. Missing2009/10 recovery remains open.


## Second annual award cycle reached - 6June2009

Passive15156 read210427940876Z confirms6June2009 and current UCL1416/UEL1240/Conference2012 competition-stat rows. User checked all THREE new histories:UCL GoldenBoot and BestPlayer2008-2009,GENERAL EuropeanGoldenBoot2009 visible. Background PrintWindow confirms GENERAL2009 winner Endrick/RealMadrid24goals27apps48points;Nkunku/Milan and Dia/Rennes24goals33apps48points. Prior2008Marin/Celta row is retained. The capture is not a native tie-break/counter replay. Evidence SECOND_CYCLE_2009_UI_PUBLICATION_PASS.json.

FM automatic saves overwrote the D filename during holiday;original D6June2008 SHA7e99... is therefore no longer the on-disk D. That does not undo its earlier cold-load evidence. Current autosave8d751c... was copied byte-exact to Dane/games/UEFA_AWARDS_SMALL_2009_AUTO_A.fm;matching companion exists. C SHA246a63... is independently unchanged. Do not claim original D remains available. User asked to save current6June2009 as NEW UEFA_AWARDS_SMALL_E.fm and leave pause before reload;await confirmation. Future long holiday checkpoints should receive a verified separate copy first because auto-save may replace the loaded filename. Missing2009/10 recovery and qualifier exclusion/weighted selection remain open. No FM settings/process writes.
