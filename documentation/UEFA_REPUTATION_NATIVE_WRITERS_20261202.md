# Reputacja klubów — aktywny cel i pierwsza mapa zapisów

2 grudnia 2026. Użytkownik nadał analizie najwyższy priorytet i usunął poprzedni cel z aplikacji. Utworzono nowy formalny cel ciągły: ustalenie przyczyny wzrostu reputacji, reprodukcja i przygotowanie uzasadnionej poprawki lub propozycji do testów. Zakres narzędzi bazodanowych i jego wyniki pozostają zachowane; nie oznaczono go jako ukończonego.

## Stan kariery i granice zgody

FM PID 476 pozostaje na 6 czerwca 2011. Nie zmieniono wartości w grze, EXE, baz ani aktywnego modułu. Dozwolona bieżąca diagnostyka to odczyt pamięci i analiza oryginalnego obrazu. Ewentualna paczka obserwacyjna wymaga nowego procesu uzgodnionego z użytkownikiem. Nie stosować stałego limitu reputacji po UID i nie przywracać automatycznie wartości źródłowych w starej karierze.

Użytkownik potwierdził obecność nagród z wyjątkiem określonym jako „piłkarze roku 2011”. Dokładna tożsamość tej nagrody nie została rozstrzygnięta; nie uznawać automatycznie braku za błąd ani za dowiedziony termin grudniowy. Potwierdzenie jest zapisane oddzielnie. Poproszono o nowy zapis `UEFA_AWARDS_SMALL_F.fm`, aby zachować bieżący stan przed powrotem do początku próby reputacji.

## Metoda pierwszego skanu

Użyto oryginalnego EXE o SHA256 `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`, zachowanego indeksu R5 i lokalnego Capstone. Nie uruchamiano Javy/Ghidry ani nowego FM.

Skan wyszukuje wybrane bezpośrednie 16-bitowe zapisy do przesunięcia +0x70, a następnie sprawdza ich granice instrukcji we właściwych zakresach funkcji. Sześć kontroli syntetycznych odróżnia zapis od odczytu, porównania, dword i pola stosu. Zidentyfikowano 31 kandydatów. Nie są to 31 udowodnione zapisy do TEAM: podobne przesunięcie występuje w innych klasach. Skan nie obejmuje wszystkich aliasów, kopiowania blokowego ani wszystkich możliwych opcode.

Dla wybranych funkcji potwierdzono sumy zachowanych źródeł i rozkodowano oryginalne bajty. Odczytano również 30 bezpośrednich wywołań pięciu śledzonych adresów, po sprawdzeniu granic instrukcji. Wywołania pośrednie wymagają osobnego śledzenia.

## Potwierdzony setter i ścieżki

| Adres | Ustalenie statyczne | Czego to nie dowodzi |
|---|---|---|
| C61060 | Getter reputacji z pierwszego TEAM klubu, pole +0x70 | Nie identyfikuje funkcji zmieniającej reputację |
| C9CFA0 | Pobiera word ze stosu, zapisuje `[ECX+0x70]`, `RET 4` | Sam adres nie mówi, dlaczego i ile razy został wywołany |
| C708C0 | Wybiera TEAM z listy CLUB według wartości pola +0x3C | Wartości innych niż 0 nie są automatycznie nazwą konkretnej kategorii drużyny |
| C61080 | Dodaje signed-short delta, ogranicza do 1–10000, obsługuje kind 0 i 2; większa zmiana ustawia flagę CLUB | Natywny limit nie jest zgodą na dodatkowy limit w naszym module |
| C5EA60 | Ustawia bezwzględną reputację dla wybranych TEAM kind 0 i 2 | Nie jest gotową bezpieczną funkcją naprawy kariery |
| 784A70 → C9CFA0 | Przelicza korektę przez x87 na podstawie właściwości obiektu wejściowego i dodaje ją do reputacji; bezpośredni caller AA5E60 | Rzeczywiste wykonanie i semantyka każdego parametru wymagają dalszego dowodu |
| 7E23B0 → C9CFA0 | Przenosi obliczoną wartość z rekordu do rozpoznanego TEAM | Nie potwierdzono jeszcze, kiedy oraz jak powstaje ta wartość |
| D734C0 → C9CFA0 | Procedura wyznacza minimum/maksimum reputacji i przesuwa wybrane TEAM ku celowi z pozycji pola +0x60; caller D6A7C0 | Nie dowiedziono jej wykonania dla problematycznego klubu w tej karierze |

