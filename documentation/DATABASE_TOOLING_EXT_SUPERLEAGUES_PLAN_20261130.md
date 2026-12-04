# Plan narzędzi baz, konwertera EXT i superlig — 30 listopada 2026

Status: szczegółowy projekt na podstawie odczytu istniejącego kodu i dokumentacji. Nie wykonano importu, konwersji ani zmian w silniku. Nie wznowiono wstrzymanego celu 3D. Plan nie jest deklaracją gotowości nowych narzędzi.

## 1. Zakres i kolejność

Trzy powiązane zadania: uporządkowanie istniejącego warsztatu wraz z aktualizacjami transferów, wewnętrzny konwerter wspieranych baz FM08 do EXT i eksperymentalny profil superlig. Najpierw wspólny indeks i bezpieczny wykonawca zmian, potem transfery/edytor i konwerter. Superligi korzystają z tych podstaw, ale wymagają własnego rozpoznania silnika.

Decyzja użytkownika z 30 listopada: w eksperymencie mają działać TYLKO superligi, bez UEFA i rozgrywek reprezentacji. Krajowe ligi, puchary i superpuchary również mają być nieaktywne. Rezerwy, juniorzy, rozgrywki regionalne i pozostałe rozgrywki kontynentalne/światowe wymagają uwzględnienia w kontroli, aby nie pozostawić bocznych harmonogramów. Towarzyskie oraz wewnętrzne mecze treningowe pozostają osobną decyzją przed testem całkowitego wyłączenia.

Nie kasujemy ani nie przenosimy plików. Porządkowanie oznacza katalog, wskazanie kanonicznych narzędzi i oznaczenie historycznych jako niezalecanych do nowych importów. Dotychczasowe zatwierdzone bazy i dowody pozostają. Wspólne dane nadal trafiają do nowych kopii obu własnych źródeł CLASSIC i EXT. Konwersja obcej CLASSIC do nowej EXT będzie osobną jawną operacją, po przyjęciu jej testów.

## 2. Mapa istniejących elementów — odczyt w tej sesji

| Element | Lokalizacja | Faktyczny zakres i luka |
|---|---|---|
| Szybkie zmiany po UID | FM08-Database-Tools/operations/quick/01_emerytura.py … 07_klub_menedzera.py | Operacje zbiorcze istnieją; własna nowa kopia, raport i natywny odczyt. Nie stanowią jednego wykonawcy wielotypowego planu. |
| Wspólny wykonawca | operations/quick/quick_db.py i QuickNative.cs | Walidacja CSV, UID, cache kompilacji i odczyt. Kod ma także schemat reputation; status wsparcia dokumentować oddzielnie od siedmiu publicznych komend. |
| Edytor/podgląd | FM08-Database-Tools/FM08_Database_Editor.cs | WinForms, siatka zawodników, wyszukiwanie, filtr klubu, pola UID/CA/PA/reputacji/imion. Brakuje potwierdzonego wspólnego procesu decyzji transferowych. |
| Blokada nowych dubli | scratch/player_identity_guard.py, prepare_missing_squads.py | Kandydat blokuje CREATE, nie daje zgody na automatyczne łączenie. Nie wszystkie starsze ścieżki zapisujące korzystają z tej bramki. |
| Eksport relacji | operations/ExportReadOnlyClubRosters.cs, InspectNativeClubChains.cs, scratch/ExportNativeClubSnapshot.cs, ExportNativeClubSelection.cs | Istnieją punkty do budowy jednego indeksu. Nie traktować ich różnych eksportów jako zamiennych schematów. |
| Historyczny importer | scratch/ApplyVerifiedNativeSquads.cs, IMPORTER_AKTUALNY_SCHEMAT_I_ZASADY.md | Wiele trybów krajowych i dawnych założeń. Nie uruchamiać domyślnego trybu jako uniwersalnego importu. |
| Transfermarkt | docs/TRANSFERMARKT_CAPABILITIES.md, tools/probe_transfermarkt_capabilities.py | Potwierdzone małe próbki kadr i historii; nie dowód kompletności wszystkich transferów. |
| Różnice transferów | FmLauncher/data/research/TRANSFER_DELTA_UPDATES_20261119/transfer_delta.py, REPORT.md | Prototyp odczytu zdarzeń i rewizji, bez wykonawcy zmian FM. |
| Przygotowanie EXT | documentation/13_RESEARCH_BACKLOG.md, FUTURE_CONVERTER_SCOPE_20261127.json | Wewnętrzny konwerter zapisano jako zakres, ale nie jest zaimplementowany. Istnieją osobne sprawdzone etapy przygotowania UEFA. |
| Liga i sezon | documentation/03_COMPETITIONS_AND_SEASONS.md, ENGINE_MAP.md | Mapa przypisań i krajowych ograniczeń, dowody prototypu polskiego III poziomu oraz ograniczenia aktywacji Tajlandii. Nie ma potwierdzonego uniwersalnego przełącznika wszystkich rozgrywek. |

