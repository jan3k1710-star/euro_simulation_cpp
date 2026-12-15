#pragma once

#include <array>
#include <string>
#include <vector>

#include "group.h"
#include "knockout.h"
#include "match.h"
#include "team.h"

struct TeamRankingRow {
    int team = -1;
    int roundOf16 = 0;
    int quarter = 0;
    int semi = 0;
    int finalCount = 0;
    int champion = 0;
};

struct SampleTournament {
    std::array<Group, 6> groups = {};
    KnockoutResult knockout;
};

std::array<TeamRankingRow, 24> buildSummaryRanking(const std::array<int, 24>& activeTeams,
                                                   const std::vector<int>& roundOf16Count,
                                                   const std::vector<int>& quarterCount,
                                                   const std::vector<int>& semiCount,
                                                   const std::vector<int>& finalCount,
                                                   const std::vector<int>& championCount);

void printMatch(const std::vector<Team>& teams, const MatchResult& match);

void printSummaryTable(const std::array<TeamRankingRow, 24>& ranking,
                       const std::vector<Team>& teams,
                       int simulations,
                       double elapsedMs);

void printSampleTournament(const SampleTournament& sample,
                           const std::vector<Team>& teams);

void exportSummaryCsv(const std::string& outputPath,
                      const std::array<TeamRankingRow, 24>& ranking,
                      const std::vector<Team>& teams,
                      int simulations);
