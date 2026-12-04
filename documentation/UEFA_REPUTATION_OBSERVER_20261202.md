# Obserwacja zmian reputacji klub?w ? 2 grudnia 2026

Aktywny cel ma najwy?szy priorytet. Przyczyna nadmiernego wzrostu reputacji nadal nie jest udowodniona. Nie zmieniono reputacji, ?r?de? baz ani polityki nagr?d.

## Zabezpieczony punkt powrotu

U?ytkownik zapisa? UEFA_AWARDS_SMALL_F.fm na 6 czerwca 2011. Dopasowany odczyt przez kontroler 95fd57fb potwierdzi? karier? 354df429-7e6e-4c99-bc24-01b5fbed5616, sezon 2010, sekwencj? 164 i watermark 3878. Cztery kompletne archiwa finansowe maj? 503 + 502 + 505 + 504 = 2014 potwierdze? wyp?at. To nie jest dow?d kompletu historii nagr?d indywidualnych. Potwierdzenie u?ytkownika o nagrodach nadal zawiera nierozstrzygni?ty wyj?tek ?pi?karze roku 2011?.

FM SHA256: 0614635d5c14f34c7b03bdb8854992009d79f6ae8f1ea3fc4723bbd0a30cd7e3. Plik i dopasowany .uefa zachowano bajtowo w runs/club-reputation-priority-20261202-a/F_SAVE_CHECK/preserved. Oryginalny zapis A z 7 lipca 2007 pozostaje punktem rozpocz?cia pomiaru reputacji.

## Co obserwujemy

Oryginalny setter C9CFA0 ma dok?adnie 12 bajt?w: `66 8b 44 24 04 66 89 41 70 c2 04 00`. Argument word trafia do TEAM+0x70, a funkcja zdejmuje cztery bajty argumentu. Prywatne wej?cie zast?puje tylko pierwsze pi?? bajt?w; odtwarza `mov ax,[esp+4]` i wraca do oryginalnego zapisu oraz RET4. Przechowuje rejestry, EFLAGS/DF, x87/MMX/SSE/MXCSR i Win32 LastError.

Zdarzenie zawiera dat?, generacj? wczytania, w?tek, adres powrotu wywo?uj?cej funkcji, wska?nik TEAM, UID z typowanego pola TEAM, rodzaj TEAM, star? reputacj?, ??dany word, pe?ny argument i ograniczony surowy fragment stosu. Wska?nik oraz UID nie zast?puj? p??niejszego potwierdzenia to?samo?ci w rejestrze ?wiata. Fragment stosu nie jest odtworzonym ?a?cuchem wywo?a?.

**To pr?ba wej?cia do settera, nie potwierdzenie uko?czenia nast?puj?cego zapisu.** Zako?czenie operacji i p??niejsz? warto?? trzeba sprawdzi? w stabilnym odczycie. Inne bezpo?rednie zapisy/aliasy/kopiowanie blokowe poza C9CFA0 nie s? obj?te pomiarem.

Bufor ma sta?e 8192 zdarzenia, 92 bajty na zdarzenie, ca?o?? 753700 bajt?w. Nowy kod nie alokuje pami?ci ani nie zapisuje plik?w podczas wywo?ania. Nie wywo?uje funkcji silnika ani generatora losowego. Blokada jest nieblokuj?ca; utracone pr?by i nadpisane wpisy s? jawnie raportowane. Pomiar z utratami nie dowodzi kompletnej liczby wywo?a?.

## Ograniczony cykl ?ycia

Prywatna wersja dopuszcza tylko pierwsze zako?czone wczytanie EXT: generacja 1, faza 7, active=0, z kontrol? przed i po odczycie. Nie obserwuje tworzenia nowej kariery ani operacji w trakcie odtwarzania archiwum. Drugie wczytanie w tym samym procesie jest odrzucane diagnostycznie; aby ponowi? pr?b?, trzeba uruchomi? ?wie?y proces. Nie prze??cza? kariery w tej pr?bie.

SEH obejmuje wy??cznie nowe odczyty obserwatora. Oryginalny zapis wykonuje si? poza nim: jego b??dy nie s? po?ykane. Kod nie naprawia ani nie ogranicza reputacji. Instalacja dopuszczona wy??cznie przez istniej?cy host prywatnego startu z kontrol? SHA EXE i przed wej?ciem gry. Nie instalowa? w dzia?aj?cym FM.

## Sprawdzenia poza FM

