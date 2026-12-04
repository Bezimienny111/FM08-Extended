# Superligi: równoległe ligi i wybór konstrukcji

Stan 30 listopada 2026: zatwierdzony projekt sportowy, odczyt istniejących źródeł i oryginalnych XML. Nie jest to gotowa baza ani potwierdzona w FM dezaktywacja innych rozgrywek.

Nowe ustalenie wyłączania: sprawdzone statycznie D642A0 po braku specjalistycznego obiektu wywołuje konstruktor ogólny D805B0. Z kolei D68CB0 po pustym/nieudanym XML wywołuje natywne `_setup_comps`. Nie używać pustego XML ani zwracania NULL z `_create_comp` jako przełącznika wyłączenia. Grupy globalne i kontynentalne powstają niezależnie od wyboru kraju; ich obsada/seeding i rejestracja mają osobne ścieżki. `runs/SUPERLEAGUE_GROUP_SUPPRESSION_GATES_20261130.json` przypina 12 funkcji zamrożonego eksportu i odrzucone skróty. Nadal potrzebny jest spójny adapter tworzenia/wczytywania/resetu, nie zmiana narodowości klubów.

Rejestr TV ma już osobny, bezwskaźnikowy blok sezonu 4832 B i techniczne archiwum plikowe. Pełna próba x86 oraz ponowne uruchomienie procesu zachowały wykonane wypłaty; odtworzenie częściowej raty wykonało tylko 18 pozostałych przelewów z 20. To próba na sztucznych obiektach i saldach, bez FM. Powiązanie z rzeczywistym natywnym zapisem, blokada równoległego zapisu gry i właściciel danych bootstrap są nadal wymagane. Dowód: `runs/SUPERLEAGUE_MONEY_YEAR_ARCHIVE_DELIVERY_20261130.json`.

Najnowszy etap zasobów: `runs/superleague-resources-20261130-a` zawiera nowe kopie obu EFA, konfigurację jednego gospodarza/COMP i normalną ligę 20 × 2 z żądaniem 38 dat. Niezmieniane zasoby i stare payloady zachowane; readback i 4 testy PASS. Są to zasoby zablokowane przed uruchomieniem, dopóki nie powstaną adaptery 5/12/3, przelewy TV i spójne wyłączenie pozostałych rozgrywek. Flaga starego parsera 3/7 i zera przy dawnych domyślnych wypłatach nie są docelowymi zasadami; manifest wymaga ich zastąpienia zatwierdzoną logiką przed grą.

Najnowsza decyzja TV: 12 miesięcznych rat części równej i premia za miejsce po zakończeniu ligi. Harmonogram techniczny 1 lipca–1 czerwca rozlicza równo 106 405 000 GBP na klub, bez utraty reszty z dzielenia. Osobne `config/superleague_tv_schedule_20261130.json` i `superleague_tv_schedule.py`; 5 testów oraz plan 240 należności PASS poza grą. To harmonogram należności, bez natywnych przelewów i bez udawania pokwitowań. Symulowane wcześniejsze sezony wymagają dowodu rozliczeń, zanim jakiekolwiek zaległe raty zostaną zapłacone.

## Obowiązujące decyzje

Późniejsze zatwierdzenie 30 XI: od razu zasady zmian LM 2026/27, czyli 5 zmian z 12 rezerwowych w maksymalnie 3 przerwach w grze, bez zużywania okna w przerwie meczu. Bez limitu narodowości w składzie. Same obecne gettery 5/12 nie egzekwują okien; adapter FM08 pozostaje do wdrożenia, a osobny rdzeń reguł przeszedł 27 kontroli x86 poza grą. Nie wracać do wcześniejszej propozycji 3 z 7.

Użytkownik wybrał i zatwierdził współczesny model TV oparty na oficjalnej tabeli Premier League 2025/26: pula 2 917 700 000 GBP na jedną ligę 20 klubów, bez 224 000 000 GBP centralnych przychodów komercyjnych. Równa część na klub 106 405 000 GBP; za pozycję udziały 20…1 po 3 760 000 GBP. Razem 181 605 000 dla mistrza i 110 165 000 dla ostatniego miejsca. Równy podział puli wyboru transmisji jest zatwierdzonym uproszczeniem projektowym. Bez premii za wynik pojedynczego meczu. Źródło publikuje kwoty zaokrąglone do 0,1 mln GBP; nie są to poznane dokładne umowy. Model i zatwierdzenie: `config/superleague_tv_approved_20261130.json`. Harmonogram i natywne jednostki wypłat są jeszcze do opracowania; nie wykonano przelewów w grze. Skalowanie puli na kilka lig pozostaje do decyzji.

