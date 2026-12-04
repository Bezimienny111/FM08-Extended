# Szczegółowe etapy prac nad bazami — 30 listopada 2026

Rozwinięcie DATABASE_TOOLING_EXT_SUPERLEAGUES_PLAN_20261130.md. Użytkownik zatwierdził ciągłą realizację w osobnym FM08-Database-Workbench. Bieżące stany częściowych dostaw i pozostałych bramek zapisujemy w STAGES.json oraz DATABASE_WORKBENCH_PROGRESS_20261130.md; poniższe warunki odbioru pozostają pełnym zakresem. Istniejący kod i wcześniejsze testy są materiałem do ponownego użycia, nie automatycznym potwierdzeniem całego nowego procesu. Cel 3D pozostaje wstrzymany.

## Organizacja i definicja ukończenia

Każdy etap ma kartę: identyfikator, stan, zależności, konkretne pliki wejściowe, wynik, dowód sprawdzenia, nierozwiązane sprawy i następny krok. Stany: plan / praca / gotowe poza grą / oczekiwanie na decyzję lub test / zaakceptowane. Oczekiwanie w jednym etapie nie wstrzymuje niezależnych prac.

Przy etapie trwającym dłużej przekazujemy krótkie postępy, a przeszkodę zgłaszamy od razu z tym, czego dotyczy i co można kontynuować. Po zakończeniu podajemy wynik zamiast listy wykonanych wyszukiwań. Nie tworzymy nowych wersji bazy dla samej zmiany dokumentacji, CSV lub kodu jeszcze nieużytego do zapisu.

Native readback, otwarcie/zapis SI, nowa kariera, zapis/wczytanie i przejście sezonu mają osobne wyniki. Kontrole poza grą skupiają się na referencjach, skutkach operacji i przypadkach błędnych. Próby w FM skupiają się na zachowaniu silnika, którego nie dowodzi sam zapis pliku. Testy już potwierdzone ponawiamy tylko przy zmianie ich zależności albo wykryciu nowego ryzyka.

## Wspolny etap TEAM01 - drugie zespoly, rezerwy i mlodziez

- 1 grudnia: zrodlowa kolejnosc CLUB->TEAM i pole typu rozstrzygniete osobnym czytnikiem.24168list/24290TEAM w OBU wariantach,648klubow wielozespolowych;266346niezaleznych kontroli.NET na wariant. Oryginalny blok odczytu typu przeszedl62468kontroli x86 z atrapami IO.537pustych osadzonych nazw obslugiwanych pelnym parserem ogona,bez wskazywania przypadkowego bloku zer. Dowod `Workbench/runs/TEAM_SOURCE_STRUCTURE_DELIVERY_20261201.json`. Jeszcze NIE jest to podpiete do wspolnego modelu/konsumentow ani potwierdzone w nowej karierze;582puste listy zachowane bez tworzeniaTEAM.

- Aktualizacja 1 grudnia: poprawny parser FAMILY jest juz podpiety w KOPIACH kompilacyjnych natywnego eksportera i wykonawcy. Oba warianty:24290relacji/206342surowe umowy;22akcje/13operacji na nowych kopiach przeszly pelny niezalezny readback.95kontroli kazdego binarium i50testow;GUI i odmowy falszywych raportow PASS. Dowod `Workbench/runs/TEAM_NATIVE_TAIL_DELIVERY_20261201.json`. Pierwszy TEAM/typ runtime i pozostali konsumenci nadal PENDING;caly etap nie jest zaakceptowany. Starsze checkpointy ponizej pozostaja historia. Cel wznowiony przez uzytkownika 1 grudnia.

- Najnowszy checkpoint: pelny parser ogona TEAM potwierdza24290relacji FAMILY w obu zrodlach,4bledne wskazania starego resolvera;194083kontrole.NETna wariant. Dawne700brakow relacji zamkniete w odczycie. Pierwszy TEAM/typ runtime i podlaczenie starego eksportera/writera nadal PENDING. Dowod Workbench/runs/TEAM_TAIL_READBACK_DELIVERY_20261130.json. Cel wstrzymany na prosbe uzytkownika.

- Dowod czesciowej dostawy: Workbench/runs/TEAM_IDENTITY_DELIVERY_20261130.json;24290rekordow na wariant,40855rekordow starego snapshotu,72pelne wiersze tabel,14testow. Bez ingerencji w aktualny FM.

- Status: czesciowo gotowe poza gra: wspolny model,odczyt relacji FAMILY w obu bazach,adapter archiwalnego snapshotu i opcjonalny podglad kolejki. Pierwszy TEAM/typ w DAT i integracja pozostalych odbiorcow nadal do wykonania;pelne relacje tail potwierdzone w najnowszym dowodzie. Poprawka wczytywania nie oznacza gotowosci wszystkich odbiorcow.
- Cel: jeden kontrakt klasyfikacji CLUB/TEAM oraz adaptery odczytu dla plikow bazy i dzialajacej gry. Osobno zapisujemy tozsamosc klubu, kanoniczny TEAM, relacje pierwszego zespolu, potwierdzony typ natywny oraz uprawnienie do danych rozgrywek.
- Prace: najpierw mapa potwierdzonych relacji i typow; potem indeks/diagnostyka; dopiero po readbacku podlaczenie wyboru klubow, transferow, przydzialow UEFA, konwersji EXT i superlig. Indeks powiazany z hashem zrodla/swiatem; po wczytaniu nie uzywac starych adresow ani nieaktualnej klasyfikacji.
- Niezmiennik: pelna tabela sportowa zachowuje wszystkich uczestnikow. Wykluczenie drugiego zespolu z awansu UEFA nie usuwa go z tabeli i nie podstawia w jego miejsce pierwszego zespolu/rodzica.
- Zakaz: rozpoznawania po nazwie, sufiksie lub zakresie UID; uznawania kazdego niezerowego typu za te sama kategorie; automatycznego tworzenia klubu albo zmiany tozsamosci przy niejasnej relacji.
- Odbior: zespol drugiego skladu w lidze seniorow; kilka TEAM jednego CLUB; wlasciciel kontraktu a rzeczywista kadra; brak pierwszego TEAM; nieznany typ; duplikat tozsamosci; zapis/wczytanie i starszy .uefa; mala baza i obca baza. Bledy podaja COMP/rok/TEAM/CLUB/typ i dowod zrodla, bez oslabiania pozostalych walidacji.
- Dowody dotychczasowej poprawki oraz ograniczenia: LAUNCHER_TABLE_LOAD_FIX_20261130.md. Stan wspolnego etapu: FM08-Database-Workbench/STAGES.json -> TEAM01. To plan narzedzi, bez zmieniania obecnej kariery lub zaakceptowanych rekordow baz.

## A. Uporządkowanie i wspólny warsztat

### A01 — Rejestr baz źródłowych
- Wejście: checkpoint, manifesty i zatwierdzone wyniki poprzednich prób. Wybrać konkretną parę źródeł, nie najwyższy numer katalogu.
- Prace: zapisać identyfikator linii bazy, wariant, ścieżkę, wersję, hashe, rodzica oraz oddzielne statusy SI/FM. Określić, czy pliki po SI różnią się od dawnych manifestów.
- Wynik: rejestr podstaw z jednoznacznym wskazaniem CLASSIC i EXT. Zapisy kariery pozostają osobną kategorią.
- Odbiór: obie podstawy istnieją i przechodzą kontrolę; brak dowodu akceptacji jest jawny. Nie zamieniać podstaw w razie problemu bez odnotowania decyzji.

