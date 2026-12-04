# Weryfikacja wzrostu reputacji klubów UEFA

2 grudnia 2026. Zakres zatwierdzony przez użytkownika: kontynuacja testu nagród i opracowanie weryfikacji reputacji. Szerszy cel narzędzi pozostaje wstrzymany. Ten dokument nie zatwierdza nowych reputacji ani zmian istniejących karier.

## Ustalony punkt wyjścia

Obie bazy X54 mają 19 zatwierdzonych reputacji zgodnych z importem. Odczyty małej kariery pokazują poprawny początek i silny wzrost już przed końcem pierwszego sezonu:

| Klub | 7.07.2007 | 20.05.2008 | 6.06.2009 |
|---|---:|---:|---:|
| Sabah | 4500 | 8264 | 9715 |
| Iberia Tbilisi | 4000 | 7370 | 8656 |
| Riga FC | 4500 | 8443 | 9412 |
| Atert Bissen | 2000 | 5368 | 6047 |
| Juventus — kontrola | 8500 | 8496 | 8490 |

To dowód wystąpienia wzrostu pomiędzy początkiem kariery a 20 maja 2008, nie dowód konkretnego błędu funkcji aktualizującej reputację. Daty pochodzą z natywnego zegara. Punkty A/B/E tej próby mają wspólny identyfikator kariery `354df429-7e6e-4c99-bc24-01b5fbed5616`; ich wcześniejsze kontrole zapisów są zachowane.

Najnowszy odczyt wykonano w FM PID 476 po uwierzytelnionym wczytaniu E w świeżym procesie. Rozpoznano wszystkie 19 celów i 7 drużyn kontrolnych, bez brakujących UID. Reputacja pochodzi z TEAM+0x70. Każdy odczyt sprawdza typ TEAM, relację CLUB → pierwszy TEAM, natywny typ oraz stabilność daty i nagłówków. Nie utożsamia CLUB i TEAM przez równość UID.

Obecna konfiguracja ma `LeagueReputationEnabled=false`. Sam ten zapis nie rozstrzyga zachowania całej poprzedniej kariery ani pośredniego wpływu natywnych wywołań UEFA.

## Etap 1 — wykorzystać istniejące dane

1. Zachować źródła, paczkę, konfigurację i potwierdzony zapis E. Istnieje niezależna kopia E wraz z companionem; aktualny E nadal ma ten sam hash.
2. Powiązać każdy pomiar z właściwą karierą, datą, wersją modułu i ustawieniami. Zachować osobno dawną dużą karierę z 2011 — nie łączyć jej punktów z małą próbą jako jednej osi czasu.
3. Zestawić wszystkie 19 klubów, nie tylko cztery najbardziej skrajne. Użyć również klubów o słabym wzroście oraz porównywalnych starszych klubów z tych samych federacji. Siedem silnych europejskich klubów jest kontrolą techniczną, nie wystarczającą grupą sportowo porównawczą.
4. Osobno raportować brak klubu w małej bazie, brak danych oraz reputację zero. Nie traktować braku odczytu jako wartości liczbowej.

Wykonane: potwierdzenie źródeł, pierwszy dzień, odczyt sprzed finałów 2008 i nowy punkt E. Nie trzeba zaczynać kolejnej wielkiej kariery, by potwierdzać sam objaw.

## Etap 2 — znaleźć pierwszy skok

Po zakończeniu bieżącego testu nagród wykorzystać zachowany A lub osobną jego kopię; nie przerywać obecnego urlopu i nie zastępować E.

- Uruchomić lekki pomiar tylko do odczytu, reagujący na zmianę daty. W ramach jednego świata może używać sprawdzonych wskaźników 26 celów, ale po wczytaniu musi ponownie rozpoznać świat i tożsamości. Niestabilne próbki odrzucać i oznaczać lukę zamiast rozluźniać walidację.
- Przy zmianie reputacji zapisać poprzednią i nową wartość, datę, dostępne mecze UEFA oraz etap rozgrywek. Najpierw ustalić dzień skoku, następnie ewentualnie zawęzić odczyt do jego granicy.
- Oddzielić generowanie świata i składów przed startem, rozgrywanie meczu, przejście rundy, przyznanie trofeum oraz roczny reset.
- Nie odpytywać ciągle całej bazy PERSON ani ponownie eksportować setek tysięcy rekordów do każdego pomiaru.

