#include "report.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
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
  double sumR16 = 0.0;
  double sumQF = 0.0;
  double sumSF = 0.0;
  double sumFinal = 0.0;
  double sumChamp = 0.0;

  // fixed + setprecision(2): zawsze 2 miejsca po przecinku
  std::cout << std::fixed << std::setprecision(2);

  std::cout << "\nWyniki (" << simulations << " symulacji, czas: " << elapsedMs
            << " ms)\n";

  // setw(n): nastepna wartosc zajmuje n znakow (dopelniona spacjami z lewej)
  std::cout << std::setw(7) << "druzyna" << std::setw(10) << "1/8"
            << std::setw(10) << "1/4" << std::setw(10) << "1/2"
            << std::setw(10) << "final" << std::setw(10) << "mistrz" << "\n";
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

    std::cout << std::setw(7) << teams[t].code << std::setw(9) << pR16 << "%"
              << std::setw(9) << pQF << "%" << std::setw(9) << pSF << "%"
              << std::setw(9) << pFinal << "%" << std::setw(9) << pChamp
              << "%\n";
  }

  std::cout << std::setw(7) << "SUMA" << std::setw(9) << sumR16 << "%"
            << std::setw(9) << sumQF << "%" << std::setw(9) << sumSF << "%"
            << std::setw(9) << sumFinal << "%" << std::setw(9) << sumChamp
            << "%\n";
}

void printSampleTournament(const SampleTournament &sample,
                           const std::vector<Team> &teams) {
  std::cout << "\n=== Przykladowy przebieg jednego turnieju ("
            << sample.groups.size() << " grup) ===\n";

  for (size_t g = 0; g < sample.groups.size(); g++) {
    printGroup(sample.groups[g], teams);
    std::cout << "\n";
  }

  std::cout << "1/8 finalu\n";
  for (size_t m = 0; m < sample.knockout.roundOf16Matches.size(); m++) {
    printMatch(teams, sample.knockout.roundOf16Matches[m]);
  }

  std::cout << "\n1/4 finalu\n";
  for (size_t m = 0; m < sample.knockout.quarterFinalMatches.size(); m++) {
    printMatch(teams, sample.knockout.quarterFinalMatches[m]);
  }

  std::cout << "\n1/2 finalu\n";
  for (size_t m = 0; m < sample.knockout.semiFinalMatches.size(); m++) {
    printMatch(teams, sample.knockout.semiFinalMatches[m]);
  }

  std::cout << "\nFinal\n";
  printMatch(teams, sample.knockout.finalMatch);

  std::cout << "\nMistrz: "
            << teams[static_cast<size_t>(sample.knockout.champion)].code
            << "\n";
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

  for (size_t k = 0; k < ranking.size(); k++) {
    const TeamRankingRow &row = ranking[k];
    size_t t = static_cast<size_t>(row.team);

    out << teams[t].code << ";"
        << 100.0 * row.roundOf16 / simulations << ";"
        << 100.0 * row.quarter / simulations << ";"
        << 100.0 * row.semi / simulations << ";"
        << 100.0 * row.finalCount / simulations << ";"
        << 100.0 * row.champion / simulations << "\n";
  }

  std::cout << "Zapisano wyniki do pliku: " << outputPath << "\n";
}
