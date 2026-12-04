# Stan launchera ? koniec sesji 29 listopada 2026

Sesja zako?czona na pro?b? u?ytkownika. Cel ci?g?y zostaje wstrzymany, nie uko?czony. Nie zamykano FM ani launchera. Nie publikowano wydania ani nie wykonywano merge. Kandydat rozwojowy X53 RC4 korzysta z pary baz TEST_X54 / TEST_X54EXT. R23 pozostaje wcze?niejsz? kompilacj? rozwojow?; publicznego numeru przysz?ego wydania nie ustalono.

## Funkcje i interfejs

Przebudowana nawigacja obejmuje Ustawienia, Grafik?, Sk?rki, Funkcje i Spo?eczno??. Dost?pne s? motywy jasny/ciemny, polski/angielski, grupowe ustawianie zmian i ?awki, op??nienie starzenia, panele zawodnik?w, reakcje na rozmowy, dynamiczna reputacja lig oraz dotychczasowy dynamiczny potencja?. Reakcje testowano tak?e po zmianach zawodnik?w i po rozmowie w przerwie. Kompatybilny INI zachowuje stare ustawienia, nieznane klucze i komentarze; zapis odbywa si? przy GRAJ i zamkni?ciu. Start nie pokazuje rutynowego podsumowania.

Instalacja paneli odbywa si? wy??cznie w Sk?rki > Podstawowe. Obs?ugiwane s? Base, Steklo i Steklo Black Ext w wariantach lewym/prawym. Zaawansowane zawiera instrukcje integracji. Noche/NocheExt pozostaje poza wsparciem.

## UEFA

Jeden prze??cznik obejmuje LM, LE i Konferencj?. Zintegrowano pe?ne kwalifikacje i przep?ywy, fazy ligowe po 36 klub?w, drabinki, wyniki krajowe, puchary krajowe, obro?c?w trofe?w, EPS oraz wsp??czynniki. Premie wsp??czesne i model TV 50/50 korzystaj? z wersjonowanych zasad i utrwalonych potwierdze? wyp?at. Towarzysz?cy .uefa jest kompresowany i sprawdzany przy zapisie/wczytaniu.

Dzia?aj? archiwa poprzednich sezon?w, nazwy i kolejno?? faz, zielone/???te pola awansu, zasady lig, rzeczywiste przydzia?y w panelu wsp??czynnik?w i podsumowaniach oraz historia trofe?w/Superpuchar. Intertoto ukryto w trybie nowego modu?u. ON pokazuje tylko jawnie zgodne EXT; OFF ukrywa bazy modern-only i zachowuje pozosta?? natywn? list?. Liczne testy wielosezonowe i r??nych dat startu przesz?y; nie stanowi to dowodu pe?nej zgodno?ci ka?dej kombinacji lig. Szeroki test ze wszystkimi ligami nadal wymaga doko?czenia po ostatnich poprawkach.

## Juniorzy i finanse baz

Opcjonalna korekta corocznego klubowego naboru przesz?a integracj? CLASSIC i EXT oraz zapis/wczytanie. EXT: 401 junior?w, 229 korekt; CLASSIC: 419 junior?w, 258 korekt. CA i PA zachowano. Dla wielopozycyjnych losowana jest jedna naturalna pozycja. Rozk?ad PA FM08 zostaje bez zmian. Istniej?cy Dynamic PA zachowuje odr?bne znaczenie.

Sponsorzy obejmuj? dwa najwy?sze poziomy o?miu kraj?w. Odczyt obu wariant?w po SI obejmuje po 306 rodzin finansowych i 506 um?w. Wyp?aty/odnowienia sprawdzano w pr?bce 10 klub?w, nie we wszystkich klubach. U?ytkownik od?o?y? zmiany decyzji AI. Pozwolenia na prac? pozostaj? poza nast?pnym wydaniem.

## Podgl?d 3D ? eksperymentalny