### A02 — Inwentaryzacja rzeczywiście używanych narzędzi
- Wejście: operations/quick, edytor, wykonawcy importów, eksportery, narzędzia sponsorów/reputacji i przygotowania UEFA.
- Prace: znaleźć rzeczywiste punkty wejścia, helpery, binaria, komendy builda i dowody. Sprawdzić skutki uboczne oraz obecność niedozwolonego kasowania także w wywoływanych skryptach.
- Wynik: katalog z polami: operacja, plik, wersja/hash, schemat, obsługiwany format, zapis/odczyt, dowód, ograniczenia i zalecany zamiennik starej wersji.
- Odbiór: każde zadanie bieżącego zakresu wskazuje jeden kanoniczny wykonawca albo jawna luka. Historyczne pliki zostają na miejscu.

### A03 — Instrukcja wyboru i używania narzędzi
- Zależność: A01–A02.
- Prace: przygotować krótką tabelę „potrzeba → komenda → wymagane dane → sprawdzenie”; ustalić jawne source/output, zasady dwóch gałęzi i obsługi błędu. Starszy przykład nie może nadpisać aktualnej decyzji.
- Wynik: instrukcja operacyjna dla agenta oraz propozycja odsyłacza w AGENTS.md. Stare procedury zachowują historię, ale mają czytelny aktualny punkt wejścia.
- Odbiór: przejść instrukcję dla transferu, wypożyczenia i zmiany nazwy bez poszukiwania nowego adaptera. Nie wykonywać fikcyjnych zmian w bazie produkcyjnej.

### A04 — Pomiar kosztu obecnego procesu
- Zależność: A02; użyć kontrolowanych nowych kopii/eksportów po rozpoczęciu implementacji.
- Prace: zmierzyć odczyt, kompilację, indeksację, zapis, kompresję, walidację, rozmiary i pamięć szczytową. Oddzielić pierwsze wykonanie od wykonania z cache.
- Wynik: tabela kosztów dla tego samego zakresu danych. Wskazać dwa lub trzy dominujące koszty.
- Odbiór: porównanie ma tę samą bazę i operacje. Nie uznawać krótszego czasu dzięki pominięciu walidacji za optymalizację.

### A05 — Jeden indeks źródła
- Zależność: A01–A02.
- Prace: oprzeć indeks na istniejącym czytniku. Indeksować UID/typ, imiona/aliasy, daty, klub właścicielski, klub gry, kontrakty, wypożyczenia, powiązania TEAM/FAMILY oraz rozgrywki. Obsłużyć różnicę UID i indeksu natywnego.
- Wynik: lokalny indeks wyszukiwania przypięty do hashów źródła, proponowany SQLite. Nie jest alternatywną bazą gry.
- Odbiór: wyniki wybranych wyszukiwań zgadzają się z niezależnym odczytem; zmiana źródła/SI unieważnia zależny cache. Nie używać dawnych offsetów do nowego pliku.

### A06 — Rejestr tożsamości i decyzji
- Zależność: A05.
- Prace: zebrać zatwierdzone TM ID ↔ UID i historyczne decyzje o dublach. Klucz obejmuje typ encji i linię bazy. Odrzucony profil pozostaje oznaczony, a poprawienie mapowania zachowuje poprzednią decyzję.
- Wynik: trwały rejestr z pochodzeniem, statusem i datą decyzji. Osobne mapowania osób, klubów i rozgrywek.
- Odbiór: ten sam TM ID nie prowadzi do dwóch aktywnych profili w tej samej linii bez jawnego konfliktu; identyczny numer UID w obcej bazie nie daje automatycznego dopasowania.

### A07 — Wspólny plan i wykonawca paczki
- Current 30 Nov: canonical paired executor supports 13 operations / 22 actions,including exact baseline-loan return before transfer/release,final-owner plus new loan and source-bound manager NAME UID comparison. Both own X54/EXT native copies/full independent readback PASS. General same-PERSON chains,global identity coverage and SI/FM/production gates remain open. Evidence: Workbench/runs/BASELINE_LOAN_SEQUENCE_DELIVERY_20261130.json.

- Zależność: A03, A05–A06.
- Historical checkpoint (superseded by current status above): Postęp 30 XI: wspólny plan/wykonawca obsługuje już pięć operacji relacji oraz CA/PA; próba 8 zmian w obu własnych gałęziach przeszła pełny odczyt i kontrolę bajtową. Nadal brakuje integracji pozostałych szybkich operacji, chronologii jednego UID i odbioru produkcyjnego. Aktualne dowody w STAGES.json; nie traktować tego częściowego wyniku jako ukończenia A07/A09.
- Prace: ustalić schemat planu z action_id, źródłem, oczekiwanym stanem przed, stanem po, zgodą, wersją i zależnościami. Wykorzystać QuickNative i istniejące helpery. Dodać obsługę wielu rodzajów zmian w jednym odczycie/zapisie każdej gałęzi.
- Available technical commands: batch_plan.py prepare/check and batch_execute.py. They share the native executor and independent readback. Production admission is still pending; isolated regression adapters remain for comparison only.
- Odbiór: błędny rekord zostaje wykryty przed zmianą wynikowej bazy; druga realizacja tej samej paczki nie mnoży zmian; awaria drugiej gałęzi nie daje statusu gotowej pary. Źródła niezmienne, nieudane wyniki i logi zachowane.

### A08 — Jedna obowiązkowa kontrola dubli
- Zależność: A06–A07.
- Prace: podłączyć istniejący guard do wszystkich wspieranych CREATE; aktualizacje istniejących osób nie mogą tworzyć PERSON. Sprawdzać obie podstawy i nowe rekordy bieżącej paczki. Przy bliskim kandydacie pytać o decyzję, nie scalać.
- Wynik: wspólna bramka tożsamości i lista konfliktów, z zabezpieczeniem przed reaktywacją wycofanych dubli.
- Odbiór: przypadki identycznej nazwy, aliasu, daty przesuniętej kalendarzem, dwóch graczy o tej samej nazwie i dwóch CREATE tej samej osoby dają właściwy wynik. Brak danych identyfikacyjnych nie obchodzi bramki.

### A09 — Odbiór warsztatu
- Zależność: A04, A07–A08.
- Prace: porównać nowy przebieg ze starymi sprawdzonymi operacjami na tej samej próbce. Zweryfikować niezmienione pola i wspólny zakres CLASSIC/EXT.
- Wynik: pierwsza wspierana wersja warsztatu, instrukcja i dowody. Nie trzeba w tym etapie przepisywać każdego dawnego skryptu.
- Odbiór: funkcjonalna zgodność i jawny pomiar oszczędności. Kolejne narzędzia przenosić do katalogu, gdy potrzebuje ich konkretne zadanie.

## B. Transfery i wygodne wskazywanie UID

### B01 — Zakres i daty pierwszej aktualizacji
- Prace: przygotować propozycję lig, daty odcięcia oraz sposobu odwzorowania dat rzeczywistych na kalendarz FM08. Odróżnić aktualny stan kadry na start od przyszłego transferu w karierze.
- Decyzja użytkownika: zakres pilota i reguła dat, jeśli nie wynika jednoznacznie z zatwierdzonej paczki.
- Wynik: jeden opis danych wejściowych i polityki dat; w każdym rekordzie przechowywać obie daty.
- Odbiór: brak podwójnego przesunięcia 19 lat; transfer zapowiedziany na przyszłość nie staje się automatycznie bieżącym przypisaniem.

