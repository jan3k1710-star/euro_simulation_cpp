#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

#include "calibration.h"
#include "match.h"
#include "team.h"

void printMatch(const std::vector<Team>& teams, const MatchResult& match) {
    std::cout << teams[match.home].code << " "
              << match.homeGoals << ":" << match.awayGoals << " "
              << teams[match.away].code << '\n';
}

int main(int argc, char* argv[]) {
    std::string teamsPath = std::string(EURO_DATA_DIR) + "/europe_master_teams.csv";
    if (argc > 1) {
        teamsPath = argv[1];
    }

    std::vector<Team> teams;
    try {
        teams = loadTeams(teamsPath);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    if (teams.empty()) {
        std::cerr << "Brak drużyn w pliku: " << teamsPath << '\n';
        return 1;
    }

    std::map<std::string, int> teamIndex = buildTeamIndex(teams);
    std::mt19937_64 rng(2026);

    runCalibration(100000, rng);
    std::cout << '\n';

    int spain = teamIndex.at("ES");
    int poland = teamIndex.at("PL");

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Oczekiwane gole: ES " << expectedGoals(teams[spain], teams[poland])
              << ", PL " << expectedGoals(teams[poland], teams[spain]) << "\n\n";

    for (int i = 0; i < 10; i++) {
        MatchResult match = simulateMatch(teams, spain, poland, rng);
        printMatch(teams, match);
    }

    return 0;
}
