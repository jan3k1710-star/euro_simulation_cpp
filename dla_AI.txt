# Kontekst projektu: Symulacja Mistrzostw Europy w piłce nożnej (C++)

Pracujemy nad projektem zaliczeniowym w C++: wielokrotną symulacją Monte Carlo (ok. 100 000 powtórzeń) Mistrzostw Europy w piłce nożnej. Celem programu jest wczytanie parametrów drużyn z pliku CSV do struktur/kontenerów STL (`std::vector` / `std::map`), zasymulowanie całych rozgrywek (faza grupowa + faza pucharowa z dogrywkami/karnymi) oraz wyznaczenie prawdopodobieństw dla każdej drużyny: wyjścia z grupy, awansu do finału i zdobycia mistrzostwa.

## Załączony plik wejściowy: `europe_master_teams.csv`
- **Format:** CSV z separatorem `;`, kodowanie UTF-8, znak końca linii `\n`, pierwszy wiersz to nagłówki.
- **Liczba rekordów:** 52 reprezentacje UEFA (z pełnej listy `eloratings.net` usunięto drużyny spoza UEFA: `GL`, `MC`, `NS`, `VA` oraz wykluczono `RU` i `BY`). Brak brakujących wartości (`NaN`).
- **Czyszczenie danych:** Typograficzne minusy Unicode (`−`) zostały zamienione na standardowe ASCII `-`, a znaki `+` usunięte — wszystkie kolumny liczbowe parsują się bezpośrednio w C++.

## Źródła i metodologia powstania danych
Plik jest połączeniem 3 źródeł:
1. **Ranking Elo (`eloratings.net`, stan na 12.12.2026)** — baza siły drużyn i trendów rankingowych.
2. **Historia meczów (`martj42/international_results` – `results.csv`)** — odfiltrowane mecze europejskie z ostatnich lat. Każdemu meczowi nadano wagę zależną od rangi rozgrywek (`Friendly`: 1.0, małe turnieje towarzyskie: 1.2, `UEFA Nations League`: 1.5, eliminacje: 2.0, turnieje finałowe `UEFA Euro` / `FIFA World Cup`: 3.0) oraz wykładniczy zanik czasowy (`exp(-0.35 * years_ago)` — mecz sprzed 2 lat ma ok. 50% wagi obecnego). Na tej podstawie wyliczono średnie bramkowe i zmienność formy.
3. **Serie rzutów karnych (`martj42/international_results` – `shootouts.csv`, od 2000 r.)** — skuteczność w karnych wyliczona z wygładzaniem bayesowskim (`k = 4` wirtualne serie ze skutecznością 50%, wzór: `(pen_wins + 2.0) / (pen_total + 4.0)`), dzięki czemu drużyny z małą próbą lub 0 serii nie mają skrajnych wartości `0.0` lub `1.0`.

## Opis wszystkich 16 kolumn
| Kolumna | Typ | Zakres (52 druż.) | Znaczenie |
|---|---|---|---|
| `local_rank` | int | 1 – 57 | Oryginalna pozycja z `eloratings.net` (UWAGA: patrz niżej) |
| `team` | string | 2 litery | Kod reprezentacji z `eloratings.net` (np. `ES`, `EN`, `DE`, `PL`) |
| `elo` | int | 817 – 2258 | Aktualny rating Elo (główny wyznacznik siły; średnia: 1615.4) |
| `rank_chg_3m` | int | — | Zmiana pozycji rankingowej w ostatnich 3 mies. |
| `elo_chg_3m` | int | — | Zmiana punktów Elo w ostatnich 3 mies. |
| `rank_chg_6m` | int | — | Zmiana pozycji rankingowej w ostatnich 6 mies. |
| `elo_chg_6m` | int | — | Zmiana punktów Elo w ostatnich 6 mies. |
| `rank_chg_1y` | int | — | Zmiana pozycji rankingowej w ostatnim roku |
| `elo_chg_1y` | int | — | Zmiana punktów Elo w ostatnim roku |
| `matches_sample` | float/int | 54 – 73 | Liczba meczów użytych do wyliczenia statystyk bramkowych |
| `avg_gf` | double | 0.168 – 2.609 | Ważona średnia goli strzelonych na mecz (korelacja z Elo: +0.92) |
| `avg_ga` | double | 0.759 – 3.597 | Ważona średnia goli straconych na mecz (korelacja z Elo: -0.85) |
| `form_volatility` | double | 1.519 – 2.805 | Ważone odchylenie standardowe bilansu bramkowego (`gf - ga`) — niezależna miara nieprzewidywalności/wahań formy drużyny |
| `pen_total` | int | 0 – 9 | Liczba serii rzutów karnych od 2000 r. |
| `pen_wins` | int | 0 – 6 | Liczba wygranych serii rzutów karnych |
| `penalty_wr` | double | 0.273 – 0.714 | Wygładzone prawdopodobieństwo wygrania serii karnych (dla 0 prób = `0.500`) |

## Ważne uwagi techniczne przy pisaniu kodu w C++
- **Nie używaj `local_rank` jako unikalnego ID ani ciągłego indeksu:** po odfiltrowaniu 6 drużyn ma luki (np. brak 15, 36, 40) oraz remisy (dwukrotnie `7` dla `NL`/`DE` oraz dwukrotnie `26` dla `PL`/`WA`). Plik jest już posortowany malejąco po `elo`.
- **Niestandardowe kody `eloratings.net`:** `SQ` = Szkocja, `WA` = Walia, `KO` = Kosowo, `NM` = Macedonia Płn., `IE` = Irlandia, `EI` = Irlandia Płn.
- **Pozycja Polski:** po usunięciu Rosji i Białorusi `PL` (`elo = 1664`) jest na **25. miejscu** w pliku (tuż za Bośnią i Hercegowiną `BA`, `elo = 1672`).

## Otwarte decyzje projektowe (do ustalenia podczas implementacji)
1. **Format wejścia do turnieju:** albo bierzemy bezpośrednio 24 drużyny (TOP 24 lub ręcznie dobrana stawka Euro, np. z gospodarzami/Polską), albo symulujemy najpierw fazę eliminacji ze wszystkich 52 reprezentacji.
2. **Model generowania bramek w meczu:** opis zadania sugeruje podział meczu na równe interwały (np. 6 × 15 min) z prawdopodobieństwem gola w każdym kwadransie (lub alternatywnie rozkład Poissona) na bazie `elo`, modyfikowane przez styl (`avg_gf`, `avg_ga`), losowość przedmeczową/turniejową z `form_volatility` (np. szum normalny dodawany do Elo) oraz ewentualny trend (`elo_chg_6m` / `elo_chg_1y`).
3. **Faza pucharowa:** przy remisie po 90 min — dogrywka (np. 2 × 15 min), a przy dalszym remisie rzuty karne z użyciem `penalty_wr` obu zespołów (np. relatywne prawdopodobieństwo wygranej drużyny A: `pA / (pA + pB)`).
4. **Przyszłe rozszerzenia:** architektura klasy/struktury `Team` powinna umożliwiać łatwe dodanie ręcznych modyfikatorów/wyjątków dla konkretnych reprezentacji (np. bonus gospodarza, specyficzna forma turniejowa).