To mapa startowa, nie ukończony audyt wszystkich plików. Pierwszy etap ma ustalić aktualne wersje źródeł, wykonawców, testów oraz odsyłacze do dowodów dla każdego obsługiwanego działania.

## 3. Wspólny warsztat baz

### A. Katalog i reguły korzystania

Utworzyć wersjonowany katalog narzędzi w istniejącym FM08-Database-Tools, z czytelną mapą Markdown i rejestrem JSON. Dla każdej operacji zapisać: cel, kanoniczny plik, schemat wejścia, obsługiwane formaty, skutki uboczne, wymagane źródła, kompilację/cache, testy, status Native/SI/FM/sezon oraz zamiennik historycznego narzędzia.

Statusy: wspierane, eksperymentalne, tylko odczyt, historyczne. Przed dopuszczeniem komendy sprawdzić również wywoływane helpery i buildy pod kątem operacji usuwania plików. Nie wykonywać starego skryptu tylko dlatego, że jego nazwa pasuje do zadania.

Docelowa krótka instrukcja dla agenta:

1. Odczytaj checkpoint i konkretną zatwierdzoną podstawę z manifestem. Bez automatycznego wyboru największego numeru.
2. Znajdź operację w katalogu; użyj istniejącego wykonawcy. Nowy adapter dopiero przy wykazanej luce.
3. Załaduj aktualny indeks źródła, przygotuj plan i odczytaj stan PRZED.
4. Każdą niejednoznaczną tożsamość lub konflikt przekaż osobno do decyzji. Zatwierdzone mapowanie wykorzystuj ponownie.
5. Zapisuj wyłącznie nową kopię. Wspólne zmiany wykonuj jako jedną listę na dwóch własnych źródłach.
6. Sprawdź zapis niezależnym odczytem, zgodność wspólnych pól i niezmienność źródeł.
7. Oddziel wyniki techniczne od SI, nowej kariery i zmiany sezonu; zaktualizuj mapę i checkpoint.

Na tym etapie te zasady są projektem usystematyzowania; nie zastępują obowiązujących nowszych decyzji w AGENTS.md.

### B. Indeks i wydajność

Jeden indeks osób, klubów, kontraktów, wypożyczeń i rozgrywek na konkretny hash źródła. Lokalny SQLite jest proponowanym magazynem wyszukiwania i mapowań; natywne pliki FM pozostają źródłem prawdy. Przy zmienionym źródle indeks musi być odświeżony. UID i indeks rekordu to różne pojęcia; indeksy rozwiązywać ponownie dla każdej bazy i po zapisie SI.

Zmierz osobno czas: odczytu, indeksacji, sieci, rozstrzygania, zapisu, kompresji i kontroli. Cel konstrukcyjny: jedno wczytanie i jeden zapis każdej gałęzi dla całej paczki, zamiast kopii i kompilacji na każdy zawodnik. Cache binariów po hashach kodu i helperów już istnieje — rozszerzyć jego użycie. Buforowanie nie może pomijać porównania rzeczywistego stanu przed zapisem. Nie obiecywać konkretnego przyspieszenia przed pomiarem.