### B02 — Wspólne pobieranie i cache źródeł
- Zależność: A02, B01. Użyć istniejącego SDK i wcześniejszych surowych odpowiedzi jako materiału testowego.
- Prace: przypiąć wersję biblioteki; zachować każdą odpowiedź przed uproszczeniem, także historie pobierane wewnętrznie przez SDK. Dodać ograniczenie tempa, timeouty, liczbę prób i wznowienie po przerwaniu.
- Wynik: kolektor z raportem pokrycia, kosztu żądań i błędów. Ręczne uruchamianie cyklu miesięcznego/dwumiesięcznego, bez automatycznej publikacji.
- Odbiór: brak odpowiedzi i pusta kadra są rozróżniane; ponowienie korzysta z poprawnego cache; żaden błąd HTTP nie generuje odejścia gracza.

### B03 — Rejestr ruchów i wyznaczenie stanu końcowego
- Zależność: B02.
- Prace: rozszerzyć transfer_delta.py. Zapisać zdarzenia, rewizje, kierunek, typ i daty. Obserwować obecnych i poprzednich zawodników klubów, również po odejściu poza zakres lig. Zbudować chronologiczną sekwencję ruchów jednej osoby.
- Wynik: surowy rejestr zdarzeń oraz osobno proponowany stan na datę paczki.
- Odbiór: poprawna obsługa transferu, wolnego transferu, pożyczki, powrotu, anulowania/korekکty i kilku zdarzeń. Brak pokrycia przyjścia i odejścia między migawkami pozostaje jawną luką do uzupełnienia, nie gwarancją kompletności.

### B04 — Minimalne ulepszenia wyszukiwania w edytorze
- Zależność: A05; niezależne od ukończenia sieci.
- Prace: pokazać bazę/gałąź, wyszukiwanie UID/nazwy/aliasu, przycisk kopiowania UID, właściciela i klub gry, datę urodzenia oraz kontrakt. Zapewnić responsywność interfejsu przy dużym zbiorze.
- Wynik: działający podgląd ułatwiający ręczne wskazanie osoby.
- Odbiór: wyszukiwanie nie wymaga ponownego wczytania bazy, a wybór osoby nie powoduje zapisu. Porównać wyniki z indeksem i natywnym odczytem.

### B05 — Kolejka decyzji i import UID
- Zależność: A06, B03–B04.
- Prace: wczytywać propozycje z trwałym action_id. Pokazać gracza TM, źródło, datę, kluby i kandydatów FM. Przyjąć pojedynczy UID albo wiele par action_id;UID. Zapisać stan kolejki przy zamknięciu.
- Wynik: zakładka aktualizacji oraz ten sam format CSV/JSON do pracy poza GUI.
- Odbiór: sortowanie tabeli nie zmienia powiązania decyzji, błędny UID nie zatwierdza wiersza, ponowne otwarcie zachowuje decyzje. Wybranie UID nie zatwierdza brakujących dat lub warunków umowy.

### B06 — Pełna semantyka transferu i wypożyczenia
- Zależność: A07–A08, B03.
- Prace: dodać jawne zakończenie kontraktu i powrót z wypożyczenia. Rozróżnić zmianę właściciela podczas pożyczki od jej zakończenia. W podglądzie pokazać usuwane/zastępowane relacje rekordów i przyszłe transfery. Nie stosować niejawnie starego domyślnego kontraktu.
- Wynik: minimalne brakujące operacje wspólnego wykonawcy oraz walidator ich warunków.
- Odbiór: właściciel, klub gry i rodzaj umowy są zgodne; return nie emerytuje osoby i nie przenosi własności. Nieznanych opłat, płac czy dat nie zastępować wymyślonymi faktami. Wymagana polityka braków ma być jawna.

### B07 — Podgląd całej paczki przed zapisem
- Zależność: B05–B06.
- Prace: zestawić old→new, listę zmian kontraktów, liczbę osób/umów, obie gałęzie i odłożone konflikty. Zatwierdzone podzbiory muszą mieć własny manifest, bez zgubienia zależnych ruchów.
- Wynik: konkretna paczka do oceny, bez potrzeby ręcznego wprowadzania danych klubów przez użytkownika przy każdym graczu.
- Odbiór: przed wykonaniem dokładnie wiadomo, co się zmieni; osoba o znanym UID nie otrzymuje nowego profilu.

### B08 — Pilot zapisu na obu bazach
- Zależność: A09, B07.
- Prace: wykonać małą paczkę obejmującą różne typy ruchów; niezależnie odczytać zmienione osoby i ich relacje, porównać chronione pola i zgodność CLASSIC/EXT.
- Wynik: nowa testowa para, raport, instrukcja sprawdzenia w SI i grze.
- Odbiór: UID zachowane, brak nowych dubli, źródła niezmienne, poprawna ponawialność. SI i nowa kariera mają osobne statusy; testować zakończenie pożyczki i zaplanowane zdarzenie, jeśli występują w pilocie.

### B09 — Druga aktualizacja i normalna praca
- Zależność: B08.
- Prace: przeprowadzić następny cykl z nowymi i skorygowanymi danymi. Zmierzyć liczbę ponownie wykorzystanych mapowań i liczbę pytań do użytkownika.
- Wynik: procedura miesięcznej/dwumiesięcznej aktualizacji z możliwością wznowienia.
- Odbiór: stare poprawne ruchy nie są ponownie nakładane, użytkownik nie wyszukuje drugi raz zatwierdzonych UID, korekta źródła daje widoczną rewizję. Pełny zakres lig rozszerzać dopiero po pilocie.

## C. Wewnętrzny konwerter CLASSIC → EXT

### C01 — Kontrakt obsługiwanego wejścia
- Zależność: A01–A02.
- Prace: zdefiniować dokładny format FM08 8.0.2, wymagane tabele, języki i relacje. Rozpoznać źródło CLASSIC, wcześniejszą EXT i nieobsługiwany format.
- Wynik: polecenie inspect z konkretnym raportem przyjęcia/odmowy.
- Odbiór: FM07, zapis .fm lub niekompletne dane nie przechodzą jako poprawna baza. Nazwa folderu nie zastępuje rozpoznania formatu.

### C02 — Profil wymagań konkretnej wersji UEFA
- Zależność: C01 i katalog A02.
- Prace: zebrać wymagane COMP, nazwy i etykiety, dane dwóch sezonów wejściowych, retention, wersje polityki, pliki runtime i katalog launchera. Wskazać zapisujący komponent dla każdego elementu.
- Wynik: wersjonowany profil konwersji z macierzą zgodnych wersji modułu.
- Odbiór: każdy wymóg ma źródło i walidator; nie kopiujemy całego katalogu badań ani nie polegamy na plikach pozostałych w starym workspace.

