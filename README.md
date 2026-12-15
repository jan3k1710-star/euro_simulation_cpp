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

Domyślnie program czyta `data/europe_master_teams.csv`. Inny plik oraz opcje symulacji można podać jako argumenty:

```bash
./build/euro_sim sciezka/do/pliku.csv
./build/euro_sim --host PL --sample --export wyniki.csv
```

### Opcje wiersza poleceń (CLI)

| Opcja | Działanie |
|---|---|
| `<sciezka.csv>` | Własny plik wejściowy z drużynami (domyślnie `data/europe_master_teams.csv`) |
| `--calibrate` | Uruchamia tabelę kalibracji modelu meczu względem teoretycznej krzywej Elo |
| `--fixed-groups` | Losuje grupy tylko raz przed pętlą (domyślnie grupy są losowane w każdej ze 100 000 symulacji) |
| `--host <KOD>` | Nadaje wybranej reprezentacji status gospodarza (`+60 Elo` i pewne miejsce w turnieju, np. `--host PL`) |
| `--no-volatility` | Wyłącza losowość formy turniejowej `form_volatility` |
| `--sample` | Wypisuje przykładowy przebieg jednego pełnego turnieju (`report.cpp`) |
| `--export <plik.csv>` | Eksportuje tabelę prawdopodobieństw do pliku CSV (`report.cpp`) |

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

## Dane

Opis kolumn pliku `data/europe_master_teams.csv` i sposób, w jaki powstały dane, jest w [agent.md](agent.md).

## VS Code

Wystarczy zainstalować rozszerzenie **CMake Tools**. Projekt generuje `build/compile_commands.json`, więc podpowiedzi i podświetlanie błędów działają od razu po pierwszym `cmake -S . -B build`.
