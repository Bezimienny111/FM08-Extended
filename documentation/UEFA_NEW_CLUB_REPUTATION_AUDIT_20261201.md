# UEFA: nadmierna reputacja nowych klubów w karierze

## Potwierdzony wynik — 1 grudnia 2026

Użytkownik wskazał m.in. Atert Bissen eliminujący Celtic oraz Iberię Tbilisi dochodzącą
do finału. Jednorazowy pasywny odczyt FM PID 17168 potwierdził stan **4 czerwca 2011**
(rok 2011, zero-day 154). Reputacje nowych klubów są w tej karierze skrajnie wysokie.

| Klub | Zatwierdzona baza X54/X54EXT | Bieżąca kariera |
|---|---:|---:|
| Iberia Tbilisi | 4000 | 9979 |
| Riga FC | 4500 | 9943 |
| Sabah | 4500 | 9908 |
| Atert Bissen | 2000 | 9899 |
| Ararat-Armenia | 4500 | 9830 |
| FK Astana | 5500 | 9602 |
| Juventus — porównanie | 8500 | 9244 |
| Real Madrid — porównanie | 9500 | 8694 |

Pełny odczyt obejmuje **19 dodanych/przygotowanych klubów i 7 jawnie wskazanych drużyn
porównawczych**. Nie wszystkie nowe kluby mają taki wzrost: Liepāja ma 3950 wobec 3500
w bazie, a Spaeri nadal 2500. Nie jest to dowód, że należy obniżyć każdy klub jednakowo.

## Co sprawdzono w bazach

Świeży natywny eksport obu chronionych źródeł i bezpośredni odczyt pola TEAM+3
potwierdzają wszystkie 19 zatwierdzonych wartości w CLASSIC i EXT. To 15 klubów z
listy wspólnego importu, późniejsze Zirə, Víkingur i Spaeri oraz istniejący Araz
Naxçıvan przygotowany zgodnie z osobną zgodą. Nie znaleziono pomyłki importu typu
2000 wpisane jako 9900 ani różnicy pomiędzy wariantami.

Wszystkie 19 rekordów ma w źródle pustą kadrę i CurrentDivisionIndex=-1. Były
przygotowane bez importowanych zawodników; generowanie kadry miało należeć do gry.
To ważna wspólna cecha do dalszej analizy, **nie potwierdzona przyczyna wzrostu**.
Początkowe 4500/5000 dla Armenii i 4500 dla Azerbejdżanu są też znacznie wyższe od
wielu starych krajowych rekordów FM08. To problem kalibracji do starej bazy, ale
nie wyjaśnia samodzielnie Atert Bissen rosnącego z bazowych 2000 do 9899.

Porównanie z bazą nie zastępuje odczytu pierwszego dnia tej samej kariery.
Nie przechwycono jeszcze chwili ani funkcji, która podniosła reputację.

## Odczyt gry i tożsamości