Pierwszy pilot: jedna liga, 20 zatwierdzonych klubów, mecz i rewanż, 38 kolejek, bez awansów i spadków. Lista UID jest zamrożona w `FM08-Database-Workbench/config/superleague_pilot_policy.json`, wraz z hashem propozycji i źródłowego odczytu. Nowy ranking reputacji nie może zastąpić zatwierdzonej listy.

Rozszerzenie obejmuje ligi równoległe tego samego poziomu. Przykład 4 × 20 ze wspólnej puli 80 klubów pozostaje przykładem. Stała obsada albo losowanie, jego termin i częstotliwość wymagają późniejszej decyzji. Nie ma awansów i spadków także w rozszerzonym projekcie. Docelowy własny puchar ma kwalifikować kluby według miejsc w ligach; miejsca, format i kalendarz nie są jeszcze ustalone. Pierwszy pilot nie zawiera tego pucharu. UEFA i rozgrywki reprezentacji pozostają wyłączone w docelowej paczce.

## Sprawdzone źródła i ich granice

- Oryginalne `data/comps.efa` i `data/updates/update-802/data/comps.efa` są odczytywane po sprawdzeniu znanych hashy przez istniejący parser EFA. Niczego w nich nie zmieniono. Pełne hashe i podsumowania szablonów zapisano w `FM08-Database-Workbench/runs/SUPERLEAGUE_HOST_SHAPES_20261130.json`.
- Szkocki `sco/sco.xml` ma kraj 793, listę poziomów 45/46/47/48, listę tworzonych rozgrywek, wymagane liczebności, datę resetu 20 czerwca oraz automatyczne rezerwy/U19. To punkt wyjścia do eksperymentu z nową konfiguracją gospodarza. Cztery poziomy nie stanowią dowodu obsługi czterech równoległych lig.
- Oryginalny włoski `ita/ita_c1_division.xml` opisuje dwa COMP 34/35 na poziomie 2, z osobnymi ograniczeniami geograficznymi. Wersja XML 0 jawnie współistnieje z kodem natywnym. Jest to dowód istnienia takiego układu w zasobach, nie dowód dowolnego dodawania kolejnych COMP pod generycznego gospodarza.
- Oryginalne XML LM, mistrzostw świata U20 i Superligi Ameryki Północnej zawierają etap `type="group"`, `number_groups` i `number_teams`. Żaden z tych przykładów nie dowodzi zamkniętej wieloletniej ligi z corocznym zachowaniem tej samej obsady.
- Wcześniejszy `scratch/pol3_lower_r9_20261107.py` buduje cztery grupy jednego COMP. Zawiera również awanse i baraże, których nie wolno przenieść do superlig. Zapisane w nim adresy są wcześniejszymi ustaleniami, nie nowym potwierdzeniem ABI lub runtime w tym zadaniu. Starego skryptu nie uruchamiano.

## Porównanie dróg technicznych

| Droga | Co wykorzystujemy | Co wymaga dowodu |
|---|---|---|
| Kilka grup jednego nowego COMP | Jeden gospodarz, natywny etap grupowy, jedna wspólna pula | Oddzielni mistrzowie i historia, wybór klubu/ekranu, stała przynależność po resecie, kontrolowane przyszłe losowanie |
| Osobne nowe COMP na jednym poziomie gospodarza | Odrębna tożsamość, tabela, terminarz i historia każdej ligi | Generyczny gospodarz może zakładać jeden COMP na poziom; trzeba sprawdzić selektor ligi, reset i serializację |
| Osobny moduł tworzący ligi | Jawna kontrola struktur i sezonu | Więcej własnej inicjalizacji, integracji kalendarza, zapisu i zabezpieczeń; nie kopiować całego kontrolera UEFA |

Pierwszy eksperyment powinien sprawdzić generycznego gospodarza i jedną nową ligę, zachowując narodowości i tożsamości klubów. Przed uznaniem tej drogi za docelową trzeba sprawdzić drugą równoległą ligę: sama zmiana liczby poziomów jest niezgodna z projektem. Decyzji o technicznym gospodarzu jeszcze nie zamrożono.