Wynik tego etapu: pierwsze konkretne zdarzenie wywołujące wzrost. Obserwator i taka próba nie są jeszcze wdrożone.

## Etap 3 — rozdzielić hipotezy

### Aktualizacja reputacji

Prześledzić oryginalne funkcje zapisujące TEAM+0x70 i ich wywołania w obsłudze meczu/rundy/sezonu. Getter C61060 potwierdza źródło wartości, ale nie mówi, kto je zmienia. Sprawdzić w szczególności:

- wielokrotne rozliczenie jednego meczu lub rundy;
- wywołanie zarówno starej, jak i nowej ścieżki;
- wpływ rodzaju etapu i liczby spotkań nowego formatu;
- pomylenie reputacji ze współczynnikiem lub innym polem;
- zmianę po wczytaniu bez rozegrania spotkania.

Jeżeli próbki dzienne nie rozstrzygną wywołującej funkcji, przygotować osobną diagnostyczną paczkę z ograniczonym rejestrem wywołań. Dopiero po weryfikacji ABI i nowym uruchomieniu, bez podmiany kodu w otwartym FM. Na razie takich hooków nie zainstalowano.

### Faktyczna siła zespołów

Wszystkie 19 rekordów miało w źródle pustą kadrę i brak przypisania do bieżącej ligi. Jest to wspólna cecha do sprawdzenia, nie potwierdzona przyczyna.

- Odczytać rzeczywistą jedenastkę i rezerwowych z meczu podejrzanego klubu, także szarych/tymczasowych graczy.
- Ustalić ich rzeczywiste parametry albo sposób wyznaczania siły, zamiast polegać wyłącznie na głównym rejestrze PERSON.
- Sprawdzić, czy nowe kluby nie otrzymują zbyt silnych składów tymczasowych, korzystnego domyślnego poziomu lub niewłaściwego sposobu uproszczonej symulacji.
- Ustalić kolejność: najpierw wzrost reputacji czy najpierw nienaturalna siła/wyniki. Możliwe jest wzajemne wzmacnianie tych zjawisk; same dobre wyniki nie dowodzą błędu zapisującego reputację.

### Grupy porównawcze

Porównać: nowe kluby grające w Europie, nowe kluby bez takiego udziału, stare podobne kluby z niegrywalnych lig oraz silne kluby z pełną kadrą. Przy porównaniu CLASSIC/EXT zachować identyczne źródłowe dane klubów i ustawienia szczegółowości.

Sama różnica CLASSIC/EXT nie jest dowodem błędu modułu, jeżeli klub w jednym wariancie gra w pucharach, a w drugim nie. Dokładne wywołanie natywne należy porównywać przy tych samych danych wejściowych; przebiegi różnych karier są materiałem pomocniczym, nie deterministycznym testem tego samego wyniku.

## Etap 4 — warunki przyjęcia poprawki

Poprawkę proponować dopiero po odtworzeniu konkretnej wadliwej ścieżki lub wykazaniu wadliwego modelu danych. Wymagane są:

1. Przypadek reprodukujący błąd przed poprawką i prawidłowe rozliczenie po niej.
2. Rozpoznana przyczyna każdego objętego zmianą zapisu reputacji; bez ręcznego limitu dla listy UID.
3. Kontrola innych klubów oraz zachowania prawidłowego wzrostu po rzeczywistych sukcesach.
4. Brak podwójnego zastosowania po zapisie/wczytaniu i restarcie FM.
5. Jeśli potrzebna jest zmiana danych — identyczna zatwierdzona lista w nowych kopiach obu baz, każdej z jej własnego źródła.
6. Osobna decyzja dla już zawyżonych wartości w istniejących karierach. Nie przywracać automatycznie reputacji początkowej ani nie wymyślać utraconej historii.

## Równoległy test nagród

Uruchomiono istniejący AwardsDeferralFix po kontroli faktycznego parsera GUI i wszystkich wejść runtime. Użytkownik wczytał E; natywny odczyt potwierdził 6 czerwca 2009 i zachowane liczniki statystyk: LM 1416, LE 1240, LK 2012. Poproszono o urlop do 6 czerwca 2011.

