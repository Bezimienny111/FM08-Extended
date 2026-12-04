# FM08 Extended Launcher — lista zmian

**Kandydat X53 RC4 · 29 listopada 2026.** Zmiany względem opublikowanej wersji testowej 0.1.0. R23 było kompilacją rozwojową. Publiczny numer nowego wydania pozostaje do ustalenia.

## Współczesne puchary UEFA

- Włącz cały moduł w zakładce **Funkcje → Współczesne puchary UEFA**. Liga Mistrzów, Liga Europy i Liga Konferencji mają kwalifikacje, fazę ligową z 36 klubami w każdym pucharze oraz rundy pucharowe. W fazie ligowej kluby rozgrywają po osiem meczów w LM i LE oraz po sześć w LK. Miejsca 1–8 dają awans do 1/8 finału, a 9–24 do baraży o 1/8 finału.
- W kolejnych sezonach skład pucharów wynika z wyników lig i pucharów krajowych oraz z rankingu federacji. Gdy brakuje wyników ligi, moduł stosuje dobór zastępczy. Uwzględnia też obrońców trofeów i dodatkowe miejsca za wyniki federacji w poprzednim sezonie. Rzeczywisty przydział widać w panelu współczynników i podsumowaniu sezonu.
- Zaktualizowano premie UEFA oraz podział wpływów telewizyjnych. Rozdział wpływów TV korzysta z modelu projektu opartego po połowie na rankingu federacji i współczynnikach klubów w grze.
- Po włączeniu modułu kreator pokazuje wyłącznie zgodne bazy EXT. Po wyłączeniu ukrywa bazy przeznaczone wyłącznie dla modułu UEFA i udostępnia pozostałe bazy wykryte przez grę.
- Historia faz działa również dla poprzednich sezonów. Poprawka obejmuje listy rund i tabele. W tej paczce potwierdzono bezpośrednio widok Ligi Konferencji 2007/08 na istniejącym zapisie.
- Poprawiono tworzenie kariery z aktywną ligą grecką w przypadku, gdy baza zawiera nieaktywne rozgrywki Pucharu Ligi.
- Uwzględniono aktywny Puchar Ligi Portugalii podczas inicjalizacji krajowych rozgrywek. Puchar nie daje dodatkowego miejsca w Europie.

## Profile juniorów z naboru

- Opcjonalna funkcja **Profile juniorów z naboru** koryguje jeden lub dwa atrybuty pod naturalną pozycję zawodnika przy corocznym naborze klubowym. Zmiany innych atrybutów równoważą tę korektę, zachowując CA i PA każdego gracza. Rozkład PA pozostaje taki jak w FM08.
- Funkcja jest domyślnie wyłączona. Włączenie działa od następnego uruchomienia FM. Zapis i ponowne wczytanie sprawdzono w trybie klasycznym oraz EXT. Opcja **Dynamiczny potencjał** zachowuje swoje dotychczasowe działanie.

## Interfejs i funkcje z etapu R23

- Przebudowano nawigację. Launcher otwiera się w **Ustawieniach**, a grafika, skórki i funkcje mają osobne zakładki. Przyciskiem **GRAJ** można uruchomić grę bez rutynowego okna podsumowania. Komunikaty o błędach i brakujących panelach nadal się wyświetlają.
- Pozostałe funkcje mają własne przełączniki i szczegóły. Limity zmian i liczbę rezerwowych można ustawiać grupowo lub osobno dla poszczególnych reguł.
- Dodano wyróżnianie ważnych atrybutów według roli, podgląd wybranych ukrytych cech zawodników własnego klubu w grze lokalnej oraz kolumnę reakcji własnych graczy na przeprowadzoną rozmowę przed meczem lub w przerwie. Wyświetlanie wymaga odpowiednich paneli Ext.
- Zakładka **Skórki → Podstawowe** tworzy i aktualizuje Base Ext, Steklo Ext oraz Steklo Black Ext w dostępnych wariantach lewym i prawym. Zakładka **Zaawansowane** opisuje ręczne dodawanie paneli do innych skórek. Instalację paneli wykonuje się przy zamkniętym FM.

## Aktualizacja i zgodność

- Wymagana jest zgodna instalacja FM08 8.0.2 oraz **.NET 8 Desktop Runtime dla Windows x64**. Gra i bazy są dostarczane osobno. W testowej paczce EXT wymagany jest również towarzyszący katalog plików runtime.
- Aby przenieść ustawienia, skopiuj swój `FmLauncher.ini` do folderu nowego launchera przed jego pierwszym uruchomieniem. Launcher odczytuje też starszy `FmLauncher.config.json` przy braku INI. Zachowuje zgodność formatu INI, istniejące ustawienia, komentarze i dodatkowe klucze.
- Przy przenoszeniu kariery UEFA zachowaj zapis `.fm` i powiązany z nim plik `.uefa`. Do nowej kariery z modułem UEFA potrzebna jest zgodna baza EXT, w tej próbie `TEST_X53EXT`.

## Status testów

W próbie ze wszystkimi ligami X54EXT przeszła etap przygotowania Pucharu Turcji. RC4 koryguje następną blokadę, którą powodowały dwa puste rekordy współczynników klubów bez kraju i ligi. Poprawka przeszła odtworzenie na danych z tej próby. Pełny start kariery w FM pozostaje do potwierdzenia.

[Status testów i zakres paczki](FOUR_FEATURES_PROGRESS_20261126.md)