### C03 — Audyt zaszytych identyfikatorów
- Zależność: C02, A05–A06.
- Prace: przejrzeć UID używane przez generator wejść i runtime. Rozróżnić identyfikatory standardowe, projektowe i indeksy źródłowe. Sprawdzić konflikty nowej Conference oraz zależności klubów i nazw rund.
- Wynik: tabela: można mapować / wymaga parametryzacji / zarezerwowane / blokada.
- Odbiór: żaden niezgodny UID nie jest nadpisany; konflikt nie powoduje podmiany innego klubu czy rozgrywek. Parametryzacja, jeśli potrzebna, ma własny test zgodności starej paczki.

### C04 — Uczestnicy i daty pierwszego sezonu
- Current 30 Nov: source-era compiler,private paired readers and rebuilt technical bootstrap JSON/native seed/XML graph PASS for both declared native-year variants.245managedseed checks each,2577reader/82legacy and44Python tests;3actual preoutputrefusals.108technicalclubs/396fixtures/8256byteABI;pre-start binding is not sporting allocation. C06original-to-final identity,new runtime/native proof and exact target,foreign facts/TEAM01/SI/FM remain pending. Existing deployed launcher and source inputs unchanged. Evidence: Workbench/runs/SOURCE_ERA_SEED_DELIVERY_20261130.json; earlier evidence preserved.
- Zależność: C02–C03.
- Prace: przygotować konkretny plan obsady i rozstawienia dla obcej bazy. Oddzielić profil historyczny od współczesnego. Rozwiązać brakujące kluby i znaczenie dat startu.
- Decyzja użytkownika: epoka/obsada oraz niejednoznaczne tożsamości. Nie wpisywać automatycznie współczesnych klubów do historycznej bazy.
- Wynik: kompletne, zamrożone wejścia sezonów związane z UIDs źródła.
- Odbiór: właściwa obsada na każdą deklarowaną datę, brak cichych zastępstw, współczynniki historii nie zmieniają się bez osobnego zlecenia.

### C05 — Plan i nowa kopia EXT
- Zależność: A07–A09, C04.
- Prace: wykonać przeglądalny plan, następnie użyć wspólnych writerów do nowej kopii. Dodać wyłącznie wymagane dane/relacje EXT i zachowanie klubów. Istniejące osoby, kadry, sponsorzy i ligi pozostają chronione zakresem.
- Wynik: kandydat EXT, raport rekordów old→new i pochodzenie.
- Odbiór: niezależny odczyt, brak kolizji; porównanie poza zakresem wykazuje brak niezamierzonych zmian. Druga konwersja nie dodaje drugiej Conference.

### C06 — SI i końcowe powiązanie z launcherem
- Latest owned input-bundle delivery: relative16roles/19files,77real-controller checks after relocation,7corruption refusals,55targeted tests. Original sources/target untouched;no fullgame/finaldatabase/launcher admission. Actual SI/post-SI and final package still pending. Evidence Workbench/runs/CONVERSION_RUNTIME_BUNDLE_DELIVERY_20261130.json.
- Current 30 Nov: isolated45file SI-review copy prepared; original/source-era and final canonical inventory identities distinguished. Fresh exact owned native/controller/policy checks PASS83/1150/2115native +5/43/14managed;51Python tests. Actual SI/post-SI flow,final portable metadata/catalog/deployment,new target revision and FM acceptance PENDING. Existing target matrix and launcher unchanged. Evidence Workbench/runs/CONVERSION_FINALIZATION_AND_RUNTIME_PAIR_DELIVERY_20261130.json.
- Zależność: C05.
- Prace: przeprowadzić zapis SI, odczyt po SI i wyliczyć końcowe hashe. Zbudować osobny katalog kompatybilności oraz przenośny komplet zasobów.
- Wynik: baza wskazana jednoznacznie jako zgodna z konkretnym modułem.
- Odbiór: zmiana źródła po finalizacji jest wykrywana. Filtr ON i OFF zachowuje dotychczasowe reguły. Do momentu osobnego dowodu nie obiecujemy konwersji bez SI.

### C07 — Próby na trzech klasach baz
- Zależność: C06.
- Prace: kolejno nasza CLASSIC, jedna obca baza standardowa, potem baza z niestandardowymi klubami/UID. Nie wybierać od razu najbardziej złożonej bazy jako jedynej próbki.
- Wynik: raporty osobno dla każdej klasy wejścia i instrukcja obsługi wyjątków.
- Odbiór: nowa kariera, poprawna obsada, utrzymanie klubów w małej bazie, zapis/wczytanie, eliminacje i następny sezon. Alternatywny start sprawdzić tam, gdzie jest deklarowany jako obsługiwany.

### C08 — Powtarzalna produkcja wewnętrzna
- Zależność: C07.
- Prace: zamrozić wersję profilu, listę obsługiwanych wejść i instrukcję wznowienia. Rozstrzygnięcia tożsamości zachować dla danej linii bazy.
- Wynik: komenda przygotowująca znaną bazę bez ponownej analizy jej struktur.
- Odbiór: identyczne wejścia i decyzje dają identyczne znaczenie danych; nieznana klasa źródła ma jasny raport zamiast zgadywania. Zmiana obecnej produkcji dwóch własnych gałęzi wymaga osobnej akceptacji po tym etapie.

## D. Superligi i wyłączenie reszty świata rozgrywek

### D01 — Zatwierdzony pilot i pozostałe reguły sportowe
- Zatwierdzone: wyłącznie superligi, bez UEFA i rozgrywek reprezentacji. Pilot: jedna liga, zatwierdzona lista 20 klubów, mecz i rewanż, 38 kolejek. Obsada jest zamrożona po UID w `FM08-Database-Workbench/config/superleague_pilot_policy.json`; nie wybierać jej ponownie według reputacji.
- Późniejsze ligi mają być równoległe i zamknięte, bez awansów oraz spadków. Przykład 4 × 20 ze wspólnej puli 80 klubów jest kierunkiem, nie zatwierdzoną docelową liczebnością. Stała obsada lub losowanie z puli oraz termin/częstotliwość losowania pozostają do decyzji.
- Docelowo osobny własny puchar z kwalifikacją według miejsc w tych ligach; liczba miejsc, format i kalendarz pozostają do decyzji. To nie są puchary UEFA i nie włączamy tego pucharu w pierwszym pilocie.
- Przygotować propozycje rejestracji, finansów i losu klubów poza strukturą. Osobno mecze towarzyskie i treningowe. Gospodarz techniczny i jego zdolność do obsługi równoległych lig wymagają weryfikacji, nie zmiany narodowości klubów.
- Wynik: specyfikacja zatwierdzonego pilota oraz lista nierozstrzygniętych reguł rozszerzenia; decyzje zapisane także w `config/superleague_future_design.json`.
- Późniejsze zatwierdzenie 30 XI: limit według LM 2026/27 — 5 zmian, 12 rezerwowych, 3 przerwy w grze; przerwa meczu nie zużywa okna. Bez limitu narodowości w składzie. Wymagane pełne egzekwowanie okien; obecne gettery 5/12 nie wystarczają. Nie wdrażać wcześniejszej propozycji 3 z 7.
- Zatwierdzone finanse jednej ligi 20 klubów: współczesna pula TV Premier League 2025/26 w GBP, 2 917 700 000 rocznie, bez centralnych przychodów komercyjnych. Każdy klub 106 405 000 części równej plus udziały 20…1 po 3 760 000 według końcowej pozycji. Równy podział angielskiej puli wyboru transmisji jest jawnym zatwierdzonym uproszczeniem. Bez premii za wynik pojedynczego meczu; dotychczasowe umowy sponsorskie zachowane. Harmonogram, konwersja jednostek natywnych i brak powtórnej wypłaty wymagają wdrożenia. Szczegóły w `config/superleague_tv_approved_20261130.json`; zerowe TV odrzucone.
- Odbiór: użytkownik akceptuje zasady wpływające na rozgrywkę, a wybory techniczne zostają po naszej stronie.