- Oryginalny obraz EXE 157f484b jest sprawdzony przez SHA i bajty settera. Preflight odrzuca modyfikacj? ka?dego z 12 bajt?w, niew?a?ciwy obraz oraz rozmiar.
- Ko?cowa pr?ba x86 `reputation-observer-owned-x86-20261202-f` wykona?a 6720 kontroli. Testuje zachowanie rejestr?w i FXSAVE, RET4, g?rne EAX, trzy r??ne argumenty word, stan wy??czony/nieprawid?owy/null, odmow? podczas wczytywania, blokad?, przepe?nienie licznika i obieg bufora. Cztery w?tki wykona?y 8000 pr?b: 6416 zapisanych zdarze? i 1584 jawne busy drops. To test sztucznego obci??enia, nie benchmark FM ani obietnica braku utrat.
- B??dny wska?nik wywo?uje taki sam natywny ACCESS_VIOLATION jak oryginalny setter; obserwator zwalnia swoj? blokad?.
- Dekoder: 10 test?w, w tym obieg bufora, niezgodna generacja, urwany rekord, utraty i z?y argument.
- Pe?na para nowego DLL z niezmienionym kontrolerem: 83 kontrole etap?w, 1150 zakres?w i 2115 finans?w oraz dotychczasowe zarz?dzane kontrole polityki i zapisu/wczytania. S? to pr?by w?asne poza FM.
- Rzeczywisty parser GUI zaakceptowa? osobn? paczk?, dane startowe dw?ch sezon?w i polityk? finans?w. Oryginalna paczka AwardsDeferralFix pozosta?a niezmieniona.

## Paczka i nast?pny krok

Osobna kopia: `Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/FM08-Extended-Launcher-X54-ReputationObserver/FmLauncher.exe`. Native SHA 51e20c2374a61bc0881245eab59426641839ca1084938e07ad2b026a6fed16e6; kontroler bez zmian 95fd57fb88488ff65c348e688a2e5f3975372e0224746b6a032b6cf172a56148. ?wiat, regu?y, nasiona, EXE, bazy i format .uefa bez zmian.

U?ytkownik potwierdzi? zamkni?cie FM i launchera. Nowy launcher otwarto jako PID8868; poproszono o GRAJ i pierwsze wczytanie A, bez urlopu ani zapisu. Potwierdzenie dzia?ania hooka oraz pr?bka na rzeczywistym FM s? jeszcze wymagane. Nie uznawa? tej paczki za napraw? reputacji.

Po wczytaniu: potwierdzi? pakiet i rozga??zienie C9CFA0, puste lub wyja?nione liczniki, w?a?ciw? karier? i reputacje pocz?tkowe. Nast?pnie kr?tki uzgodniony przebieg, ograniczone odczyty bufora oraz potwierdzenie pierwszej rzeczywistej zmiany. Dopiero wtedy odtwarza? formu?? odpowiedzialnego wywo?ania i ocenia? zmian? zasad.

## Dowody

W `FM08-Database-Workbench/runs`: `club-reputation-priority-20261202-a/F_SAVE_CHECK`, `reputation-observer-owned-x86-20261202-f`, `reputation-observer-native-20261202-a`, `reputation-observer-checks-20261202-a`.

D734C0 nadal jest tylko tropem: jego wirtualny warunek wej?cia jest fa?szywy dla obecnych obiekt?w trzech puchar?w. 784A70 jest wywo?ywane ze ?cie?ki AA5E60 obs?uguj?cej trzy wybrane kluby; bez dowodu nie nazywa? tej ?cie?ki zwyk?ym rozliczeniem ka?dego meczu. 7E23B0 publikuje word z rekordu +0x192, lecz producent warto?ci i rzeczywista liczba wywo?a? pozostaj? do ustalenia.

## Uzupe?nienie po rzeczywistym uruchomieniu

FM14860 potwierdzi? zainstalowan? ga??? C9CFA0 do modu?u o oczekiwanym SHA oraz generacj?1 z zerowymi licznikami. Wczytany plik A by? jednak ju? nadpisany i pochodzi? z 2 maja 2008 (reputacje podniesione). Nie traktujemy tego odczytu jako pocz?tku kariery.

W pliku TESTF.fm odnaleziono wcze?niejszy stan TEJ SAMEJ kariery: 7 lipca 2007, sekwencja3/watermark5, brak lat finansowych. Dopasowanie FM/.uefa potwierdzi? rzeczywisty kontroler. Zachowano oba pliki i przygotowano byteexact kopi? UEFA_REPUTATION_BASELINE_A.fm; tak?e nowa nazwa przesz?a dopasowany odczyt. SHA FM 181ddb41628cfd1775f16898feae592976716a6562658f2b326da369e884a665. Poproszono o zamkni?cie wy??cznie FM bez zapisu, aby w ?wie?ym procesie wczyta? w?a?nie t? kopi?. Nie zmieniono starego A ani TESTF, a F pozostaje zabezpieczony. Dowody: BASELINE_RECOVERY.json, TESTF_CHECK, BASELINE_COPY_CHECK, observer-live-start-a/DELIVERY.json.

