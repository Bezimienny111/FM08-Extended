# Nagrody LM: cofane odroczenie i brak historii sezonów

Stan zamknięcia sesji: 1 grudnia 2026. **Przyczyna drugiego błędu potwierdzona;
nowy moduł zbudowany i sprawdzony poza FM, nie wdrożony do otwartej gry.**

Użytkownik zakończył sesję po sprawdzeniu; nie uruchamiać automatycznie kolejnej próby.

## Co rzeczywiście pokazują screeny i odczyt

Gra jest na 4 czerwca 2011. Złoty But Pucharu Mistrzów i Najlepszy Piłkarz Pucharu
Mistrzów pokazują ostatnich laureatów za 2008/09. Brak 2009/10 jest jednoznaczny.
Nie należy utożsamiać tego ekranu z ogólnym Europejskim Złotym Butem.

Pasywny odczyt PID 17168 potwierdził cztery aktualne nagrody LM z okresem
16 września 2010–25 maja 2011, powiązane z właściwym kanonicznym COMP 1301394.
Wszystkie trzy puchary mają rok sezonu 2010 i znacznik zakończenia E4=1.
Ich liczby utworzonych etapów są zgodne z XML: LM 13/13, LE 11/11, LK 13/13.
Tym samym brak części etapów nie potwierdził się jako przyczyna w tym odczycie.

Ogólny Europejski Złoty But UID150967 ma osobny okres 6 czerwca 2010–5 czerwca 2011.
Na 4 czerwca nie wolno uznać tegorocznej edycji tej innej nagrody za pominiętą
wyłącznie dlatego, że jeszcze jej nie przyznano. Statystyczna kwalifikacja meczów
tej nagrody nadal wymaga osobnego sprawdzenia.

## Potwierdzony błąd naszej pierwszej poprawki

Wcześniejsza korekta rozwiązała odwrócone daty końca wynikające z układu indeksów
etapów. Nie zapewniła jednak poprawnego przyznawania nagród. Ta szersza akceptacja
nigdy nie została potwierdzona; poniższy wynik uściśla i zastępuje ocenę samej korekty.

Natywny AWARD_MANAGER `7870D0` dla nagrody okresu 4 sprawdza dokładną równość daty
bieżącego dnia z końcem okresu. Przed przyznaniem wymaga także pozytywnej bramki
`783820`, która sprawdza zakończenie rozgrywek i datę końca. Jeśli rozgrywki nie są
jeszcze gotowe, natywny kod pod `7874AD` wykonuje:

```text
push 1
lea ecx,[esi+1C]  ; DATE końca w AWARD_DATA
call F4AD50       ; przesunięcie daty o dzień
```

Surowe 10 bajtów: `6a018d4e1ce899387c00`. Getter `5C77A0` kopiuje właśnie DATE+1C.
To uprawnione odroczenie daje grze możliwość ponowienia wyboru po rozegraniu finału.

Nasz stary `award_period_repair` wykonywany przed każdym natywnym obiegiem wymuszał
ponownie dokładny dzień finału, również gdy silnik zdążył już przesunąć datę naprzód.
W aktywnym logu jest konkretny dowód: 2026-12-01T13:30:13Z, cztery UID150934–150937,
koniec **2011/145 → 2011/144**, czyli **26 → 25 maja**. Następnego dnia data bieżąca
przestaje pasować do cofniętego terminu i wybór może zostać pominięty.

To potwierdzony błąd pierwszej korekty, nie ogólna diagnoza każdej historycznej nagrody.
Nie ustalono jeszcze dokładnego mechanizmu tworzenia wszystkich braków z wcześniejszego
2009/10 ani tego, czy jego natywne statystyki nadal pozwalają odtworzyć laureatów.

## Nowa poprawka i wykonane kontrole

