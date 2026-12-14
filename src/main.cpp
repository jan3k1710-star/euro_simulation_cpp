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
              << teams[match.away].code;

    if (match.penalties) {
        std::cout << " (po dogrywce, karne wygrywa " << teams[match.winner].code << ")";
    } else if (match.extraTime) {
        std::cout << " (po dogrywce)";
    }
    std::cout << '\n';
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

    int poland = teamIndex.at("PL");
    int wales = teamIndex.at("WA");

    std::cout << "Mecze pucharowe PL - WA\n";
    for (int i = 0; i < 10; i++) {
        MatchResult match = simulateKnockoutMatch(teams, poland, wales, rng);
        printMatch(teams, match);
    }

    int matches = 100000;
    int extraTimes = 0;
    int penaltyShootouts = 0;
    int polandWins = 0;
    int polandPenaltyWins = 0;

    for (int i = 0; i < matches; i++) {
        MatchResult match = simulateKnockoutMatch(teams, poland, wales, rng);
        if (match.extraTime) {
            extraTimes++;
        }
        if (match.penalties) {
            penaltyShootouts++;
            if (match.winner == poland) {
                polandPenaltyWins++;
            }
        }
        if (match.winner == poland) {
            polandWins++;
        }
    }
    return 0;
}