Równoleglić niezależne odczyty/pobieranie w ograniczonej liczbie zadań. Zapisy do jednej bazy wykonywać sekwencyjnie. Przy awarii wynik pozostaje oznaczony jako niegotowy, a katalog i logi zachowane. Zatwierdzić parę dopiero po kontroli obu wariantów; nie przedstawiać częściowego sukcesu jako gotowej pary.

### C. Rejestr tożsamości i bramka dubli

Trwałe mapowanie: typ encji, źródło, Transfermarkt ID, linia pochodzenia bazy, UID FM, dowód i decyzja. UID ma kontekst bazy — numer z obcej bazy nie oznacza automatycznie tej samej osoby. Starsze zatwierdzone emerytury dubli importować jako zakazane cele aktualizacji, aby nie reaktywować odrzuconego profilu.

Nazwy, aliasy i daty służą do podpowiedzi, nie do automatycznego połączenia. Pokazywać prawdziwą datę i datę FM08 oddzielnie. Kontrola CREATE obejmuje cały świat źródłowy, obie gałęzie, rejestr mapowań i nowo dodane rekordy bieżącej paczki. Brak dopasowania nie uruchamia CREATE. Istniejące niejednoznaczności blokują tylko zależne zmiany; pozostałe można przygotować do osobnej zatwierdzonej paczki.

### D. Jeden plan zmian

Każdy wpis zawiera action_id, event_id/revision, typ operacji, UID, oczekiwany właściciel i klub gry, wartość przed/po, źródło, datę zdarzenia, datę FM, status decyzji i zależności. Plan wiąże się z hashami obu podstaw i wersją wykonawcy. Ponowne wykonanie tego samego planu nie może podwajać zmian ani odtwarzać starych umów. Zmieniony rekord źródła wymaga ponownej oceny, nie cichego nadpisania.

Ważna luka odczytana w quick/README: transfer właściciela usuwa dawne relacje wypożyczenia i przyszłego transferu tej osoby, a nowy kontrakt wolnego gracza ma domyślne warunki. Zbiorczy aktualizator musi pokazywać te skutki i jawnie podawać wymagane daty/warunki. Nie wolno traktować tych domyślnych zachowań jako zatwierdzonej polityki nowych transferów.

## 4. Aktualizacje transferowe i edytor

### Pobieranie

Wykorzystać przypiętą wersję lokalnego SDK transfermarkt-api i istniejący parser różnic. Repozytorium udostępnia historie transferów graczy, kadry oraz kluby lig; publiczne demo jest testowe i limitowane. API źródłowe jest wewnętrzne i może się zmieniać. Nie opierać procesu na dostępności demonstracyjnego serwera.

Źródło zweryfikowane 30 listopada: https://github.com/felipeall/transfermarkt-api. Odczyt dokumentacji nie oznacza nowego udanego pobrania historii w tej sesji. Lokalne dowody prób HTTP są w TRANSFER_DELTA_UPDATES_20261119 i docs/TRANSFERMARKT_CAPABILITIES.md.

Proces raz na miesiąc lub dwa, uruchamiany ręcznie:

1. Zamrozić datę aktualizacji i zakres lig. Zachować surowe odpowiedzi, URL, datę pobrania, wersję parsera i hash.
2. Pobrać członkostwo klubów i kadry; sprawdzać historie zarówno obecnych, jak i wcześniej śledzonych zawodników, w tym odchodzących do ligi spoza zakresu.
3. Rozróżnić transfer, wolny transfer, wypożyczenie, powrót, zmianę danych i transfer przyszły. Zachować korekty zdarzeń jako rewizje.
4. Porównać zdarzenia i końcowy stan na datę paczki. Kilka ruchów jednej osoby może dać jeden końcowy zapis relacji, ale pełna sekwencja pozostaje w raporcie.
5. Brak gracza w odpowiedzi, błąd HTTP, pusta strona i odejście to różne stany. Nie wyciągać transferu wyłącznie z braku w kadrze.
6. Cache transportu zapisuje również ukryte wywołania historii wykonywane przez SDK. Ograniczyć tempo i ponowienia, wznawiać od ostatniego powodzenia. Nie pobierać ocen, wycen i biografii ponownie, jeśli wystarczą identyfikatory ruchu.