Osobna kopia `runs/ucl-awards-deferral-20261201-a/PlayerAwardPeriod.c` zachowuje
prawidłowe przesunięcie końca na dzień finału lub później w tym samym roku.
Naprawia tylko wcześniejszy koniec; nie cofa natywnego odroczenia. Nieoczekiwany
dalszy rok odrzuca bez wymyślania daty. Kandydatów, statystyk i historii nie edytuje.

- 56 nowych kontroli x86 uruchamia rzeczywisty stary i poprawiony rdzeń oraz skopiowany
  fragment natywnego odroczenia. Stary kod odtwarza cofnięcie, nowy zachowuje kolejne
  odroczenia i stan po technicznym odtworzeniu danych. Getter finału i arytmetyka DATE
  w tej próbie są kontrolowanymi zamiennikami; nie jest to wykonywanie FM.
- 31 poprzednich kontroli okresów nagród nadal przechodzi na nowym rdzeniu.
- 25 kontroli rzeczywistego kodu instalatora/trampoline przechodzi poza FM, w tym
  zachowanie przesuniętej daty, jedno wywołanie oryginalnego handlera i poprawne ABI.
  Dwie próby kolidowały z zajętymi stronami własnego procesu; zachowano logi.
  Końcowy własny wariant diagnostyczny przeszedł wszystkie 25 kontroli. Niczego
  nie wstrzykiwano do otwartej gry i nie zwalniano obcych stron pamięci.
- Pełny moduł zbudowano jako osobny kandydat. Niezmieniony kontroler przeszedł z nim
  83 kontrole wypłat etapów, 1150 zakresu i fallbacków, 2115 cyklu finansowego oraz
  istniejące kontrole zatwierdzonej polityki, pięć scenariuszy zarządzanych pieniędzy
  i czternaście barier zapisu/wczytania.

