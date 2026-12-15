# Symulacja Mistrzostw Europy (C++)

Symulacja Monte Carlo Mistrzostw Europy w piłce nożnej: faza grupowa i faza pucharowa, powtórzone ok. 100 000 razy. Wynikiem są prawdopodobieństwa wyjścia z grupy, awansu do finału i zdobycia mistrzostwa dla każdej drużyny.

## Wymagania

- **CMake** w wersji 3.16 lub nowszej
- **Kompilator C++17**: clang, GCC albo MSVC

Instalacja:

| System | Polecenia |
|---|---|
| macOS | `xcode-select --install`, potem `brew install cmake` |
| Linux (Debian/Ubuntu) | `sudo apt install build-essential cmake` |
| Windows | Visual Studio z pakietem *Desktop development with C++* (zawiera CMake) |

## Budowanie i uruchamianie

Z głównego katalogu repozytorium:

```bash
cmake -S . -B build
cmake --build build
./build/euro_sim
```

Na Windowsie z Visual Studio:

```bash
cmake -S . -B build
cmake --build build --config Release
build\Release\euro_sim.exe
```

Domyślnie program czyta `data/europe_master_teams.csv`. Inny plik można podać jako argument:

```bash
./build/euro_sim sciezka/do/pliku.csv
```

## Ustawienia symulacji

Program nie ma flag wiersza poleceń (poza ścieżką do CSV). Ustawienia zmienia się na początku funkcji `main` w `src/main.cpp`, a potem trzeba przebudować projekt (`cmake --build build`).

| Zmienna | Domyślnie | Znaczenie |
|---|---|---|
| `simulations` | `100000` | liczba symulowanych turniejów |
| `showSample` | `true` | wypisuje pełny przebieg jednego turnieju (grupy z tabelami, 1/8, 1/4, 1/2, finał) |
| `hostCode` | `"PL"` | gospodarz turnieju: +60 Elo i pewne miejsce w stawce (`""` = brak gospodarza) |
| `exportPath` | `"wyniki.csv"` | plik CSV z wynikami (`""` = bez zapisu) |
| `fixedGroups` | `false` | `true` = jedno losowanie grup dla wszystkich symulacji, `false` = nowe losowanie w każdej |
| `useVolatility` | `true` | losowa forma drużyny w każdym turnieju (na podstawie `form_volatility`) |
| `runCalib` | `false` | przed symulacją wypisuje kalibrację modelu meczu względem wzoru Elo |

## Wyniki

Turniej: 24 drużyny (najlepsze według Elo, Polska zawsze w stawce), 4 koszyki po 6 drużyn, 6 grup. Z każdej grupy awansują 2 pierwsze drużyny oraz 4 najlepsze z trzecich miejsc. Faza pucharowa ma dogrywkę i rzuty karne, a drabinka odpowiada Euro 2024.

Program wypisuje w konsoli tabelę z procentem symulacji, w których drużyna:

| Kolumna | Znaczenie |
|---|---|
| `1/8` | wyszła z grupy |
| `1/4`, `1/2` | doszła do ćwierćfinału / półfinału |
| `final` | doszła do finału |
| `mistrz` | zdobyła mistrzostwo |

Ostatni wiersz `SUMA` służy do kontroli (16, 8, 4, 2 i 1 drużyna na rundę, czyli 1600%, 800%, 400%, 200% i 100%).

Ten sam ranking trafia do pliku `exportPath` (CSV, separator `;`, kropka dziesiętna):

```
team;r16_pct;qf_pct;sf_pct;final_pct;champion_pct
ES;99.917;93.052;78.928;63.932;48.896
```

Plik zapisuje się w katalogu, z którego uruchamiamy program. Plik `wyniki.csv` w repozytorium to **przykładowy wynik** pełnej symulacji z domyślnymi ustawieniami (100 000 turniejów, ziarno 2026). Uruchomienie programu z głównego katalogu repozytorium nadpisze go.

## Debugowanie

Domyślny typ builda to Release. Do debugowania:

```bash
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
```

## Struktura projektu

```
CMakeLists.txt   konfiguracja builda
include/         nagłówki (.h): struktury Team, MatchResult itd.
src/             kod źródłowy (.cpp)
data/            dane wejściowe (CSV, separator ';')
scripts/         skrypt Python, który przygotował dane
agent.md         opis danych i decyzji projektowych
wyniki.csv       przykładowy wynik symulacji
```

## Dodawanie nowych plików

Każdy nowy plik `.cpp` trzeba dopisać do listy `EURO_SOURCES` w `CMakeLists.txt`:

```cmake
set(EURO_SOURCES
    src/main.cpp
    src/team.cpp      # <- nowy plik
)
```

Nagłówki wrzucamy do `include/` i dołączamy bez ścieżki: `#include "team.h"`.

## Konwencja nazw

| Element | Styl | Przykłady |
|---|---|---|
| Typy (`struct`) | PascalCase | `Team`, `MatchResult`, `GroupStanding` |
| Funkcje | camelCase | `loadTeams`, `simulateMatch`, `simulateKnockout` |
| Zmienne i pola struktur | camelCase | `teamIndex`, `homeGoals`, `penaltyWR` |
| Stałe | UPPER_SNAKE_CASE | `BASE_GOALS`, `ELO_FACTOR`, `HOST_ELO_BONUS` |
| Pliki | małe litery | `match.cpp`, `knockout.h` |

Nazwy mają być opisowe, a długie nazwy są w porządku (np. `selectBestThirdPlaced`). Nazwy w snake_case w kodzie (`push_back`, `is_open`) pochodzą wyłącznie z biblioteki standardowej.

## Dane

Opis kolumn pliku `data/europe_master_teams.csv` i sposób, w jaki powstały dane, jest w [agent.md](agent.md).

## VS Code

Wystarczy zainstalować rozszerzenie **CMake Tools**. Projekt generuje `build/compile_commands.json`, więc podpowiedzi i podświetlanie błędów działają od razu po pierwszym `cmake -S . -B build`.