WebGL odtwarza dane meczu FM, nie zast?puje jego oblicze? sportowych. S? modele szkieletowe, bramkarze, s?dzia, bramki/siatki, nazwy graczy, wynik, zdarzenia, du?e komunikaty i oryginalny przechwycony komentarz. UI ma PL dla polskiego FM, EN dla pozosta?ych j?zyk?w; komentarz pozostaje w j?zyku gry.

Kamera ma zoom do 800%, obr?t prawym/?rodkowym przyciskiem, przesuwanie, p?ynne ?ledzenie pi?ki. Dodano natywne g??wne kolory dru?yn do koszulek; spodenki pozostaj? neutralne do znalezienia potwierdzonego ?r?d?a. Nie jest to jeszcze odczyt kompletnego aktualnie wybranego stroju. Rozszerzono chwyty, wykopy, podania, strza?y, g??wki, auty, ruch i celebracje. Pi?ka w r?kach i wyg?adzenie lotu przesz?y kontrolowane testy; wizualny odbi?r najnowszej wersji w FM pozostaje do wykonania. Biblioteka 293 animacji nie oznacza 293 w pe?ni powi?zanych akcji.

U?ytkownik potwierdzi? wyra?n? popraw? wydajno?ci. Ograniczono odczyty, przeliczanie szkielet?w i renderowanie; ukryty widok nie odpytuje meczu. Nadal potrzebne s? d?u?sze testy p?ynno?ci.

## Zabezpieczenia i paczka do nast?pnej pr?by

Przygotowano osobn? paczk? FM08-Extended-Launcher-X53-RC4-X54-ViewerSafe. Kompilacja bez ostrze?e?/b??d?w; kontrola produkcyjnego manifestu UEFA, zasob?w, brakuj?cych zasob?w, Pythona i pi?ciu przypadk?w trybu okna przesz?a. Dodano instrukcje wymaga? PL/EN, przycisk ich sprawdzenia, obs?ug? braku WebGL/utraty kontekstu i ograniczone ponowienia b??d?w czytnika. Brak WebGL i utrata kontekstu przesz?y izolowane pr?by przegl?darkowe. Nowa paczka nie zosta?a jeszcze uruchomiona z FM przez u?ytkownika.

Podgl?d jest ograniczony do zwyk?ego okna lub borderless potwierdzonego przez launcher i rzeczywisty styl okna. Rozpoznanie ka?dej mo?liwej zmiany exclusive fullscreen w tym samym procesie nie jest dowiedzione. Zaakceptowana nak?adka z przyciskiem 3D przypi?tym do FM jest projektem do wdro?enia, nie gotow? funkcj?.

Osobna poprawka natywnego b??du transferu Westona przesz?a 2000 wywo?a? x86 i pr?b? FM przez wcze?niejsze daty awarii do 18 lipca 2008. Bez licznika ga??zi nie dowiedziono wykonania konkretnej ?cie?ki null. Nie oznacza to usuni?cia wszystkich awarii gry.

## Wznowienie

1. Wdro?y? zaakceptowan? nak?adk? 3D, korzystaj?c z tej samej obs?ugi co launcher. Ukrywa? przy minimalizacji i niew?a?ciwym trybie okna.
2. Przy wygodnym dla u?ytkownika restarcie przetestowa? now? paczk? ViewerSafe z istniej?c? karier?. Nie zast?powa? plik?w uruchomionego launchera.
3. Odebra? wizualnie najnowsze animacje, pi?k? w r?kach, lot, komunikaty i kolory; sprawdzi? zachowanie po zamkni?ciu podgl?du, zapisie/wczytaniu i brak spowolnie? FM.
4. Doko?czy? szeroki test kariery, zamrozi? zakres wydania i przygotowa? ko?cow? paczk?/changelog. Bez nowych zmian rozk?adu PA, pozwole? ani AI w tym wydaniu.

Szczeg??owe dowody: WEBGL_VIEWER_CONTINUATION_20261129.md, FOUR_FEATURES_PROGRESS_20261126.md, ENGINE_MAP.md i dane MATCH_ENGINE_3D_20261123/pkm_playback_29.