## W?a?ciwy punkt pomiaru potwierdzony

Po potwierdzonym zamkni?ciu poprzedniej pr?by uruchomiono FM11976 z tego samego launchera. Odzyskany BASELINE_A wczytany przez u?ytkownika ma rzeczywi?cie dat? 7 lipca 2007. Wszystkie 26 odczytanych senior?w maj? reputacje identyczne ze sprawdzonymi ?r?d?ami, w tym 19 nowych/przygotowanych klub?w. Obserwator: generacja1, count0/drops0/refused0. Poproszono o kr?tki urlop do 14 lipca bez zapisywania i ponownego wczytywania. Dow?d RECOVERED_BASELINE_LIVE_PASS.json wi??e oba rzeczywiste odczyty.

Uzupe?niono statyczn? map? o procesy podium pucharowego 868990/8699D0/86A1A0. Bajty x87 i odczytane sta?e pokazuj? w ?cie?ce klubowego zwyci?zcy formu?? `125 * reputacja_pucharu + 0.75 * stara_reputacja`, pod warunkiem ni?szej reputacji ni? 500*reputacja_pucharu. To zwyk?a natywna nagroda za sukces; nie dowodzi b??du bez ustalenia, czy i kiedy nasz kalendarz wywo?uje j? dla rund kwalifikacyjnych. Nie wolno myli? konwersji 112F26C z losowaniem ani zast?powa? formu?y pseudokodem bez FPU. Nowe dowody CUP_REPUTATION_STATIC.json, CUP_REPUTATION_RAW.asm i CUP_REPUTATION_CONSTANTS.json s? statyczne, nie stanowi? jeszcze ?ladu wykonania.

## Pierwszy tydzie? kariery ? rzeczywisty wynik

Na 14 lipca 2007 zapisano 99 wej?? do settera: 86 z 7E245B i 13 z C5EA7B. Brak nadpisanych zdarze?, odm?w i busy drops. Dla wszystkich 26 kontrolowanych to?samo?ci wska?nik TEAM, kolejne stare/nowe warto?ci i ko?cowy odczyt pasywny s? zgodne. Sabah zmieni? si? z 4500 do 4497, Elimai z 4000 do 4003, Atert Bissen z 2000 do 2001. Najwi?ksza bezwzgl?dna r??nica w ca?ej pr?bce to 14. Nadmierny wzrost jeszcze nie wyst?pi?.

Nie stwierdzono wykonania D734C0 ani udowodnionej nagrody podium. 13 wej?? przez C5EA7B nie oznacza 13 wygranych rund: ich stos zawiera m.in. 8E6021/8E6099, a wi?kszo?? nie zmienia warto?ci. Nie wolno zast?powa? ?ladu wywo?ania sam? hipotez?. Dow?d JUL14_CHANGE_CHAIN_PASS.json wi??e licznik, pe?ne zdarzenia i dwa odczyty 26 klub?w. Kolejny zlecony u?ytkownikowi krok: 21 lipca 2007, pauza, bez zapisu i bez ponownego wczytywania.

## Rozr??nienie rzeczywistych wywo?a? pierwszego tygodnia

Oryginalny C5EA60 ma dwa zapisane rejestry (ESI/EDI), argument word na stosie i RET4. Dla jego dw?ch miejsc wywo?ania C9CFA0 ustalono z bajt?w, ?e surowy slot stosu numer4 jest adresem powrotu do wywo?uj?cej funkcji C5EA60. Zweryfikowano r?wnie? instrukcj? CALL pod adresem powrotu minus5. Nie jest to og?lny unwinder.

Wszystkie 13 takich wej?? z pierwszego tygodnia pochodzi z 8E5A70 (adresy powrotu 8E6021 lub 8E6099), a nie z natywnej funkcji nagrody pucharowej 868990. Pozosta?e 86 zapis?w wesz?o bezpo?rednio z 7E23B0. Raport C5EA60_CALLER_FRAME_PASS.json zachowuje oryginalne bajty, wszystkie 13 powi?za? oraz sumy wej??. Zapis do reputacji jako taki nie oznacza otrzymania nagrody za wygranie pucharu.

Statycznie doprecyzowano te? drog? nagrody podium: E169F0 ? E14FB0 ? 868990/8699D0/86A1A0. E14FB0 ma osobne warunki miejsca/rangi i wirtualnego typu rozgrywek; sama obecno?? tej ?cie?ki nie dowodzi wykonania dla naszych kwalifikacji. Nast?pny krok nadal wymaga zako?czenia rewan??w w tej samej pr?bie.