Dwie migawki kadr nie wykrywają wszystkich przyjść i odejść pomiędzy nimi. Dla nieznanych wcześniej graczy potrzebny będzie zweryfikowany wykaz ruchów klubowych albo jawny raport luki pokrycia. Zachowujemy pierwszeństwo 90minut dla polskich danych według wcześniejszych ustaleń.

### Współpraca z użytkownikiem

Ja przygotowuję wiersze: gracz, link/ID TM, data urodzenia, ruch z/do, data, rodzaj, sugerowany rekord FM, wymagane dane. Użytkownik wpisuje tylko UID przy niepowiązanych osobach lub poprawia wskazanie. UID klubu docelowego rozwiązujemy ze wspólnego rejestru klubów; nie pytamy ponownie przy każdej osobie.

Przykład wejścia użytkownika: `action_id;FM_UID`. Numer wiersza nie jest trwałym identyfikatorem decyzji. Dopasowanie przechodzi kontrolę istnienia osoby i zgodności tożsamości. Poprawna decyzja zapisuje relację na kolejne aktualizacje. Samo wskazanie UID nie zatwierdza automatycznie nieznanych warunków kontraktu.

### Aktualizacja istniejącego edytora

Rozszerzyć obecny podgląd WinForms, bez równoległego nowego edytora:

- widoczna nazwa/gałąź/hash bazy; szybkie wyszukiwanie po UID, nazwie, aliasie, klubie i TM ID;
- kopiowanie UID jednym przyciskiem, widoczny właściciel i klub wypożyczenia, kontrakt oraz daty w obu kalendarzach;
- zakładka Aktualizacja z filtrami Do decyzji / Gotowe / Konflikt / Odłożone, wklejaniem wielu UID i trwałym zapisem postępu;
- porównanie kandydatów obok siebie i kontrola profili wcześniej wycofanych jako duble;
- podgląd przed/po wraz ze skutkami dla wypożyczeń, umów i przyszłych transferów;
- eksport/import tej samej kolejki CSV/JSON, aby praca działała także bez GUI;
- GUI wywołuje wspólny walidator i wykonawcę, nie osobny zestaw reguł zapisu.

Pierwszy użyteczny etap: wyszukiwanie/kopiowanie UID i kolejka decyzji. Dopiero kolejny: zatwierdzony zapis paczki z GUI. Dodawanie nowych osób pozostaje oddzielną operacją.

### Brakujące operacje i odbiór

Dodać jawne release-contract, loan-return i obsługę przeniesienia właściciela w trakcie wypożyczenia. Zwolnienie nie jest emeryturą; powrót nie jest transferem właściciela. Historyczne i przyszłe ruchy oceniamy na datę paczki; mapowanie dat do FM08 ma jedną wersjonowaną regułę, bez podwójnego odejmowania 19 lat. Płace/CA/PA/reputacje nie są przeliczane przy samym transferze.

Pilot obejmuje zwykły transfer, wolnego gracza, wypożyczenie, powrót, kilka ruchów jednej osoby, ruch przyszły, korektę źródła, powtórne wykonanie oraz błędny UID. Kryteria: brak nieplanowanych nowych PERSON, brak kolizji, właściwy właściciel/kadra/kontrakt, zgodność obu gałęzi, niezmienne źródła. Następnie SI, nowa kariera i krótki test dat końca wypożyczeń/umów.

## 5. Wewnętrzny konwerter FM08 CLASSIC → EXT

### Obsługiwany produkt

