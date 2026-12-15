#include "report.h"

#include <algorithm>
#include <fstream>
#include <iostream>

static bool compareRankingRows(const TeamRankingRow &a,
                               const TeamRankingRow &b) {
  if (a.champion != b.champion) {
    return a.champion > b.champion;
  }
  if (a.finalCount != b.finalCount) {
    return a.finalCount > b.finalCount;
  }
  if (a.semi != b.semi) {
    return a.semi > b.semi;
  }
  if (a.quarter != b.quarter) {
    return a.quarter > b.quarter;
  }
  if (a.roundOf16 != b.roundOf16) {
    return a.roundOf16 > b.roundOf16;
  }
  return a.team < b.team;
}

std::array<TeamRankingRow, 24> buildSummaryRanking(
    const std::array<int, 24> &activeTeams,
    const std::vector<int> &roundOf16Count,
    const std::vector<int> &quarterCount, const std::vector<int> &semiCount,
    const std::vector<int> &finalCount, const std::vector<int> &championCount) {
  std::array<TeamRankingRow, 24> ranking = {};
  for (size_t i = 0; i < 24; i++) {
    int t = activeTeams[i];
    size_t tu = static_cast<size_t>(t);
    ranking[i].team = t;
    ranking[i].roundOf16 = roundOf16Count[tu];
    ranking[i].quarter = quarterCount[tu];
    ranking[i].semi = semiCount[tu];
    ranking[i].finalCount = finalCount[tu];
    ranking[i].champion = championCount[tu];
  }

  std::sort(ranking.begin(), ranking.end(), compareRankingRows);
  return ranking;
}

void printMatch(const std::vector<Team> &teams, const MatchResult &match) {
  std::cout << teams[static_cast<size_t>(match.home)].code << " "
            << match.homeGoals << ":" << match.awayGoals << " "
            << teams[static_cast<size_t>(match.away)].code;

  if (match.penalties) {
    std::cout << " (po dogrywce, karne wygrywa "
              << teams[static_cast<size_t>(match.winner)].code << ")";
  } else if (match.extraTime) {
    std::cout << " (po dogrywce)";
  }
  std::cout << '\n';
}

void printSummaryTable(const std::array<TeamRankingRow, 24> &ranking,
                       const std::vector<Team> &teams, int simulations,
                       double elapsedMs) {
  // TODO: uzyc <iomanip> (std::setw, std::fixed, std::setprecision),
  // aby ladnie wyrownac kolumny tabeli oraz ujednolicic liczbe miejsc po
  // przecinku.
  double sumR16 = 0.0;
  double sumQF = 0.0;
  double sumSF = 0.0;
  double sumFinal = 0.0;
  double sumChamp = 0.0;

  std::cout << "\nWyniki (" << simulations << " symulacji, czas: " << elapsedMs
            << " ms)\n";
  std::cout << "druzyna 1/8 1/4 1/2 final mistrz\n";
  for (size_t k = 0; k < 24; k++) {
    const TeamRankingRow &row = ranking[k];
    size_t t = static_cast<size_t>(row.team);
    double pR16 = 100.0 * row.roundOf16 / simulations;
    double pQF = 100.0 * row.quarter / simulations;
    double pSF = 100.0 * row.semi / simulations;
    double pFinal = 100.0 * row.finalCount / simulations;
    double pChamp = 100.0 * row.champion / simulations;

    sumR16 += pR16;
    sumQF += pQF;
    sumSF += pSF;
    sumFinal += pFinal;
    sumChamp += pChamp;

    std::cout << teams[t].code << " " << pR16 << "% " << pQF << "% " << pSF
              << "% " << pFinal << "% " << pChamp << "%\n";
  }

  std::cout << "SUMA " << sumR16 << "% " << sumQF << "% " << sumSF << "% "
            << sumFinal << "% " << sumChamp << "%\n";
}

void printSampleTournament(const SampleTournament &sample,
                           const std::vector<Team> &teams) {
  std::cout << "\n=== Przykladowy przebieg jednego turnieju ("
            << sample.groups.size() << " grup) ===\n";

  // TODO: wypisac pelny przebieg turnieju:
  // 1. Wszystkie 6 grup przez: printGroup(sample.groups[g], teams);
  // 2. Mecze 1/8 finalu (sample.knockout.roundOf16Matches) przez
  // printMatch(teams, ...);
  // 3. Mecze 1/4 finalu (sample.knockout.quarterFinalMatches) przez
  // printMatch(teams, ...);
  // 4. Mecze 1/2 finalu (sample.knockout.semiFinalMatches) przez
  // printMatch(teams, ...);
  // 5. Mecz finalowy (jak ponizej) oraz ogloszenie mistrza
  // (sample.knockout.champion).
  std::cout << "Final przykladowego turnieju: ";
  printMatch(teams, sample.knockout.finalMatch);
}

void exportSummaryCsv(const std::string &outputPath,
                      const std::array<TeamRankingRow, 24> &ranking,
                      const std::vector<Team> &teams, int simulations) {
  std::ofstream out(outputPath);
  if (!out.is_open()) {
    std::cerr << "Nie można otworzyć pliku do zapisu CSV: " << outputPath
              << '\n';
    return;
  }

  out << "team;r16_pct;qf_pct;sf_pct;final_pct;champion_pct\n";

  // TODO: dopisac petle po 24 wierszach 'ranking', wyliczajaca procenty
  // (100.0 * licznik / simulations) i zapisujaca wiersze CSV z separatorem ';'
  // pod wykresy do sprawozdania.
  std::cout << "TODO (Karol): zapisano naglowek CSV w '" << outputPath
            << "' (do dopisania " << ranking.size() << " wierszy z puli "
            << teams.size() << " druzyn dla " << simulations
            << " symulacji).\n";
}
