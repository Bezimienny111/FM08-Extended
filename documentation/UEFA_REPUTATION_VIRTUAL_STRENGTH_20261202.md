## Match-side reputation input proved outside FM - 2 December2026

Original 6D8D20 home slice6D90E7..6D9155 and away6D91BD..6D9237 run in owned x86 storage with exact original D8FE80 TEAM getter and402E90 first-team getter. Only original relative CALL addresses are relocated;the final club-list callback returns an owned first-team object. 20,902cases/83,627checks PASS:all reputations0..10000 for each first-team side,plus signed-short edge cases for types1/2 and parent values. For TEAM.type0,match-side+28 receives TEAM+70 exactly. Nonzero types use max(own reputation,trunc(parent-first-team reputation/4));signed truncation and the original branch/callback multiplicity are verified. Only side+28 differs from the poisoned side image;both TEAM images remain exact. No RNG or FM call/write.

Static exact-PE consumer slices separately bind GAME_MATCH6D4E40 calls to B54570 at6D4E99/6D4EA4. B54570 reads both match sides+28 atB5460C/B54611 and compares a difference1750. Together with the already pinned GAME_MATCH+14 quick callback, this establishes a direct reputation input to quick-simulation calculations,not merely indirect virtual-player strength. It does NOT replay the complete simulator,prove the mode/lineup of a specific completed fixture,or attribute its score solely to reputation. No simulator/reputation/source values were changed.

Evidence:runs/reputation-match-reputation-input-20261202-a/{RESULT,RAW}.json,checks.log;reputation_match_input_checks.py and MatchReputationInputChecks.c. Initial consumer-slice boundary mistake refused BEFORE output/native execution and is retained under reputation-match-input-preflight-refusal-20261202-a;corrected boundaries were independently disassembled from original function entries. Existing virtual-materialization arithmetic820088checks and roster/quick-routing17208checks remain scoped;no stale rotating-cache CA assigned.

Current goal ACTIVE/incomplete. ProtectedF788credits and second actual completedseason1004credits are already verified;G save remains PENDING at last filesystem check. Do not infer this latest F user reply confirms G. FM25464/launcher8976 remain unchanged;QueryTrace sibling is prepared but NOT opened. Await protected/matchedG then explicit user closure before any new diagnostic process. Five annual root-count metadata corrections and actual production lifecycle/hold integration remain pending;no old-career migration or global reputation clamp.

# Reputacja a umiej?tno?ci graczy wirtualnych ? 2 grudnia 2026

Potwierdzony b??d premii reputacji w eliminacjach ma potencjalny dalszy skutek sportowy: natywna materializacja VIRTUAL_PLAYER odczytuje reputacj? pierwszego zespo?u klubu. Nie obni?ono ?adnej zatwierdzonej reputacji ani nie zmieniono generatora.

## Dow?d wykonania oryginalnej arytmetyki

Z oryginalnego EXE157f484b... odtworzono w osobnym procesie testowym bloki90DE1C?90DE32,90DE54?90DE9E oraz90E0F4?90E134 z90D7A0. Wykonano r?wnie? ca?y oryginalny helper konwersji x87 112F26C?112F2E1. Zmienione s? wy??cznie adresy dw?ch niezmienionych sta?ych w pami?ci testu oraz relatywny CALL do skopiowanego helpera. Nie wywo?ywano FM ani jego RNG.

820088 kontroli przesz?o dla reputacji0?10000,obu warto?ci ga??zi BL i40 mo?liwych wynik?w p??niejszego losowania. W badanym fragmencie:

- a = trunc(R/40) -30;
- t = oryginalna konwersja x87(R*0.014+30),z dok?adnymi sta?ymi binarnymi EXE;
- b = max(a,trunc((a+t)/2));
- w ga??zi BL=1 b przechodzi przez min(trunc(b/2),80);
- p??niej dochodzi wynik losowania0?39 minus20;
- ponad150 nadwy?ka jest dzielona przez3;nast?puje ograniczenie1?200.

Otaczaj?cy kod mo?e jeszcze miesza? wynik z presti?em rozgrywek,uwzgl?dnia? typ zespo?u i flagi wieku/roli albo korzysta? z szablonu atrybut?w. Tych kontekst?w NIE wykonuje ten test. Oryginalny ko?cowy zapis w ga??zi BL=0 trafia do PLAYER+14(CA);osobno potwierdzone s? natywne settery CA/PA. Przyk?ady poni?ej s? warunkowe: bez dodatkowego mieszania z rozgrywkami i innych redukcji.

|Reputacja|Podstawa b,BL=0|Zakres po losowaniu i kompresji|
|---:|---:|---:|
|2000|39|19?58|
|4000|78|58?97|
|4500|87|67?106|
|5500|107|87?126|
|9899|217|165?178|
|9979|219|166?179|

To mocny dow?d mechanizmu sprz??enia reputacji z umiej?tno?ciami wirtualnymi,ale nie dow?d CA konkretnej jedenastki w starej karierze ani pe?nej ?cie?ki uproszczonej symulacji.

## Faktycznie istniej?ce kadry w poprawionej pr?bie

Pasywny odczyt4wrze?nia2007 FM4712 obj??26wybranych pierwszych TEAM. Oryginalny CLUB+98/C68760 potwierdza kr?tk? list? PLAYER/VIRTUAL_PLAYER przy TEAM+B0. Ka?dy element sprawdzono przez RTTI,virtual-base PERSON,UID i relacj? TEAM/CLUB;listy i odczytane bajty by?y stabilne.