Wejście: nowa wskazana wspierana baza FM08 8.0.2, nie zapis kariery. Wyjście: osobna baza EXT, jej manifest zgodności, dane startowe modułu, raport oraz komplet do testu. FM07 i inne wersje formatu stanowią osobny port, nie opcję tego konwertera. Narzędzie dla nas, bez publicznego interfejsu dla użytkowników.

### Przebieg

1. **inspect** — format, wymagane tabele, integralność referencji, liczebności, UID, języki, kraje, istniejące rozgrywki i pochodzenie. Nie zgadywać formatu na podstawie nazwy folderu.
2. **plan** — zastosować wersjonowany profil zgodny z konkretnym modułem UEFA. Odnaleźć odpowiedniki klubów/rozgrywek, wykryć kolizje i brakujące kluby; przedstawić wszystkie zmiany.
3. **resolve** — zapisać decyzje tożsamości i polityki pierwszego sezonu. Nie kopiować współczesnej obsady do historycznej bazy bez decyzji. Tryb zachowujący epokę wymaga jawnego planu uczestników; profil współczesny wymaga kompletu zatwierdzonych mapowań i danych wejściowych dla dat startu.
4. **apply** — jedna nowa kopia; istniejące sprawdzone zapisy COMP/nazw/języków/etykiet rund, Conference, wyłączenie aktywnego Intertoto z zachowaniem historii i dane utrzymania wymaganych klubów. Nie nadpisywać obcych składów, sponsorów ani lig krajowych.
5. **bind** — zbudować wszystkie wejścia modułu z UIDs tej bazy. Nie przenosić surowych indeksów z naszej bazy. Audytować także zaszyte UID w runtime; stały identyfikator Conference może wymagać rezerwacji lub parametryzacji, jeśli źródło ma kolizję.
6. **verify** — niezależny natywny odczyt, kontrola niezmienionych osób/finansów, planów startowych, zachowania klubów w małej bazie i zgodności z wersją modułu.
7. **SI/finalize** — zapis SI pozostaje osobnym etapem, dopóki nie udowodnimy jego zbędności. Po nim ponowny odczyt i dopiero wyliczenie finalnych hashów katalogu launchera. Sam suffix EXT nie wystarcza.
8. **FM acceptance** — nowa kariera, właściwe uczestnictwo, zapis/wczytanie, pełne eliminacje i zmiana sezonu. Dla obsługiwanych alternatywnych dat również symulacja wcześniejszych meczów.

### Jak ograniczyć kolejne analizy

Powtarzalna baza o znanym formacie i kompletnych mapowaniach przechodzi ten sam profil automatycznie. Nieznany format, zmieniona tożsamość, brak klubu lub kolizja dają konkretną listę wyjątków. Raz rozstrzygnięty przypadek zapisujemy, ale weryfikujemy go względem aktualnego źródła. Nie obiecujemy bezobsługowej konwersji dowolnej bazy.

Odbiór etapami: nasza zgodna CLASSIC jako regresja; następnie jedna obca baza o standardowych UID; potem obca baza z dodatkowymi UID. Determinizm sprawdzać po znaczeniu rekordów, nie koniecznie identycznych bajtach po zapisie SI. Ponowne wejście już skonwertowanej EXT musi być rozpoznane, nie dodawać kolejnej Konferencji. Po akceptacji można rozważyć produkcję pary z jednej CLASSIC, ale nie zmienia to obecnego procesu dwóch własnych podstaw.

## 6. Narzędzia rozgrywek i eksperyment superlig

### Co rozumiemy przez obsługę rozgrywek

Rozdzielić w katalogu trzy operacje: zmiana danych istniejącej ligi; nowa obsługiwana struktura sezonu; wyłączenie rozgrywek. Dodanie COMP nie tworzy automatycznie terminarza, dyscypliny, awansów ani obsługi następnego roku. Odznaczenie kraju jako grywalnego nie dowodzi, że jego mecze i reprezentacja nie są symulowane.