Dla ścieżki C61080 znaleziono cztery bezpośrednie wywołania: dwa w 7976B0, jedno w 8680C0 i jedno w 86E800. Zachowane komunikaty w dwóch ostatnich funkcjach wskazują odpowiednio `process_relegation` i `process_promotion`. Osobne ścieżki zwycięstw i generowania też korzystają z setterów; nie ograniczać dochodzenia wyłącznie do jednego wariantu.

## Ważny trop: nieprzypisane kluby i filtr D734C0

W odczycie wszystkich 19 przygotowanych klubów pola +0x54 i +0x5C są zerowe, a signed byte +0x60 wynosi 0. Taka kombinacja przechodzi część filtrów D734C0: porównanie pól jest równe, a bajt nie jest równy 1. Nie wystarcza to jednak do wejścia do całej procedury.

Procedura najpierw wywołuje metodę obiektu rozgrywek z vtable+0x88. Jej aktualnym adresem we wszystkich trzech pucharach jest D6D140. Oryginalny kod wymaga niezerowego wskaźnika +0x64 i wartości bajtu +0xE9 należącej do {0, 1, 14}.

**Aktualny odczyt LM ma +0xE9=21, LE i LK mają 22. Warunek jest fałszywy.** Nie wolno więc twierdzić, że wykrycie samej formuły D734C0 wyjaśniło problem. Wynik dotyczy bieżących obiektów i daty; inne obiekty/etapy oraz historię wywołań należy sprawdzić osobno.

Oryginalna arytmetyka używa liczności tabeli i bajtu TEAM+0x60, procentu ograniczonego do 10–90 oraz zakresu min–max reputacji. Przy wzroście przesuwa wartość o około jedną trzecią różnicy, przy spadku o około jedną czwartą. To nie jest generator losowy: wywołanie 112F26C występuje po operacjach FPU i wymaga interpretacji jako konwersja, nie dowolne RNG. Pełne zaokrąglenia/ABI oraz znaczenie bajtu muszą być sprawdzone przed stworzeniem modelu wykonawczego.

## Następny krok

1. Ustalić rzeczywistą ścieżkę obliczenia i publikacji reputacji po spotkaniu, w tym 784A70, AA5E60 i 7E23B0; sprawdzić wywołania naszego modułu oraz powtarzalność rozliczeń.
2. Przygotować ograniczoną obserwację pierwszych zmian od zachowanego punktu A. Nie przerywać obecnej gry ani nie wczytywać automatycznie starego zapisu. Najpierw zabezpieczyć F i uzgodnić wymagany świeży proces.
3. Rozpoznać faktycznych zawodników użytych przez nowe kluby, w tym graczy tymczasowych; skan samego PERSON nie jest pełnym dowodem siły składu.
4. Oddzielić kalibrację/generowanie od wzrostu wynikającego z rzeczywistych sukcesów. Wykonać kontrolowany test natywnej funkcji, zanim zaproponuje się zmianę zasad lub danych.

## Dowody

Katalog `FM08-Database-Workbench/runs/club-reputation-priority-20261202-a`:

- `GOAL.json` — aktywny priorytet i ograniczenia;
- `scan_word70_writes.py`, `WORD70_WRITERS.json` — skan i sześć kontroli;
- `REPUTATION_NATIVE_RAW.asm`, `REPUTATION_NATIVE_ROUTES.json` — bajty i wywołania;
- `LIVE_BYTE60_FIELDS.json` — 26 celów i rzeczywiste pola;
- `CURRENT_COMP_GATE.json` — aktualny warunek wejścia dla trzech pucharów.

**Przyczyna nie została jeszcze udowodniona. Nie wdrożono poprawki ani obserwacyjnych hooków.**