Odczyt pokaza?232pe?nych PLAYER oraz346VIRTUAL_PLAYER. Pi?tna?cie nowych klub?w mia?o po23wirtualne osoby i zero pe?nych PLAYER w tej li?cie. Cztery inne przygotowane kluby mia?y pust? list?. Jeden dodatkowy wirtualny rekord nale?a? do Benfiki. Nie wolno uto?samia? tych liczb z jedenastkami faktycznie wybranymi do meczu.

Wszystkie346wska?nik?w cache wskazywa?y ju? na ponownie u?yte obiekty rotuj?cej puli:UID pe?nego obiektu r??ni? si? od UID reprezentacji wirtualnej. Dlatego nie przypisano im cudzego CA i nie raportowano rzekomych aktualnych umiej?tno?ci. Czytnik nie uruchamia materializacji,nie losuje i nie zapisuje do FM. Pierwsza pr?ba odczytu oczekiwa?a7lipca,ale urlop zd??y? doj?? do wrze?nia;kontrola daty poprawnie odm?wi?a przed utworzeniem raportu.

## Co pozostaje do sprawdzenia

Rzeczywista si?a wirtualnych graczy w wybranym meczu wymaga odczytu jeszcze zgodnego cache albo osobnej obserwacji materializacji uzgodnionej dla ?wie?ego procesu. Nie uruchomiono takiej nowej pr?by. Do zamkni?cia pozostaj? wyb?r pe?nej/uproszczonej symulacji,jej konkretne wej?cia i wyniki oraz wp?yw poprawki po pe?nym sezonie. Nie ma podstaw do zmiany zatwierdzonych reputacji klub?w na podstawie samych wcze?niejszych sukces?w.

Dowody:FM08-Database-Workbench/runs/reputation-virtual-strength-20261202-a/{RESULT,RAW,ACCESSOR_RAW}.json i checks.log;reputation-virtual-rosters-sep04-20261202-a/RESULT.json. Raporty jawnie rozdzielaj? wykonane fragmenty oryginalnego kodu,obserwacje kadr i niepotwierdzon? ?cie?k? meczow?.

## Cold D restored;nonvirtual roster/quick gate proved - 2 December2026

User closed FM4712+launcher26100 and authorized fresh startup. Same Diagnostics package/native1acaae27/controller95/rulesac3b reopened as launcher8976/FM25464. Actual loaded path is UEFA_REPUTATION_DIAG_D.fm,23May2008,modernloadABI5/generation1/phase7/result1/companion1/inactive.26reputations exactly match protected final values;all34KOdefinitions and33semantic rank-cache records match prior native capture. The cache's unspecified padding bytes are NOT sporting identity and were not compared as pointers/data. Qualifying graph is byteexact protected D. Observer has0attempts/refusals/losses during load.

Full8,227,540-byte load-control restore image is EXACT protected D section6. More importantly,current enabled FinancialWorld2 owner equals actual active4;its live8,163,136-byte Finance2 is EXACT saved Finance2,including501paid rows. MSVCx86 offsetof compiled from current actual struct/header establishes owner.finance132,ack136,epoch16560,enabled16568,pending16572;World4.finance64404;load.restore2112. Owner epoch matches held load,enabled1/pending0,all bytes stable on reread. These are passive reads,not export calls or cash transactions. This proves current returned-credit archive preservation,NOT an independent whole-club cash-ledger replay. Original missing compdraw include and mistaken map attribution of COMMON observer symbol are retained in before producers/build logs;correct include root and exact COMMON/export binding fixed diagnostics without relaxing equality checks.

Evidence:runs/reputation-diagnostic-cold-d-20261202-a/{RESULT,restored-world4.bin,current-finance2.bin},native/observer,layout-c and check_cold_d.py. Protected D remains exact. User asked ONEholidayto4July2008,pause/noSave/noReload to test annual rollover and new counts;await result. First-load-only observer must not reload again in this process. No package/runtime/source/reputation changes. Goal ACTIVE/incomplete;old-career stage migration and annual count adapter remain open.

Independent owned x86 proof:17,208checks execute whole original C9EBD0 roster counter on26retained actual roster compositions,original false433B70 and virtual truth thunkD052B0->EF3730,plus4,096AEF770 dispatch-prefix cases. Full PLAYER PERSON+1F4 returnsAL0;VIRTUAL_PLAYER returnsAL1. C9EBD0 caches the excluded virtual count at TEAM+A0 and returns signed low-word roster count minus virtual count;repeat uses cache until invalidated. Thus fifteen retained new-club23virtual/0full rosters each yield0,not23. Original871040 low-word sum<7 comparison at8711AF/target8712ED sets quick flag if that branch is reached;earlier gates can select differently. GAME_MATCH primary150F7C8+14 maps6D4E40. OriginalAEF770 quickprefix performs one slot5 call for each nonzeroquickflag;zero flag pluscompletion-mask0xC returnswithoutworker;zero/clear mask reaches the replaced detailed branch marker. Exactotherbytes preserved. Owned callbacks never simulate goals or callFM.

Evidence:runs/reputation-virtual-match-gate-20261202-a/{RESULT,RAW}.json,checks.log and source pins. This proves count/routing mechanism,NOT which path a specific live fixture used or the full influence on its score. Existing820088original virtual-strength arithmetic checks and rotating-cache UID exclusions remain valid. No stale full-player CA assigned,no materialization or new instrumentation installed.