Nowa DLL SHA256:
`f797bd1b94937973c746aead2025a0d34e9867ef7a57cced6dd7f99aaba9cdb2`.
Kontroler pozostaje `95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148`.
EXE gry: `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

To **kandydat modułu**, nie przygotowana/otwarta nowa paczka launchera. Aktywna DLL,
otwarta kariera, bazy i zapisy użytkownika pozostają niezmienione. Nie ma jeszcze
potwierdzenia wyłonienia poprawnych laureatów w grze po tej zmianie.

## Wznowienie

1. Przygotować oddzielną kompletną paczkę z manifestami i potwierdzoną zgodnością
   istniejącego zapisu/companion; nie podmieniać DLL w aktywnym launcherze.
2. Na kopii checkpointu **sprzed finału i terminu nagrody** sprawdzić w FM odroczenie,
   następny obieg oraz faktyczny wpis laureatów. Obecny 4 czerwca jest już po terminie;
   sam poprawiony warunek nie przywróci automatycznie pominiętego wyboru.
3. Zweryfikować pełny zakres spotkań/statystyk. Widoczne 3–5 występów dawnych laureatów
   jest osobną wskazówką; nie uznawać naprawy terminu za dowód właściwego liczenia
   fazy ligowej/pucharowej ani kwalifikacji do ogólnego Europejskiego Złotego Buta.
4. Oddzielnie zbadać odzyskanie brakującego sezonu 2009/10 z właściwych danych.
   Nie wpisywać wymyślonych zwycięzców ani nie używać aktualnych statystyk w jego miejsce.

Dowody: `FM08-Database-Workbench/runs/ucl-awards-deferral-20261201-a/`, w szczególności
`RESULT.json` (pierwszy etap rdzenia), `checks.log`, `original-core.checks.log`,
`hook-diagnostic.checks.log`, `native-period-candidate-a/BUILD.json`,
`pair-checks-a/RESULT.json` i końcowy `DELIVERY.json`.
Odczyt gry: `ucl-awards-audit-20261201-a/runtime-20261201T134958896466Z/RESULT.json`.


### Zapis E po drugim cyklu

Uzytkownik potwierdzil trzy nowe historie: LM 2008/09 (Zloty But i Najlepszy Pilkarz) oraz ogolny Europejski Zloty But 2009. Zapis UEFA_AWARDS_SMALL_E.fm zostal sprawdzony zgodnym czytnikiem: oba sezony sa kompletne, 503 + 502 = 1005 potwierdzen wyplat. Plik gry i odpowiadajacy mu plik UEFA zostaly zachowane bajtowo w small-e-save-check-20261201-a/preserved, poniewaz automatyczne zapisy wczesniej nadpisaly D. Ponowne wczytanie E i sprawdzenie historii pozostaje nastepnym testem. Archiwum finansowe samo nie dowodzi zachowania indywidualnych nagrod.

Uzytkownik potwierdzil po prosbie o ponowne wczytanie E: "nagordy dzialaja". Drugi kolejny cykl publikacji i zachowania nagrod po wczytaniu potwierdzony. Nie oznacza to odtworzenia dawniej brakujacego 2009/10 ani rozstrzygniecia zakresu kwalifikacji. Dowod: E_RELOAD_USER_AWARDS_PASS.json.


## Two-year holiday readback - 2 December2026

User reported June;passive FM476 capture confirms6June2011. Native cup season2010 with UCL1205/UEL1112/Conference2005 current stat tuples;actual trophy verification in ownerjournal confirms all3finals. UCL award periods end26May2011,generalGoldenBoot period ends5June2011. These counters/dates are NOT historical-laureate proof. Asked userUIcheck BOTH2009/10+2010/11 entries for UCLGoldenBoot/BestPlayer andgeneral2010+2011;awaitresponse. No nativehistorygetter invoked.

Same26club targets resolve as seniorfirst/type0;2009->2011 Sabah9715->9960,Iberia8656->9161,Riga9412->9850,Atert6047->8205,Juventus8490->9825. Different sporting paths matter;no newrootcause orclampclaim. CurrentE was overwritten by FM autosave:7b71f444197cbf6be1836883de075d73db49c67b1e8e5f46fb069b33b4bc3a6b,matchedcompanionexists;original2009E is stillpreserved under earlier small-e-save-check/preserved. Do not label autoE as6June2011 manualcheckpoint;save date notdecoded. Evidence release-awards-reputation-20261202-a/{JUNE2011_CAPTURE,REPUTATION_AFTER_TWO_YEARS}.json and runtime-stats/reputation20261202T083509 captures. No game/source/package writes.


## Club reputation priority native writer map - 2 December2026

User cleared old paused application goal and explicitly requested new highestprioritycontinuous reputationanalysis goal;formalgoal now ACTIVE. Earlier toolingscope remains preserved/incomplete,not markedcomplete. OriginalEXE157f/R5sourcehashes+Capstone:31selectedword+70instruction-boundary candidates(6selfchecks),notallTEAMproof. ExactC9CFA0wordsetter RET4;CLUBdeltaC61080 uses C708C0kind0/2+native1..10000bound,absoluteC5EA60.30verifieddirectcallboundaries across5targets;784A70hasAA5E60caller,7E23B0publishesrecordvalue, D734C0calibration hasD6A7C0caller. No dynamic execution-count proof.

Passive26currenttargets confirm all19newRaw54=Raw5C=0/byte60=0. HoweverD734C0 first gate(vtable88=D6D140) requiressettings64nonnull andCompE9in0/1/14. ActualJune2011UCL21/UEL22/CF22 meanFALSE. Do notblameD734C0justfromitsformula;otherobjects/historypending. Source/native/field evidence in runs/club-reputation-priority-20261202-a;newdoc UEFA_REPUTATION_NATIVE_WRITERS_20261202.md mirrored. NoJava/gamewrites/nativecalls/newhooks/DBchanges. NEXT exactpostmatchsetter/caller+firstday capture,temporaryplayers;Fsaveasked/pending,noautomaticreload/restart. Userawardreplyconfirmsawards withunspecifiedPlayerOfYear2011exception;do notassume calendaridentity/due date. RootcauseOPEN.