### D02 — Inwentaryzacja aktywności rozgrywek
- Prace: zbudować graf zależności dla lig, pucharów, superpucharów, regionalnych, rezerw/juniorów, kontynentalnych, światowych i reprezentacji. Wskazać inicjalizację, terminarz, kwalifikacje, zamknięcie sezonu i odtworzenie.
- Wynik: macierz mechanizmów „kto uruchamia / kto używa / jak sprawdzić brak działania”.
- Odbiór: każde pozostawione pole lub obiekt ma uzasadnienie; brak widoku i brak grywalności nie są dowodem dezaktywacji.

### D03 — Wybór gospodarza superligi
- Zależność: D01–D02.
- Prace: porównać istniejącą ligę jako gospodarza z osobnym modułem. Osobno sprawdzić kilka grup jednego COMP i osobne COMP na tym samym poziomie; cztery pozycje w liście poziomów nie dowodzą czterech równoległych lig. Zbadać wpływ federacji na obcokrajowców, pozwolenia, podatki, nabór, finanse i rejestrację.
- Wynik: jedna rekomendowana droga z zakresem niezbędnych zmian; jeśli żadna nie jest potwierdzona, mały eksperyment wykonalności.
- Odbiór: nie zmieniać narodowości klubów ani tożsamości kraju jako niejawnego skrótu. Możliwość objęcia wszystkich klubów musi być sprawdzalna.

### D04 — Ograniczony test utworzenia ligi
- Zależność: A07–A09, D03.
- Prace: przygotować osobną bazę i profil eksperymentalny, jedną obsadę, grupę, terminarz i dyscyplinę. Na tym izolowanym etapie inne rozgrywki mogą jeszcze działać, ale nie uznajemy go za gotowy eksperyment tylko-superligi.
- Wynik: pierwsza działająca superliga z meczami i tabelą.
- Odbiór: właściwa liczba zespołów i meczów, poprawne daty, brak podwójnego członkostwa, zapis/wczytanie.

### D05 — Wyłączenie ligi i pucharów kraju gospodarza
- Zależność: D02, D04.
- Prace: odłączyć stare awanse/spadki, puchary, superpuchary i poboczne grupy gospodarza w zakresie potrzebnym superlidze. Zachować wymagane obiekty nieaktywne, jeśli silnik ich potrzebuje.
- Wynik: pilot nie jest dublowany przez dawną ścieżkę krajową.
- Odbiór: brak starych meczów/kwalifikacji/wypłat po pierwszym resecie, nie tylko puste menu.

### D06 — Wyłączenie pozostałych rozgrywek klubowych
- Zależność: D05.
- Prace: rozszerzać wyłączenie kategoriami: inne ligi krajowe, puchary, rezerwy/juniorzy, pozostałe kontynenty i turnieje światowe. Testować punkty natywnej automatycznej reaktywacji.
- Wynik: jedynie zatwierdzone superligi planują oficjalne mecze klubowe.
- Odbiór: porównać harmonogramy, wydarzenia i liczniki symulacji; uwzględnić mecze uproszczone i kalendarze doładowywane na żądanie. Brak danych w jednym odczycie nie jest dowodem braku rozgrywek.

### D07 — Reprezentacje i powołania
- Zależność: D02, częściowo równoległe do D06 po poznaniu właścicieli obiektów.
- Prace: wyłączyć seniorów, młodzież, kwalifikacje, turnieje i automatyczne powołania związane z wyłączonymi rozgrywkami. Rozstrzygnąć reprezentacyjne mecze towarzyskie według zatwierdzonego zakresu.
- Wynik: brak aktywnych rozgrywek i powołań reprezentacyjnych w eksperymencie.
- Odbiór: brak wyjazdów, meczów i blokujących oczekiwań na reprezentację przez pełny cykl sezonu. Narodowość graczy pozostaje zachowana.

### D08 — Otoczenie sportowe i ekonomiczne
- Zależność: D01, D05–D07.
- Aktualizacja 30 XI: zatwierdzone 5 zmian/12 rezerwowych/3 okna, przerwa meczu bez zużycia okna; brak limitu narodowości. Zatwierdzona pula TV 2 917 700 000 GBP, część równa 106 405 000 GBP na klub w 12 miesięcznych ratach oraz premia za miejsce jednorazowo po zakończeniu ligi. Czyste modele i harmonogram należności sprawdzone poza FM; adaptery, natywne przelewy/pokwitowania i testy w grze nadal wymagane. Szczegóły w `DATABASE_WORKBENCH_PROGRESS_20261130.md`.
- Prace: ustawić zatwierdzone okna/rejestrację, zasady dyscypliny, nagrody i TV. Sprawdzić kontrakty, juniorów, kadry rezerw, rozwój, finanse i klubów poza ligą. Wyeliminować oczekiwane dochody z nieistniejących rozgrywek.
- Wynik: grywalny model, w którym przepisy odpowiadają realnemu działaniu.
- Odbiór: kluby nie są blokowane przez nieosiągalne kryteria powołań/pozwoleń; nie ma podwójnych nagród ani automatycznej kwalifikacji UEFA. Warunki finansowe wymagają jawnej decyzji, nie dowolnych wartości.

### D09 — Profil bazy, zapisu i launchera
- Zależność: D04, następnie uzupełniany wraz z D05–D08.
- Prace: rozpoznać SUPERLEAGUE osobno od CLASSIC i UEFA EXT. Zaproponować wybór trybu w launcherze, zachowując znaczenie starego INI. Ustalić wymagane dane dodatkowe zapisu na podstawie rzeczywistych braków natywnej serializacji.
- Wynik: zgodny start i czytelna odmowa błędnej kombinacji bazy/zapisu/modułu.
- Odbiór: stare CLASSIC/EXT nie zmieniają działania, superliga nie ładuje przez przypadek kontrolera UEFA. Nie zakładać, że zapis musi używać .uefa.

### D10 — Pierwszy pełny sezon i dwa przejścia
- Zależność: D06–D09.
- Prace: sprawdzić pierwszy sezon, zapis w świeżym procesie, zamknięcie sezonu, kolejny terminarz i dojście do trzeciego sezonu. Po ustabilizowaniu używać większych odcinków urlopu, zamiast zapisu przy każdej rundzie.
- Wynik: raport wszystkich dozwolonych i nieoczekiwanych aktywności oraz krótka lista pozostałych błędów.
- Odbiór: tylko superligi pozostają aktywne po resetach, wszystkie mecze się odbywają, mistrzowie/historia/finanse zachowane, brak powrotu starych rozgrywek.