Dotychczasowy polski prototyp III poziomu potwierdził tworzenie grup, mecze, zapis i zmianę sezonu. Próba Tajlandii wykazała brak wymaganej natywnej funkcji dyscypliny — sam XML nie wystarczył. Przypadki Francji, Belgii, Holandii i Szwecji pokazują zależność od dolnych pul, rezerw, przydziałów Current/Previous/Alternate/Regional oraz krajowego kodu. Wnioski te wyznaczają zakres kontroli, nie gotowy uniwersalny edytor lig.

### Etap S0 — specyfikacja i mapa zależności

Przygotować manifest eksperymentu z jawną listą rozgrywek dozwolonych. Dla pozostałych wskazać: inicjalizację, terminarz, losowania, kwalifikacje, finanse, powołania, historię, UI i odtworzenie po zapisie. Odróżnić brak widoku od braku działania. Osobno wskazać kluby pozostające poza superligami i ich status bez ligi.

Decyzje przed pierwszą bazą: liczba poziomów i klubów, kryterium wyboru, awanse/spadki lub liga zamknięta, okna transferowe, rejestracja obcokrajowców, kalendarz, premie/TV oraz status meczów towarzyskich. Propozycja minimalnego pilota: jedna liga 20 klubów, mecz i rewanż, 38 kolejek, bez spadków; jest to propozycja, nie zatwierdzony format końcowy.

### Etap S1 — host rozgrywek

Porównać dwie konkretne drogi: wykorzystanie istniejącego sprawdzonego gospodarza ligi albo nowy moduł superligi wykorzystujący wspólne mechanizmy kalendarza i zapisu. Pierwsza może być szybsza, ale niesie krajowe przepisy, podatki, pozwolenia i zależności. Druga daje kontrolę, ale wymaga większego wdrożenia. Przemianowanie kraju lub przekazanie tożsamości dawnej ligi nie jest domyślnie zatwierdzone.

Zachować UID klubów, pochodzenie, stadiony, kadry i historię. Narodowość klubu, federacja rozgrywek i prawo rejestracji są oddzielnymi polami/decyzjami. Nie zmieniać narodowości wszystkich klubów jako skrótu. Pilot musi sprawdzić możliwość objęcia każdego uczestnika jako menedżer.

### Etap S2 — wyłączenie innych rozgrywek

Najpierw ustalić punkty bezpiecznego pominięcia tworzenia/planowania, następnie zastosować je wyłącznie do świata SUPERLEAGUE. Listy rozgrywek nie opróżniać przed poznaniem zależności wymagających niepustych pól. Nie wyłączać walidacji silnika, aby ukryć błąd.

Zakres kontroli: ligi i puchary krajowe wszystkich poziomów, superpuchary, UEFA i inne kontynenty, klubowe rozgrywki światowe, reprezentacje seniorskie/młodzieżowe i ich powołania, ligi rezerw/juniorów, regionalne turnieje i historyczne przyszłe mecze. Zachować archiwa. Jeśli native code nadal wymaga obiektu rozgrywek, zachować poprawny nieaktywny obiekt zamiast kasować rekord, o ile potwierdzi to test.

Sprawdzić również dni reprezentacyjne, selekcjonerów, obowiązkowe zgłoszenia, generator juniorów, kontrakty, sponsorów, nagrody, rozliczenia sezonu i automatyczne kwalifikacje. Brak reprezentacji może wpływać na klasyczne pozwolenia na pracę — eksperyment potrzebuje własnej decyzji o kwalifikowalności, bez niejawnego włączania odłożonej funkcji pozwoleń do normalnego wydania.

### Etap S3 — osobny profil i integracja

Eksperyment wymaga osobnego oznaczenia kompatybilności bazy i modułu. Nie traktować go jako zwykłego UEFA EXT. Proponowany tryb: CLASSIC / MODERN_UEFA / SUPERLEAGUE; sposób pokazania w launcherze do uzgodnienia. Zachować dotychczasową semantykę INI i wybór baz. Rozbieżność profilu zapisu/bazy/modułu ma dać zrozumiały błąd przed wczytaniem.

