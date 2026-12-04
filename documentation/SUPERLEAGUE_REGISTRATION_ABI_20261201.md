# Superliga: rejestracja uczestników i rzeczywiste ABI

Stan: 1 grudnia 2026. **Próba x86 poza FM przeszła; globalne wyłączenie rozgrywek nie jest gotowe.**

Dowód: `FM08-Database-Workbench/runs/SUPERLEAGUE_REGISTRATION_ABI_DELIVERY_20261201.json`.
Pełna próba, logi i odczyt instrukcji: `runs/superleague-registration-x86-20261201-d`.
EXE referencyjny SHA256: `157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d`.

## Co potwierdzono

Oryginalny dyspozytor `D64280` ma 17 bajtów:
`68c84b5f01e896eeffff85c07402ffe0c3`.
Przekazuje literal `_register_teams_for_comps` z `015F4BC8` do `D63120`.
Wynik NULL kończy dyspozytor bez wywołania funkcji obsługi; wynik niezerowy jest celem
skoku `JMP EAX`. To osobna ścieżka od `_create_comp`: tam NULL może uruchomić
konstruktor zastępczy, więc nie oznacza wyłączenia rozgrywek.

Odczyt instrukcji `D63120` potwierdza ECX jako obiekt i jeden argument na stosie;
obie ścieżki kończą się `RET 4`. ECX po powrocie nie jest zachowany jako grupa
rozgrywek. Nie wolno zakładać, że funkcja obsługi dostaje grupę w ECX.

Oryginalny fragment wywołujący `DA17DD..DA17ED` ma również 17 bajtów:
`8a44243084c075098b4c2410e8922afcff`.
Przy zerowym bajcie pierwszego argumentu stosowego ładuje grupę z lokalnej zmiennej
do ECX i wywołuje `D64280`; przy bajcie niezerowym pomija wywołanie.
Funkcja nadrzędna `DA12F0` kończy się `RET 8` i zachowuje wejściowy ECX.
Sygnatura z dekompilatora z jednym parametrem `fastcall` nie opisuje pełnego ABI.
**Znaczenie tej flagi pozostaje niepotwierdzone** — nie nazywamy jej jeszcze trybem
wczytywania ani tworzenia kariery. Sam filtr rejestracji nie obejmuje wszystkich faz.

## Kod i walidacja

- `superleague_registration.py`: odczyt dokładnego EXE i wskazanych instrukcji,
  przypięcie hashy narzędzi/źródeł, kompilacja oraz uruchomienie własnego procesu x86.
- `native/SuperleagueRegistration.c/.h`: filtr niezmiennej mapy wskaźników z numerem
  generacji świata. Grupa gospodarza zachowuje wynik natywny; znane pozostałe grupy
  dostają NULL; nieznana grupa lub uszkodzona mapa zwraca REFUSE bez zmiany wyjścia.
  Przy wyłączeniu filtra wynik natywny przechodzi bez wymogu mapy. Inne klucze
  rejestru pozostają poza zakresem. Filtr nie odczytuje pól obiektów natywnych.
- `native/SuperleagueRegistrationChecks.c`: wykonuje skopiowane 17 bajtów dyspozytora
  i 17 bajtów wywołania wyłącznie we własnym procesie. Relokuje trzy operandy adresowe;
  za fragmentem wywołania dopisuje jeden techniczny RET. Natywny resolver zastępuje
  kontrolowana funkcja o zgodnym wejściu/RET4. Nie wykonuje oryginalnego `D63120`
  na sztucznych obiektach.

129 kontroli x86 obejmuje przekazywanie 0/1/3 argumentów, stos i rejestry zachowywane,
flagę 0/1/255, tryb wyłączony, wynik natywny NULL, zakres innych kluczy, błędną generację,
nieznane/puste/powtórzone grupy, brak gospodarza i granice mapy do 512 elementów.
Sześć testów Pythona sprawdza EXE, dokładne operandy i ABI oraz odmowę nadpisania lub
zapisu poza katalogiem prób. Kandydat LAA zmieniony tylko w pamięci również jest odrzucany:
ta dostawa nie wprowadza obsługi LAA. Cztery bezpośrednie próby końcowego EXE odrzucają
skrócone i zmodyfikowane surowe fragmenty przed ich wykonaniem.

Pierwszy log kompilacji `...-a` zachowano: wykrył nieużywane nazwy parametrów assemblera
i porównanie signed/unsigned. Poprawiono odwołania do argumentów, bez wyłączania ostrzeżeń;
końcowa kompilacja korzysta z `/W4 /WX`. Wcześniejsze wyniki `...-b` (79) i `...-c` (123)
pozostają historią, a nie aktualną walidacją zmienionych źródeł.

Polecenie odtwarzające wymaga **nowej** ścieżki wyjścia:

```powershell
python -X utf8 -B FM08-Database-Workbench/superleague_registration.py --game fm.exe --output FM08-Database-Workbench/runs/superleague-registration-NEW
```

## Granice i następne wdrożenie

To nie jest instalator hooków. Nie uruchomiono FM, nie odczytywano pamięci bieżącej
kariery i nie zmieniono EXE, ustawień ani baz. Zweryfikowano niezmienność 41/40 plików
CLASSIC/EXT, ośmiu starych źródeł, 16 ról runtime i macierzy zgodności oraz 45 plików
kopii zapisanej przez użytkownika w SI. Prywatna paczka konwertera C06 i jej osobna
46-plikowa baza nadal przechodzą wcześniejszy weryfikator przygotowanej paczki.

Przed instalacją potrzebne są: rzeczywisty czytnik tożsamości grup, niezmienna mapa
bieżącego świata/generacji, rozpoznanie flagi wywołania oraz kanał zatrzymania próby
przy REFUSE. Techniczny resolver próby zwraca NULL także przy REFUSE, żeby zbadać skok;
**nie wolno kopiować tego jako produkcyjnego sposobu przemilczania błędów**.

Nadal wymagane są wspólna obsługa tworzenia/resetu/wczytywania, zachowanie dyscypliny
i reguł transferowych, wyłączenie kontynentalnego seeding oraz powołań reprezentacji,
wszystkich pozostałych oficjalnych spotkań, a także natywne 5/12/3, wypłaty TV i zapis.
`D69A90` wykonuje także kod transferów i opcjonalnego seeding przy zerowej liczbie COMP;
`D69770` musi nadal konsumować archiwum. Nie zastępujemy ich pustym XML lub zwykłym
powrotem z funkcji. Decyzja o klubowych sparingach/meczach treningowych pozostaje
osobnym oczekującym pytaniem. D05 i cały cel pozostają aktywne i nieukończone.