### D11 — Równoległe ligi, losowanie obsady, własny puchar i wydajność
- Zależność: D10 i decyzje z D01.
- Prace: po zatwierdzeniu liczby lig dodać równoległe ligi tego samego poziomu, bez awansów i spadków. Najpierw stała obsada i osobne tabele/historie, następnie ewentualne losowanie wspólnej puli zgodnie z osobno zatwierdzoną częstotliwością. Losowanie utrwalać raz na sezon, bez powtórzenia po wczytaniu i bez zmiany dawnych obsad.
- Osobny późniejszy podetap: własny puchar według zatwierdzonych miejsc w zakończonych tabelach; jawne powiązanie sezonu, brak dublowania uczestnika, zatwierdzony format i terminy. Nie reaktywować UEFA ani turniejów reprezentacji.
- Zmierzyć czas symulacji i pamięć na porównywalnym scenariuszu oraz sporządzić instrukcję.
- Wynik: eksperymentalna paczka superlig do właściwej rozgrywki.
- Odbiór: brak przesunięć między ligami zależnych od wyniku, właściwe i rozłączne obsady, zachowane stare tabele/historie, trwały wynik ewentualnego losowania i prawidłowi uczestnicy własnego pucharu. Wynik pilota jednej ligi nie jest dowodem poprawności układu kilku lig.

## E. Kolejność, zależności i udział użytkownika

Rekomendowane dostawy, bez rozpoczynania wszystkiego jednocześnie:

1. A01–A03: wskazane podstawy, mapa i instrukcja. Pierwszy konkretny rezultat bez tworzenia nowej bazy.
2. A04–A06 + B04: pomiar, indeks, tożsamości i wygodne wyszukiwanie UID.
3. B01–B03 + B05: rzeczywista kolejka transferów; użytkownik może już podawać UID.
4. A07–A09 + B06–B08: bezpieczny wykonawca i pierwszy import na dwóch bazach.
5. B09: sprawdzenie powtarzalnej aktualizacji; C01–C04 można przygotować podczas oczekiwania na testy pilota.
6. C05–C08: pierwszy konwerter i test obcej bazy.
7. D01–D03: specyfikacja i wykonalność mogą powstawać podczas oczekiwania na SI/FM, ale nie blokują dostaw transferowych.
8. D04–D11: osobny eksperyment, stopniowe wyłączanie kategorii i testy sezonów.

Transfery i superliga nie wymagają zakończenia całego konwertera. Wspólną zależnością jest bezpieczny warsztat. Równoległość dotyczy niezależnych analiz/pobrań i przygotowania dokumentów; jeden zapis do jednej bazy i jedna uzgodniona próba live w danym FM.

Użytkownik: wybiera zakresy/reguły wpływające na rozgrywkę, rozstrzyga niejednoznaczne tożsamości, podaje brakujące UID i wykonuje wyraźnie opisane testy SI/FM. Agent: przygotowuje dane, mapowania klubów, kod, propozycje decyzji, kontrole i raporty. Nie przerzucamy ręcznego zbierania transferów na użytkownika.

Nie pytamy teraz o wszystkie przyszłe decyzje. Pytanie pojawia się przy gotowej propozycji i przed zależnym zapisem. Znana decyzja tylko-superligi nie wymaga ponownego zatwierdzenia. Koszty czasowe oszacujemy po A04 i D03; największą niewiadomą jest wyłączenie wszystkich rozgrywek, nie samo przeniesienie klubów.

Zasady stałe: brak kasowania plików/folderów, nowe kopie źródeł, jawne działania na rekordach, dwie gałęzie wspólnych aktualizacji, sporne tożsamości do decyzji, brak niezamówionych zmian płac/CA/PA/reputacji, niezmienione znaczenie INI i oddzielne testy Native/SI/FM/sezon. Każda dostawa aktualizuje mapę silnika w zakresie nowych dowodów, dokumentację i checkpoint; sama praca organizacyjna nie tworzy nowych faktów o silniku.


## TODO UCL-QA01 - weryfikacja rzeczywistych nagrod Ligi Mistrzow

Zlecenie uzytkownika 30 listopada 2026. Status: DO SPRAWDZENIA PO WZNOWIENIU;bez rozpoczynania testu teraz.

- Porownac faktycznie wyplacone premie LM z zatwierdzona polityka2026/27:kwalifikacje/udzial,wyniki,faza ligowa i kolejne rundy;TV/value pillar sprawdzic osobno.
- Potwierdzic przyrost finansow klubu i kategorie dochodu,nie tylko log wywolania lub zapisana naleznosc. Sprawdzic jednostki GBP/EUR i jednokrotne przeliczenie.
- Wykluczyc brakujace oraz podwojne wyplaty miedzy natywnymi XML a modulem;sprawdzic zapis/wczytanie i kolejny sezon.
- Wynik:oczekiwana kwota versus rzeczywista wyplata z konkretnym klubem,sezonem,zdarzeniem i dowodem. Obecny komunikat o zakonczeniu sezonu/zatwierdzeniu .uefa nie dowodzi poprawnosci wszystkich nagrod.

Nie zmieniac teraz stawek,bazy ani trwajacej kariery. Ciagly cel pozostaje wstrzymany.


## TEAM01 shared source model and guarded superleague preparation - 1 December 2026

Evidence: `FM08-Database-Workbench/runs/TEAM_SHARED_SOURCE_MODEL_DELIVERY_20261201.json`. Current source reports are `runs/team-shared-model-20261201-b/{CLASSIC,EXT}-teams/RESULT.json` (schema2); current complete list reports are matching `{CLASSIC,EXT}-lists/RESULT.json`. Older source reports are preserved history, but updated producer/schema guards refuse them. Regenerate from the unchanged, verified overview; never rewrite pins to make old evidence appear current.

`team_identity.py` now carries a separate SourceStructure on every supported TEAM: exact recorded first UID/index,position,FIRST_TEAM/NON_FIRST_TEAM and signed serialized native-type field. All24290TEAMs per own source are accounted for:23586first,704nonfirst;582CLUB lists remain empty. Top-level runtime fields and UEFA eligibility remain unknown,not silently populated from source facts. Source relation and observed runtime world remain distinct. Complete sporting tables still retain canonical rows without parent replacement. No new native function/address or runtime fact is asserted;existing source serializer mapC7D4A0/C6F330/C6F8C0 and pinned EXE157f484b remain the evidence baseline.

The async UID preview displays these source facts alongside contract owner and playing roster. Real Kevin1616002232 display passed without assigning a UID or approving a transfer. Process cache stores immutable serialized results,maximum two entries of32MiB each,under a lock. Every lookup still checks actual source inventories,overview/native report and parser pins before cache use. Caller mutation cannot poison it. Actual cold source reads5.3868/5.7436s;warm authenticated model loads0.9313/0.9339s;this is a tool lookup measurement,not FM simulation speed. Eight real forged-report/cache refusals cover wrong first,forged runtime eligibility,missing rows,wrong source,old schema,old producer,and changed source/native report even with a warm cache.

`source_team_gate.py` is the shared source-only candidate check. It keeps requested order and all requested identities,reports nonfirst/nonzero/unknown cases separately,and never substitutes a parent or labels runtime eligibility approved. New `superleague_pilot.py` drafts require `--teams <current-schema2-report>`;`superleague_native.prepare` independently restores and compares that gate before preparing buffers. The approved20club list is unchanged and passes in BOTH own sources. Actual secondary/missing UIDs and old unguarded draft refuse. All three prepared native buffers exactly match the previously independently checked technical superleague copy;no new database copy was written for this delivery. Historical proposal/identity review alone is still not native-write admission.