## Konkretne następne kroki

Nowy etap danych został wykonany technicznie: `superleague_native.py` utworzył odrębną kopię `runs/superleague-native-copy-20261130-a/WorkbenchSuperleague` z nowym COMP 1900000001 i aktualną ligą 20 zatwierdzonych klubów. Użyty dawca COMP 45 oznacza kandydata gospodarza szkockiego, nie ostateczny wybór ani zmianę narodowości klubów. Cały readback natywny przeszedł; dowód `runs/SUPERLEAGUE_NATIVE_COPY_DELIVERY_20261130.json`. Kopia pozostaje wyłącznie techniczna i nie należy jej uruchamiać w grze: XML gospodarza, kalendarz, pozostałe reguły, spójne wyłączenie innych rozgrywek i testy SI/FM nadal wymagają wdrożenia. Wcześniejszy fragment/plan bez przydzielonego UID jest zachowany jako poprzedni etap.

Uzupełnienie dowodu statycznego: zweryfikowany względem zamrożonego indeksu eksport `E3BAC0` dopuszcza 2–100 grup i odrzuca pojedynczą grupę. Pilot używa więc zwykłego etapu `league`. Odczyt `D65340` potwierdza parsowanie listy poziomów kraju, ale nie rozstrzyga obsługi wielu nowych COMP na jednym poziomie. Nie jest to nowy dowód ABI ani działania w FM.

Przygotowany `superleague_pilot.py` zapisuje plan zatwierdzonych 20 klubów, fragment XML tabeli oraz niezależny model liczebności meczów w `runs/superleague-pilot-draft-20261130-a`. UID 1900000001 jest tylko niezajętym kandydatem w tym planie, bez utworzonego rekordu. Model 380 meczów nie zastępuje losowania i kalendarza FM. Fragment nie nadaje się do instalacji bez pozostałych danych gospodarza i reguł.

Adapter `efa_override.py` przeszedł próbę nowej kopii oryginalnego archiwum 802: zachowuje wszystkie stare dane payloadu i niezmieniane zasoby, dopisuje nowy payload i przebudowuje indeks. Próba zmieniała wyłącznie komentarz XML; nie stanowi wdrożenia gospodarza ani wyłączenia innych lig. Archiwa gry pozostały niezmienione. Szczegółowe dowody i granice: `runs/SUPERLEAGUE_PILOT_DRAFT_DELIVERY_20261130.json`.

1. Zidentyfikować w istniejących eksportach źródłowych sposób przypisywania COMP do poziomu i grupy gospodarza. Oddzielić układ włoski z kodem natywnym od generycznego XML. Nowe ustalenia natywne wymagają własnej referencji EXE i dowodu; nie dopisywać niezweryfikowanych adresów.
2. Przygotować wyłącznie w nowym katalogu próbkę konfiguracji jednej ligi z jawnie zatwierdzoną obsadą, sprawdzić kolizje nowego UID oraz relacje obecnej ligi klubów. Nie podmieniać istniejącej ligi/historii ani narodowości klubów.
3. Zweryfikować liczebności: 20 rozłącznych klubów, 38 spotkań na klub, 380 spotkań całej ligi. Ewentualne 4 × 20 oznaczałoby 1520 spotkań ligowych, bez meczów między ligami. To rachunek formatu, nie dowód wygenerowania terminarza przez FM.
4. W odrębnej próbie sprawdzić dwie ligi/grupy na tym samym poziomie, osobne tabele i zachowanie obsady po resecie/zapisie. Nie rozszerzać zatwierdzonego pilota produkcyjnie bez ustalenia liczby lig i uczestników.
5. Dopiero po dowodzie utworzenia ligi wdrażać wyłączenie pozostałych lig, pucharów, UEFA, reprezentacji i automatycznych rozgrywek rezerw/juniorów. Sprawdzić również powołania, uproszczone mecze i wypłaty; brak XML lub menu nie wystarcza.
6. Po ustabilizowaniu zamkniętych lig ustalić sposób obsady/losowania i późniejszego własnego pucharu. Zapisywać wynik przydziału raz i zachowywać archiwalne sezony bez przeliczania po wczytaniu.

Odczyt źródeł i walidacja danych nie ingerują w trwający test kariery. SI, nowa kariera, pełny sezon oraz brak reaktywacji innych rozgrywek pozostają osobnymi bramkami odbioru.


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
