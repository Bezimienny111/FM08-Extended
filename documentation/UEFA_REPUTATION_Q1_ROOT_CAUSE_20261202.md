# Przyczyna wzrostu reputacji w nowych pucharach ? 2 grudnia 2026

## Wynik rzeczywistej pr?by

Przyczyna pierwszego nadmiernego wzrostu zosta?a odtworzona. W nowych rozgrywkach pierwsza runda kwalifikacji otrzymuje w natywnych rankingach oznaczenia zwyci?zcy i finalisty CA?EGO pucharu. W efekcie po rewan?ach silnik przyznaje du?? premi? reputacji zar?wno wygrywaj?cemu, jak i przegrywaj?cemu dwumecz. Warto?ci startowe klub?w w obu bazach s? poprawne; nie stosowa? limit?w po UID ani obni?ki ?r?d?owych reputacji jako zamiennika tej naprawy.

Pr?ba: ta sama kariera 354df429-7e6e-4c99-bc24-01b5fbed5616, zachowany pocz?tek 7 lipca 2007, FM11976, prywatny obserwator 51e20c23. Pierwszy tydzie? do 14 lipca: tylko niewielkie zmiany. Odczyt 21 lipca zawiera 295 pr?b zapisu, bez utrat/nadpisania/odm?w. ?a?cuchy starych i nowych warto?ci wszystkich 26 kontrolowanych dru?yn s? zgodne z ko?cowym odczytem pasywnym.

Pierwsze nadmierne premie s? z 17 lipca (LM) i 19 lipca (LE/LK). Przyk?ady: Atert Bissen 2001?4000, Riga 4500?5875, Iberia 4000?5500. Sabah przegra? dwumecz i mimo tego dosta? premi? finalisty: 4497?5047.

## Dow?d powi?zania z rzeczywistymi dwumeczami

Odczytano BEZ wywo?a? silnika aktualny pointer-free graf kwalifikacji z dok?adnie skompilowanego DLL: ABI2/25964 bajty, sezon2007, shape41/10/24/104. Uko?czone Q1 to w?z?y0/7/12: LM26 dru?yn/13 par, LE12/6 par, LK48/24 par. Ka?dy z 43 rzeczywistych zwyci?zc?w ma jedno wywo?anie natywnej ?cie?ki zwyci?zcy, a ka?dy z 43 rzeczywistych przegranych jedno wywo?anie ?cie?ki finalisty. Wszystkie 86 warto?ci zgadza si? z odpowiedni? formu??. To nie jest 86 powt?rze? tego samego wywo?ania: 43 r??ne dwumecze otrzyma?y po dwie b??dnie sklasyfikowane premie podium.

?cie?ka zapisu: C9CFA0 ? C5EA60 ? 868990 (zwyci?zca, return868A81) albo 8699D0 (finalista, return869A97). Dok?adny prolog C5EA60 i oryginalne CALL dowodz? jednej zewn?trznej ramki stosu; nie u?ywano domy?lnego og?lnego unwindera. Natywny E14FB0 kieruje do tych procedur wed?ug rangi miejsca, a E169F0 publikuje rangi obu uczestnik?w zako?czonego dwumeczu.

Warto?ci presti?u puchar?w r?wnie? odczytano z typowanych aktualnych COMP+0x84. Nie nale?y zak?ada?, ?e LE ma18: w tej pr?bie ma16; LM20 i LK16. Pierwszy roboczy wz?r oparty na za?o?eniu18 zosta? odrzucony; zachowano go jako plik .before i zast?piono faktycznym odczytem.

## Nieprawid?owa konfiguracja rund

W ka?dej z trzech uko?czonych Q1 pasywny odczyt typowanego CUP_STAGE i jego jedynego rekordu rundy pokazuje:

| Pole | Zwyci?zca | Przegrany |
|---|---:|---:|
| current | 0 | 1 |
| high | 0 | 1 |
| low | 0 | 1 |

S? to rangi ko?cowego podium. Nowe ?r?d?owe XML nie maj? list ranking_levels ani globalnego ranking_level_info, kt?re wyst?puj? w oryginalnej konfiguracji FM08. Oryginalny XML Q1 ma zwyci?zc? current0/high0/low8 i przegranego current9. R??ny high/low oznacza nierozstrzygni?te dalsze osi?gni?cie; r?wne0/0 lub1/1 dopuszczaj? premie zwyci?zcy/finalisty.

Oryginalny parser E13700/E10B60 t?umaczy ranking_levels/current/high/low na bajty +53..+58 rekordu rundy. E0E7B0 przenosi te warto?ci do rekordu dru?yny w rozgrywkach; E14FB0 sprawdza te rangi przed wywo?aniem podium. Nie nale?y dopisywa? wy??cznie warunku UID do samego settera ani t?umi? zwyk?ych zmian po meczach.

## Zakres poprawki i granice dowodu

Przygotowa? poprawne rankingi dla KA?DEGO osobnego etapu trzech puchar?w: kwalifikacje obu ?cie?ek, faza ligowa, bara?e, 1/8, ?wier?fina?, p??fina? i fina?. Tylko rzeczywisty fina? powinien zamkn?? rangi0/1. Utrzyma? zwyk?e zmiany reputacji po spotkaniu, przep?ywy uczestnik?w, finanse, histori? trofe?w i nagrody indywidualne.

Pierwszy skok nie wymaga? nadmiernej reputacji w bazie ani dowodu szczeg?lnej si?y szarych pi?karzy. Nie rozstrzyga to jeszcze ich wp?ywu na p??niejsze wyniki sportowe. Kolejne rundy i zamkni?cie sezonu trzeba sprawdzi?, podobnie jak w?a?ciwy wzrost za prawdziwe trofeum i zgodno?? zapis?w.

Nie poprawiano reputacji w otwartej karierze. Natywne rankingi s? serializowane w zapisach: sama podmiana XML nie dowodzi naprawy istniej?cych etap?w w starym zapisie. Wariant nowych karier i ewentualna bezpieczna migracja starych regu? wymagaj? osobnego sprawdzenia. Automatyczne cofanie ju? otrzymanych wzrost?w nie jest zatwierdzone.

Zlecony kolejny odcinek obserwacji: do 4 sierpnia 2007, bez zapisu i ponownego wczytywania. Powinien wykaza? ewentualne ponowne naliczenie po Q2. R?wnolegle przygotowywana jest poprawka konfiguracji. Cel pozostaje aktywny; naprawa nie jest jeszcze wdro?ona ani potwierdzona w FM.

## Dowody

Katalog Workbench/runs/club-reputation-priority-20261202-a: JUL21_OBSERVER, JUL21_QUALIFIER_PODIUM_CAUSE_PASS.json, JUL21_QUALIFYING.bin, JUL21_COMPILED_RANKINGS.json, JUL21_TARGET_CHAIN_PASS.json, C5EA60_CALLER_FRAME_PASS.json, CUP_REPUTATION_STATIC.json, CUP_REPUTATION_RAW.asm, CUP_REPUTATION_CONSTANTS.json. Odczyty pasywne i obserwacja by?y oddzielone od wszystkich zapis?w polityki gry.