Validation:43targeted tests,hidden async GUI,eight model/cache refusals,five actual pilot-gate refusals,and266346independent .NET complete list/suffix checks EACH. Protected CLASSIC41/EXT40files,eight original legacy-code files,and16existing target inputs plus matrix remain exact. No FM/process/memory/save/launcher access,no accepted-source edits,no deletion,release or merge. Catalogue61components. Full continuous goal ACTIVE and incomplete.

Still pending:remaining source-target/transfer/EXT/retention consumers,TEAM serialization kinds outside the supported source set,source-to-initial-runtime/retention correspondence,global PERSON/chronology coverage,C06 actual SI confirmation/post-SI/final package,and D05 exclusively-superleague init/reset/load/activity. This delivery does not claim general runtime eligibility or a playable superleague.


## TEAM01 converter source-gate integration - 1 December 2026

Current scoped evidence:`FM08-Database-Workbench/runs/CONVERTER_TEAM_SOURCE_GATE_DELIVERY_20261201.json`;operator contract and limits:`TEAM_SOURCE_CONSUMERS_20261201.md`. season_inputs now requires the same-source schema2 TEAM model and records seven named/hash-bound input roles in candidate report schema2. Full canonical domestic tables retain NON_FIRST_TEAM identities and positions;source-only titleholder/108technical-slot qualification is separate. source_era_seed independently rebuilds the compiler inputs/outputs;C06 checked_seed restores its matching source gate before finalization. No new engine address/runtime fact is claimed;source serializers and source-vs-runtime distinction remain as mapped in prior TEAM01 evidence.

Both own source candidates preserve source facts and359retention candidates. Four seeds(native2006/2007 xCLASSIC/EXT) preserve108clubs/396fixtures/8256native bytes.84targeted tests and four independent existing-controller checks(each245/15negative) PASS;three actual candidate andsix C06 forgery/refusal checks PASS. Separate EXT technical slots bind its own original source,never rewrite frozen CLASSIC bindings. Source41/40,eightlegacy files,16oldtarget inputs+matrix unchanged;no FM/DB/launcher access. Transfer destinations and initial-runtime/other-kind/retention gates remain open. Changed producers require a fresh guarded C06 consumer/review;old pending proof is historical,not re-admitted. Full goal ACTIVE.


## TEAM01 common mixed destination source gate - 1 December 2026

Actual delivery:`FM08-Database-Workbench/runs/TRANSFER_TEAM_SOURCE_GATE_DELIVERY_20261201.json`;details/operator contract:`TEAM_SOURCE_CONSUMERS_20261201.md`. transfer_team_gate.py binds ordered owner/borrower/manager destinations to both exact own source models. batch_plan/check/execute require and restore evidence;native MixedBatch independently validates complete typed CLIENT FAMILY and chained SERVER FAMILY suffix/order/known TEAM references before enforcing source slot-zero/type0 for new targets. Existing source serialization map is reused;no new engine address or live runtime claim. Nonfirst/unknown cases require review,never parent replacement.

Actual pair22actions/13ops EACH passes independent338421PLAYER readback;four resulting DATs are byte-identical to prior checked fixture.27actual-final-writer checks,134targeted tests andsix direct pre-output refusalsPASS. Dispatcher2MiB/operation32MiB mismatch corrected to existing bounded32MiB;common mixed plan parsed once. Bounded immutable frame cache revalidates source/model/code first;cold13.4038s/warm1.4818s is source-binding-only. Full paired regression278.982s,not game simulation/production throughput. Accepted41/40sources,8legacyfiles,16targetinputs+matrix exact;no FM/launcher/save access. Preserved standalone legacy/probe paths are not newly admitted;otherTEAM/initialruntime/retention,C06actualSI/finalpackage,D05activity remain. Full goal ACTIVE.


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


## C06 checkpoint 1 December - private package prepared,FM pending

Single package1206files and new exact46file DB copy;actual controller config/catalog12checks plus65runtime checks/5refusals PASS. Existing native Dane data preference is checked unchanged,not redirected;ownINI is machine-local. See DATABASE_CONVERTER_PRIVATE_PACKAGE_20261201.md and runs/CONVERSION_PRIVATE_PACKAGE_DELIVERY_20261201.json. Source era/originalSERVER and finalworld remain separate;production matrix untouched. C07 own-source FM acceptance remains before foreign-source classes and production admission. No automatic FM launch or interference with current career.


## B04 current-reader regression checkpoint - 1 December

Fresh derived writer4bf3e7f5 passes22actions/13operations in BOTH source-bound technical copies with full338421player readback each;all4DAT bytes equal prior proof. Manager/NAME reports regenerated after producer-pin refusal,not rewritten. Invalid player-only lookup index now gets an explicit relation-index instruction;17tests and actual current valid-plan recheck pass. Evidence runs/CURRENT_NAME_READER_WRITER_REGRESSION_DELIVERY_20261201.json. Legacy native sources unchanged;SI/newcareer,globalPERSON/same-person and other TEAM runtime consumers remain open.


## A07/B03/B06 current compound checkpoint - 1 December

New explicit loan-return-transfer-loan closes baseline-return+owner+new-loan gap. Actual BOTH-source24actions/14ops,338421PLAYER independent checks each,13destination refs;51tests and8direct native refusals PASS. Source row update indices rebased after returns;no PERSON creation or default terms. Source events and all3explicit date mappings retained. Snapshot transform,not future scheduling. Evidence runs/RETURN_TRANSFER_RELOAN_DELIVERY_20261201.json. Stage correction:prior B04 writer checkpoint belongs A07/B06/B08;B04 remains the existing editor/lookup GUI. General same-PERSON/free contracts/source completeness/SI/FM and D05 remain open;goal not complete.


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


## User-reported missing seasons: native deferral reset - 1 December 2026

Screenshots at4June2011 confirm UCL best-player/golden-boot history ends2008/09;
2009/10missing. Passive17168capture12awards shows fourCL2010periods16Sep2010..25May2011.
Allcupstage counts13/13,11/11,13/13 andE4complete;missing-stage hypothesis not supported.
Native7870D0/783820 waits for exact date AND completed cup;on failure7874AD executes
push1,LEA ECX[ESI+1C],CALL F4AD50. Our old daily repair undoes native postponement.
Actualownerlog13:30:13Z four2011/145->144 lines confirms26May->25May reset. Oldcore
bug reproduced against copied10byte native edge;corrected separate core preserves
forward date.56new+31oldcore+25actualhook checks PASS outsideFM. Full separateDLL
f797bd1b94937973c746aead2025a0d34e9867ef7a57cced6dd7f99aaba9cdb2 compiled,
83stage/1150scope/2115finance plus managedpolicy/money/save barriers PASS. No active
package/EXE/save/DB change,no newlauncher opened. Actualwinners and3-5appearance scope
NOT yet validated;2009/10NOT reconstructed. GlobalEuropeanGoldenBoot150967 ends5June,
so4June alone cannot prove its current edition skipped. See UEFA_PLAYER_AWARD_DEFERRAL_20261201.md
and FM08-Database-Workbench/runs/ucl-awards-deferral-20261201-a/DELIVERY.json.
User ended session after checks;pause continuous goal,no automatic FM test/resume.
Next separatepackage+oldcompanioncompatibility,earlierpre-finalcheckpoint native-award
test,stats/history investigation. CurrentJune4is already past missed deadline.


## D05 two original bootstrap paths — 1 December 2026

