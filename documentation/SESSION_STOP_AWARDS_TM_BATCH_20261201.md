# Koniec sesji — nagrody i narzędzia Transfermarkt

1 grudnia 2026. Użytkownik poprosił o zapis podsumowania i zakończenie sesji. Ciągły cel zostaje wstrzymany, pozostaje nieukończony. Bez automatycznego wznowienia, uruchamiania FM, wymiany paczek ani publikacji. FM i launcher pozostawiono bez zmian.

## Potwierdzone nagrody

- Poprawka odraczania nagród przeszła dwa kolejne cykle: nagrody LM za 2007/08 i 2008/09 oraz ogólny Europejski Złoty But za 2008 i 2009.
- Użytkownik potwierdził zachowanie nagród po ponownym wczytaniu E. Pierwszy cykl był również sprawdzony po restarcie procesu FM.
- `UEFA_AWARDS_SMALL_E.fm` i odpowiadający mu plik UEFA przeszły zgodny czytnik: oba sezony kompletne, 503 + 502 = 1005 potwierdzeń wypłat. Jest to osobna kontrola finansów, nie dowód historii indywidualnych nagród.
- Zapis E ma SHA256 `4b70e9ab5345f8250ece3c84391bc0a44cfc995771a8564b43a66ce5c25ce469`. Gra i companion są zachowane bajtowo w `FM08-Database-Workbench/runs/ucl-awards-deferral-resume-20261201-a/small-e-save-check-20261201-a/preserved`.
- Autosave wcześniej nadpisał oryginalny D. Nie zmieniano ustawień autosave; zachowano osobną kopię zastanego pliku. Przed kolejnymi długimi próbami należy zabezpieczać zweryfikowany punkt osobną kopią.
- Ostatnie pytanie dotyczyło urlopu do 6 czerwca 2011. Nie ma jeszcze potwierdzenia jego zakończenia; aktualnej daty FM nie odczytywano przy zamykaniu sesji.

Pozostają otwarte: sprawdzenie nowych wpisów 2009/10 i 2010/11 po tej próbie, ewentualne odzyskanie brakującego sezonu w dawnej karierze, zakres uwzględniania kwalifikacji i pełne odtworzenie punktacji Najlepszego Piłkarza. Dawnego braku 2009/10 nie naprawiono wstecz. Decyzja o wykluczeniu kwalifikacji z trzech nagród LM nadal oczekuje odpowiedzi; nie zmieniono tej polityki.

Dowody: `E_RELOAD_USER_AWARDS_PASS.json` i wcześniejsze raporty w katalogu próby nagród.

## Gotowe elementy narzędzi

Nowe narzędzia pozostają w osobnym `FM08-Database-Workbench`. Stare pliki zachowano.

1. `tm_source.py` przypina 66 plików źródłowych SDK 5.0.0 i sprawdza 60 zachowanych odpowiedzi, w tym 32 historie transferów. Sześć testów źródeł przeszło.
2. `tm_transport.py` zapisuje surowe odpowiedzi, błędy i częściowe odpowiedzi przed normalizacją. Ma cache osobny dla cyklu, limity prób i tempa, timeouty, deduplikację równoległych zapytań, blokadę pojedynczego piszącego procesu oraz kontrolę integralności. Dwadzieścia jeden testów transportu przeszło.
3. Rzeczywiste SDK odtworzyło 36 odpowiedzi dla kadry, w tym 32 historie. Nowy proces odczytał wszystkie 36 z cache i zwrócił identyczne dane.
4. `tm_collect.py` przyjmuje ręczny plan odczytów list klubów, kadr i historii transferów. Zapisuje wyniki, pokrycie, koszty zapytań, błędy i zależności z cache. Dziesięć testów kolektora przeszło.
5. Faktyczna paczka czterech zadań zachowała listę 20 klubów, kadrę 32 graczy oraz dwie historie z 4 i 14 ruchami. Pierwszy proces wykonał 45 odczytów zachowanych odpowiedzi i 4 odczyty cache. Drugi proces obsłużył 49 odczytów wyłącznie z cache; wyniki i wiek danych są identyczne.
6. Osobna próba braku danych zakończyła się raportem częściowym i kodem 2, zachowując poprawny wynik drugiego zadania. Nie powstała zastępcza pusta kadra ani akcja odejścia zawodnika. Pełne paczki zakończyły się kodem 0.