Superliga nie musi używać własnego .uefa. Sposób dodatkowego zapisu wybrać dopiero po ustaleniu, które dane przechowuje natywnie FM. Reuse mechanizmów trwałości nie oznacza kopiowania niepasującego świata UEFA.

### Etap S4 — kryteria odbioru

- Nowa kariera tworzy wyłącznie zaplanowany aktywny format; uczestnicy i kalendarz zgodne z manifestem.
- Raport całego dostępnego kalendarza/statystyk potwierdza brak rozegranych zakazanych rozgrywek, nie tylko brak ich w menu. Uwzględnić lazy loading i symulacje uproszczone.
- Cały sezon, zapis/wczytanie w nowym procesie oraz przejście co najmniej do trzeciego sezonu bez reaktywacji innych lig, pucharów i reprezentacji.
- Wszystkie kluby rozgrywają prawidłową liczbę spotkań; brak podwójnych uczestników i konfliktów terminarza.
- Rejestracja, transfery, dyscyplina, historia mistrzów, wypłaty i sponsorzy mają zrozumiałe zachowanie; bez podwójnych nagród.
- Porównanie czasu symulacji na tej samej konfiguracji sprzętu/zakresie, bez obietnicy, że samo wyłączenie ligi przyspieszy każdy etap.

## 7. Kolejność dostarczania i bramki decyzji

| Paczka | Wynik | Warunek przejścia |
|---|---|---|
| P1 | Katalog narzędzi, kanoniczne źródła i pomiar obecnego procesu | Każda używana operacja ma jawny zakres, skutki i dowód; brak niejawnych skryptów historycznych |
| P2 | Indeks tożsamości i kolejka UID w edytorze | Decyzje zachowane po ponownym otwarciu, wykrywanie kolizji i nieaktualnej podstawy |
| P3 | Jedna rzeczywista paczka transferów na obu bazach | Kontrola wszystkich typów ruchów i brak nowych dubli; ponowienie nie zmienia wyniku |
| P4 | Konwerter EXT v1 dla wspieranego źródła | Natywny odczyt, SI, katalog zgodności, nowa kariera i następny sezon |
| P5 | Analiza wykonalności profilu tylko-superligi | Lista punktów wyłączenia i nierozwiązanych zależności; wybór hosta i reguł |
| P6 | Eksperymentalna baza superligi i moduł | Liga działa, reszta nie symuluje, wielosezonowy test i zapis/wczytanie |

P5 można przygotowywać podczas oczekiwania na testy P3/P4, bez ingerowania w testowaną grę. Nie ma potrzeby czekać na kompletny nowy edytor, aby przeprowadzić pierwszy import: CSV i ten sam walidator są pełnoprawną ścieżką.

Najmniejszy zakres to P1/P2, średni P3/P4, największe ryzyko ma globalna dezaktywacja w P5/P6. Konkretne terminy wyznaczyć po pomiarze P1 i próbie wykonalności S1/S2. Obecny odczyt nie uzasadnia obietnicy wykonania całego programu w kilka godzin. Każda paczka kończy się użytecznym wynikiem i listą pozostałych problemów, zamiast szerokiego audytu bez dostawy.

## 8. Następny krok

Po zleceniu wdrożenia zacząć od P1 i minimalnej części P2: mapa, rejestr źródeł/tożsamości oraz szybkie wskazywanie UID. Równolegle przygotować format kolejki transferów na istniejących surowych odpowiedziach. Nie przeprowadzać jeszcze masowego pobierania ani importu. Decyzja zakresowa tylko-superligi jest już zatwierdzona; pozostałe reguły sportowe i polityka pierwszego sezonu obcych baz wymagają konkretnych propozycji przed wdrożeniem.


## Rozpiska wykonawcza

Plan rozbito na 37 etapow A01-A09, B01-B09, C01-C08 i D01-D11 w [DATABASE_WORK_PACKAGES_20261130.md](DATABASE_WORK_PACKAGES_20261130.md). Kazdy opisuje prace, wynik i warunek odbioru. To rozwiniecie planu, bez rozpoczecia importow.