New-career edge0046DDF1 passes ECX01B1FAB0,arg1=0,arg2=1; archive edgeDA19B4 passes manager-this,arg1=1,second LOW BYTE version>=100 (upper bytes preserved,meaning unknown). Exact native DA17DD gate registers for the new path and skips the load path.112 owned x86 checks,12 Python tests and9 direct compiled raw-input refusals PASS. The actual DA12F0 body/allocator/resolver and FM are not executed. This narrows the old flag-unknown statement only for these two checked direct callers; it does not establish a complete lifecycle adapter or group map. Source41/40,legacy8,runtime16+matrix,userSI45 exact. See SUPERLEAGUE_BOOTSTRAP_ABI_20261201.md and runs/SUPERLEAGUE_BOOTSTRAP_ABI_DELIVERY_20261201.json. Goal ACTIVE; global suppression/map/host/5-12-3/TV-save acceptance remain pending. Initial /WX comparison failure retained and corrected without weakening warnings.


## D05 registration owner — 1 December 2026

New native owner copies a validated pointer map,binds world digest/monotonic generation,and retires old maps only after leased host callbacks finish. Unknown/stale acquisitions,foreign/duplicate/malformed releases,and counter/capacity overflow refuse. Nonblocking DRAINING requires the future native adapter to stop world destruction;the core does not install that adapter. Final -d24,236 assertions:8stressworkers/8000callbacks plus1separate heldworker/callback.2Python output guards PASS. Existing registration filter/protected41/40,8legacy,16roles+matrix,userSI45 exact. OFF/unrelatedkeys remain native. No FM/game/career access under tooling delivery. See SUPERLEAGUE_REGISTRATION_OWNER_20261201.md and runs/SUPERLEAGUE_REGISTRATION_OWNER_DELIVERY_20261201.json. Global creation/reset/load/seeding/callup suppression,hold transport,live map/host admission and actual5-12-3/TV-save acceptance remain pending;fullgoal ACTIVE.


## D05 captured map/owner bridge — 1 December2026

Full61group captured numeric values pass owned x86 owner integration for ALL51hypothetical country hosts:7,621 assertions/153 OWN callbacks;captured pointers never dereferenced. Owner generation1 deliberately distinct from observed FM epoch2.7Python tests and12direct compiled malformed-payload refusals PASS. TESTONLY fixture,not FM payload/host approval. Protected41/40,8legacy,16roles+matrix,userSI45 exact. See SUPERLEAGUE_MAP_OWNER_BRIDGE_20261201.md and runs/SUPERLEAGUE_MAP_OWNER_BRIDGE_DELIVERY_20261201.json. Native lifecycle/hold adapter and global suppression remain pending;full tooling goal ACTIVE.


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


## Original plan traceability - 1 December2026

STAGES.json now includes ALL37 original A01-D10 plan cards and exact per-section requirements/hashes. Nine missing tracking cards restored as PLANNED_ACCEPTANCE_NOT_YET_PROVEN:A09,B02,B07,B09,C07,C08,D06,D07,D10. This repairs tracking coverage,not their implementation. No neighboring partial delivery or absent status can imply acceptance. Actual converted-source FM trials,production cadence and global suppression remain separate open work. Evidence:runs/plan-scope-traceability-20261201-a/RESULT.json. Full goal remains ACTIVE and incomplete.


## B02 durable raw transport and actual SDK restart - 1 December2026

New tm_transport.py records each attempt before invoking the injected backend,then retains raw/partial bytes,HTTP status,errors,source time and receipts before normalized data reaches the SDK. Append-only receipt hash commit markers separate complete records from interrupted attempts;interrupted attempts still consume the request budget. One OS-released cycle lock prevents concurrent writers. Identical concurrent requests share one response. SDK/source/cycle/limits are pinned in the immutable namespace;different cycles require different folders. Raw/body corruption refuses reuse.403/429/WAF stop future attempts,including restart after interruption between receipt and block-file write. Cache hits remain available. Transport close cancels/drains attempts and records cancellations before releasing the cycle lease.

Defaults:100attempts per cycle,3attempts per request,0.5second start spacing,20second request timeout,1second exponential retry backoff,8MiB retained body cap,3concurrent calls.21transport tests plus6SDK/source tests PASS,including HTTP retry/body retention,timeout,cancellation,partial cap,compression,writer crash release,namespace/corruption refusal and fresh cache use. Production decoded-memory bounds and live backend admission remain pending;this version only accepts explicit offline backends.

Actual installed transfermarkt-api5.0.0 club_players(9510,season_id=2026) consumed36of the authenticated old responses,including32transfer histories. A separate new Python process repeated the SDK call with a cache-only backend:36hits,0upstream attempts and byte-identical normalized output. Socket connect and default HTTP transport construction were blocked during both calls. Source fetch time remains9November2026;synthetic JSON replay headers are explicitly labeled because original headers were not retained. No claim of current roster freshness or broad live coverage.

Evidence:runs/TM_RAW_TRANSPORT_DELIVERY_20261201.json;final SDK proof runs/tm-raw-transport-20261201-b/sdk-replay/RESULT.json. Earlier -a/source versions are preserved. Protected41/40 source files,8legacy sources,16runtime roles+matrix and45user-SI files reverified unchanged. No FM access,network calls or database writes. Catalogue84. B02 stays partial:manual multi-club collector/coverage and UID-review integration remain next. Real collection/import stays OFF until the user's post-winter decision. Full original tooling goal remains ACTIVE and incomplete.


## B02 manual offline batch collector - 1 December2026

New tm_collect.py consumes an explicit schema1 RETAINED_OFFLINE plan with cycle,actual retained source_snapshot_date and named source-ID jobs. Supported SDK methods:competition_clubs,club_players andplayer_transfers. Repeated jobs,unsafe Windows device names,unsupported/live modes,foreign output/cache and source dates claiming newer freshness are refused. No name-to-FM-UID guessing,monthly scheduling or automatic import. Each job persists normalized observations with source time/output hash,request/cache cost and the underlying response references,including shared cached dependencies. VALID_EMPTY,MISSING_FIXTURE,NOT_FOUND,provider block,SDK failure and fatal/not-run remain distinct. An optional404dependency marks a source gap even when reused from another job. Fatal identity mismatch stops later jobs. None of these statuses authorizes a PLAYER release.

Ten collector tests PASS,including two independent roster outputs,source-age/cache attribution,partial coverage,HTTP404/block and plan/output refusals. Actual pinned SDK batch produced20league clubs,32squad players andtwo player histories with4/14movements from the old9November sample.45retained backend reads+4cachehits in the first process;49cachehits/0backend reads in a separate new process,with identical normalized outputs/source times. A separate actual missing-fixture batch retained one successful job and one explicit missing job,produced no empty replacement/releases and exited2;complete batches exited0. The socket/default-network transport guards remained enabled. This is observation/job coverage,not independent proof of all real source entities/contracts.

Evidence:runs/TM_BATCH_COLLECTOR_DELIVERY_20261201.json and final runs/tm-collector-20261201-b/RESULT.json. Earlier-a/code versions retained. Protected41/40source files,8legacy sources,16runtime roles+matrix and45user-SI files reverified unchanged. Catalogue85. Current next step is an independently authenticated observation consumer before movement/UID planning. Live backend,production decode memory bounds and actual post-winter cycle remain pending. The full A01-D10 goal remains ACTIVE and incomplete;current FM was not accessed.