To próby offline na materiale z 9 listopada, nie aktualne składy. Nie wykonano nowych pobrań, zapisu do baz ani dostępu do procesu FM w ramach tych narzędzi. Oryginalnych nagłówków HTTP nie zachowano; nagłówki odtwarzania są jawnie syntetyczne. Powodzenie modelu SDK nie jest niezależnym dowodem kompletności wszystkich danych źródłowych.

Dowody:

- `FM08-Database-Workbench/runs/TM_SDK_BINDING_DELIVERY_20261201.json`
- `FM08-Database-Workbench/runs/TM_RAW_TRANSPORT_DELIVERY_20261201.json`
- `FM08-Database-Workbench/runs/TM_BATCH_COLLECTOR_DELIVERY_20261201.json`
- `FM08-Database-Workbench/runs/tm-collector-20261201-b/FINAL_DOCUMENT_CHECK.json`

Katalog zawiera 85 komponentów. Statusy planu, mapa silnika, instrukcje operatora i lustra dokumentacji są zaktualizowane. Końcowe kontrole sum i zgodności pięciu par dokumentów przeszły.

## Pozostałe prace i wznowienie

Pierwszy niezależny krok po wznowieniu: uwierzytelnić i ponownie odtworzyć fakty raportów kolektora przed przekazaniem ich do rejestru ruchów i kolejki UID. Sam plik obserwacji nie uprawnia do zmian w bazie. Zachować rozdzielenie identyfikatorów Transfermarkt, UID PLAYER i identyfikatorów klubów; nie wyznaczać kontraktów z opłaty transferowej ani odejść z braku odpowiedzi.

Rzeczywisty pilot pobierania/importu pozostaje odłożony do decyzji po zimowym oknie. Zakres lig i data odcięcia nie są ustalone. Automatyczna publikacja i harmonogram są wyłączone. Przed dopuszczeniem pobierania na żywo pozostają również ograniczenia pamięci przy dekompresji i osobna kontrola backendu sieciowego.

Pełny plan narzędzi nie jest ukończony: nadal pozostają m.in. niezależne przyjęcie raportów do konsumentów, ogólne operacje PERSON i kontrakty, próby konwertera na wymaganych klasach baz i własna próba przekonwertowanej kariery. D05 ma sprawdzony rdzeń i testy ABI, ale nie ma jeszcze kompletnego aktywnego wyłączenia rozgrywek w FM: wymagane są dalsze elementy cyklu życia, resetu/wczytywania, obsługi obiektu seeding, bezpiecznego zatrzymania oraz powołań. Nie uruchamiać prototypu samych superlig na podstawie tych częściowych dowodów.

Audyt zawyżonej reputacji klubów w karierze pozostaje otwarty. Zatwierdzone wartości w obu bazach źródłowych były poprawne; nie zastosowano arbitralnych ograniczeń ani nowych reputacji.

## Niezmienność i zatrzymanie

Zweryfikowano niezmienność obu chronionych źródeł (41 plików CLASSIC i 40 EXT), 8 starych źródeł narzędzi, 16 artefaktów runtime wraz z macierzą oraz 45 plików kopii po akceptacji SI. Nie modyfikowano EXE/LAA, aktywnej paczki ani kariery. Własne procesy prób kolektora są zakończone.

Wznowić wyłącznie na wyraźną prośbę użytkownika. Nie uruchamiać automatycznie FM, nie ponawiać urlopu i nie nadpisywać istniejących zapisów.