Po dojściu sprawdzić w interfejsie historie obu nagród LM za 2009/10 i 2010/11 oraz ogólnego Europejskiego Złotego Buta za 2010 i 2011, a następnie ich zachowanie w nowym zapisie i po wczytaniu. Własny Złoty But LM i ogólny Europejski Złoty But to różne nagrody. Nie zmieniano zakresu kwalifikacji — decyzja użytkownika nadal jest potrzebna.

## Dowody

- `FM08-Database-Workbench/runs/release-awards-reputation-20261202-a/`: kontrola paczki, uruchomienie GUI i E_START.
- `FM08-Database-Workbench/runs/ucl-awards-deferral-resume-20261201-a/reputation-20261202T075158770711Z/RESULT.json`.
- Odczyty reputacji `reputation-20261201T180605011382Z` i `reputation-20261201T183717874862Z` w tym samym katalogu prób.
- `UEFA_NEW_CLUB_REPUTATION_AUDIT_20261201.md`: pierwotny audyt źródeł i dużej kariery.

Nie zmieniono reputacji, źródeł baz, EXE, polityki nagród ani aktywnego modułu. Bieżące działanie to istniejąca próba nagród i plan diagnostyczny reputacji.


## Two-year holiday readback - 2 December2026

User reported June;passive FM476 capture confirms6June2011. Native cup season2010 with UCL1205/UEL1112/Conference2005 current stat tuples;actual trophy verification in ownerjournal confirms all3finals. UCL award periods end26May2011,generalGoldenBoot period ends5June2011. These counters/dates are NOT historical-laureate proof. Asked userUIcheck BOTH2009/10+2010/11 entries for UCLGoldenBoot/BestPlayer andgeneral2010+2011;awaitresponse. No nativehistorygetter invoked.

Same26club targets resolve as seniorfirst/type0;2009->2011 Sabah9715->9960,Iberia8656->9161,Riga9412->9850,Atert6047->8205,Juventus8490->9825. Different sporting paths matter;no newrootcause orclampclaim. CurrentE was overwritten by FM autosave:7b71f444197cbf6be1836883de075d73db49c67b1e8e5f46fb069b33b4bc3a6b,matchedcompanionexists;original2009E is stillpreserved under earlier small-e-save-check/preserved. Do not label autoE as6June2011 manualcheckpoint;save date notdecoded. Evidence release-awards-reputation-20261202-a/{JUNE2011_CAPTURE,REPUTATION_AFTER_TWO_YEARS}.json and runtime-stats/reputation20261202T083509 captures. No game/source/package writes.


## Club reputation priority native writer map - 2 December2026

User cleared old paused application goal and explicitly requested new highestprioritycontinuous reputationanalysis goal;formalgoal now ACTIVE. Earlier toolingscope remains preserved/incomplete,not markedcomplete. OriginalEXE157f/R5sourcehashes+Capstone:31selectedword+70instruction-boundary candidates(6selfchecks),notallTEAMproof. ExactC9CFA0wordsetter RET4;CLUBdeltaC61080 uses C708C0kind0/2+native1..10000bound,absoluteC5EA60.30verifieddirectcallboundaries across5targets;784A70hasAA5E60caller,7E23B0publishesrecordvalue, D734C0calibration hasD6A7C0caller. No dynamic execution-count proof.

Passive26currenttargets confirm all19newRaw54=Raw5C=0/byte60=0. HoweverD734C0 first gate(vtable88=D6D140) requiressettings64nonnull andCompE9in0/1/14. ActualJune2011UCL21/UEL22/CF22 meanFALSE. Do notblameD734C0justfromitsformula;otherobjects/historypending. Source/native/field evidence in runs/club-reputation-priority-20261202-a;newdoc UEFA_REPUTATION_NATIVE_WRITERS_20261202.md mirrored. NoJava/gamewrites/nativecalls/newhooks/DBchanges. NEXT exactpostmatchsetter/caller+firstday capture,temporaryplayers;Fsaveasked/pending,noautomaticreload/restart. Userawardreplyconfirmsawards withunspecifiedPlayerOfYear2011exception;do notassume calendaridentity/due date. RootcauseOPEN.