Użyto istniejącego Reader z `FmLauncher/native/UefaModern/read_annual_inputs.py`:
wyłącznie VM_READ|QUERY_LIMITED_INFORMATION (0x1010), weryfikacja dokładnego EXE i
sygnatury resolvera, bez wywołań natywnych, wstrzymywania wątków i zapisów w procesie.
EXE SHA256: `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

Reputacja pochodzi z TEAM+0x70, zgodnie ze statycznym getterem C61060. Lista TEAM
pochodzi z DATABASE+0x68. Dla końcowych 26 celów osobno sprawdzono CLUB, pierwszy
element jego listy TEAM+0x64 oraz natywny typ TEAM+0x3C=0; dane i nagłówki porównano
ponownie przy tej samej dacie. Nie utożsamiano CLUB z TEAM na podstawie równego UID.

Pierwszy odczyt według nazw diagnostycznych obejmował także rezerwy Realu i Juventusu,
dlatego jego raport ma jawny status REVIEW_IDENTITIES. Końcowy odczyt używa siedmiu
konkretnych seniorskich UID i weryfikuje relację pierwszego TEAM. Nie usuwa, nie promuje
i nie zastępuje żadnego rekordu rezerw. Oba raporty są zachowane.

## Kadry: istotna poszlaka, ograniczony zakres

Przeskanowano 537788 kanonicznych wskaźników PERSON, rozpoznając 176374 zwykłych
PLAYER. Dla nowych klubów znaleziono w tym rejestrze tylko 0–3 zawodników należących
kontraktowo do pierwszej drużyny. Przykłady:

- Iberia: 2 zawodników, maksymalne CA 74;
- Atert Bissen: 1 zawodnik, CA 35;
- Sabah: 3 zawodników, maksymalne CA 85;
- Ararat-Armenia: 3 zawodników, maksymalne CA 68;
- Juventus: 22 zawodników, średnie CA najlepszych 11 = 166,91;
- Real Madrid: 25 zawodników, średnie CA najlepszych 11 = 173,82.

To **nie jest pełny skład meczowy**: skan nie obejmuje szarych/tymczasowych zawodników
spoza głównego rejestru ani przypisania aktualnego miejsca gry przy wypożyczeniach.
Nie wolno na tej podstawie twierdzić, że Iberia wystawiła tylko dwóch graczy albo że
cała jedenastka Atert miała CA 35. Trzeba sprawdzić zawodników użytych w rzeczywistym
meczu oraz algorytm uproszczonej symulacji dla takich klubów.

## Następny krok i ograniczenia poprawki

1. Porównać wcześniejsze zachowane punkty tej samej kariery, aby wyznaczyć pierwszy
   sezon/etap nadmiernego wzrostu. Bez ponownego symulowania i nadpisywania zapisów.
2. Prześledzić natywne zmiany reputacji po spotkaniu i sezonie oraz ich wywołania w
   nowym module UEFA. Sam brak słowa "reputation" w kodzie modułu nie wyklucza
   pośredniego wpływu wywołań natywnych.
3. Rozstrzygnąć wpływ nieprzypisania do ligi, pustej kadry i tymczasowych graczy na
   wynik oraz późniejszą reputację. Nie oznaczać tej hipotezy jako potwierdzonej.
4. Dopiero po ustaleniu przyczyny przygotować wspólną, jawną propozycję poprawek dla
   nowych kopii CLASSIC/EXT i osobno ewentualną politykę dla istniejących karier.
   Nie naprawiać objawu stałym limitem wpisanym po UID ani samowolnym obniżeniem
   reputacji w otwartym zapisie.

**Nic nie zmieniono w bazach ani w karierze.** Nie jest to wdrożona poprawka ani
zatwierdzenie nowych wartości. W trakcie tego odczytu zakończyła się niezależna
techniczna próba wykonawcy 26 zmian/15 operacji; jej nowe kopie pozostają wyłącznie
w Workbench/runs i nie są bazą używaną przez użytkownika.

Dowody: `FM08-Database-Workbench/runs/new-club-reputation-audit-20261201-a/`:
`SOURCES.json`, oba `*-native-clubs.json`, `LIVE.json`, `LIVE_CLUBS19_CONTROLS.json`
oraz skrypty jednorazowego odczytu. Historia początkowych odmów lokalnego skryptu:
poprawiono ścieżkę importu, rozdzielono CLUB/TEAM i użyto istniejącej natywnej granicy
listy 1000000 zamiast dodatkowego limitu 500000. Odmowy nie zmieniały procesu.


## Awards continuation and reputation verification scope - 2 December2026

User resumed points1(awards)and2(reputation verification plan),not the full tooling goal. Existing AwardsDeferralFix GUI/current f797+95 pair validated with actual GUI package parser/all16runtime inputs before launch. New FM476 authenticated E:6June2009,retained UCL1416/UEL1240/Conference2012 stat rows. New read-only26club capture confirms Sabah9715,Iberia8656,Riga9412,Atert6047,Juventus8490. Retained smallcareer baseline7July2007 matches source;already20May2008 Sabah8264/Iberia7370/Riga8443/Atert5368. A/B/E matched-save proofs share career354df429. This localizes onset before firstseason final,not the writer/cause. No reputation clamp/data edits/award-scope changes or hotpatch. Current INI LeagueReputationEnabled=false is only a current setting,not historical causality proof.

New verification plan:UEFA_REPUTATION_VERIFICATION_PLAN_20261202.md covers matched timeline/day-of-change,exact native writer+caller counts,actual match squads including temporaryplayers,comparable controls and proper CLASSIC/EXT confound checks. Proposed observer/hooks are NOT implemented or installed. Separate policy approval required for existing inflated careers/new values. Evidence runs/release-awards-reputation-20261202-a/{PACKAGE_READBACK,E_START,REPUTATION_TIMELINE}.json. User asked holidayto6June2011 for2009/10+2010/11 award histories,pending. Wider Workbench goal remains PAUSED.
