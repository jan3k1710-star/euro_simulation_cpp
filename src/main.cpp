#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

#include "calibration.h"
#include "group.h"
#include "match.h"
#include "team.h"
#include <algorithm>

bool betterThird(const GroupStanding& a, const GroupStanding& b) {
    if (a.points != b.points) {
        return a.points > b.points;
    }
    if (a.goalDifference() != b.goalDifference()) {
        return a.goalDifference() > b.goalDifference();
    }
    return a.goalsFor > b.goalsFor;
}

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

    std::vector<int> pot1;
    std::vector<int> pot2;
    std::vector<int> pot3;
    std::vector<int> pot4;
    for (int i = 0; i < 6; i++) {
        pot1.push_back(i);
        pot2.push_back(i + 6);
        pot3.push_back(i + 12);
        pot4.push_back(i + 18);
    }

    pot4[5] = teamIndex.at("PL");   // Zobaczyc Polskę, czemu nie :) 

    std::shuffle(pot1.begin(), pot1.end(), rng);
    std::shuffle(pot2.begin(), pot2.end(), rng);
    std::shuffle(pot3.begin(), pot3.end(), rng);
    std::shuffle(pot4.begin(), pot4.end(), rng);

    std::vector<std::string> groupNames = {"A", "B", "C", "D", "E", "F"};
    std::vector<std::vector<int>> groups;
    for (int g = 0; g < 6; g++) {
        std::vector<int> group;
        group.push_back(pot1[g]);
        group.push_back(pot2[g]);
        group.push_back(pot3[g]);
        group.push_back(pot4[g]);
        groups.push_back(group);
    }

    std::cout << "Losowanie\n";
    for (int g = 0; g < 6; g++) {
        std::cout << "Grupa " << groupNames[g] << ":";
        for (int j = 0; j < 4; j++) {
            std::cout << " " << teams[groups[g][j]].code;
        }
        std::cout << "\n";
    }

    int simulations = 100000;
    int advanced[52];
    int finals[52];
    int champions[52];
    for (int i = 0; i < 52; i++) {
        advanced[i] = 0;
        finals[i] = 0;
        champions[i] = 0;
    }

    // Cały bracket
    for (int i = 0; i < simulations; i++) {
        std::vector<int> bracket;
        std::vector <GroupStanding> thirdTeams;
        for (int g = 0; g < 6; g++) {
            Group group = simulateGroup(groupNames[g], groups[g], teams, rng);
            bracket.push_back(group.table[0].team);
            bracket.push_back(group.table[1].team);
            thirdTeams.push_back(group.table[2]);
        }

        std::shuffle(thirdTeams.begin(), thirdTeams.end(), rng);
        std::stable_sort(thirdTeams.begin(), thirdTeams.end(), betterThird);

        for (int k = 0; k < 4; k++) {
            bracket.push_back(thirdTeams[k].team);
        }

        int order[16] = {0, 5, 7, 9, 2, 12, 10, 13, 6, 11, 1, 3, 8, 14, 4, 15};

        std::vector<int> round;
        for (int k = 0; k < 16; k++) {
            round.push_back(bracket[order[k]]);
        }

        std::vector<int> quarter;
        for (int k = 0; k < 16; k += 2) {
            MatchResult match = simulateKnockoutMatch(teams, round[k], round[k + 1], rng);
            quarter.push_back(match.winner);
        }

        std::vector<int> semi;
        for (int k = 0; k < 8; k += 2) {
            MatchResult match = simulateKnockoutMatch(teams, quarter[k], quarter[k + 1], rng);
            semi.push_back(match.winner);
        }

        std::vector<int> finalTeams;
        for (int k = 0; k < 4; k += 2) {
            MatchResult match = simulateKnockoutMatch(teams, semi[k], semi[k + 1], rng);
            finalTeams.push_back(match.winner);
        }

        MatchResult finalMatch = simulateKnockoutMatch(teams, finalTeams[0], finalTeams[1], rng);
        int champion = finalMatch.winner;
        
        for (int k = 0; k < 16; k++) {
            advanced[round[k]]++;
        }
        for (int k = 0; k < 2; k++) {
            finals[finalTeams[k]]++;
        }
        champions[champion]++;
    }

    std::vector<int> ranking;
    for (int g = 0; g < 6; g++) {
        for (int j = 0; j < 4; j++) {
            ranking.push_back(groups[g][j]);
        }
    }

    for (int a = 0; a < 24; a++) {
        for (int b = 0; b < 23; b++) {
            if (champions[ranking[b]] < champions[ranking[b + 1]]) {
                int tmp = ranking[b];
                ranking[b] = ranking[b + 1];
                ranking[b + 1] = tmp;
            }
        }
    }

    std::cout << "\nWyniki (" << simulations << " symulacji)\n";
    std::cout << "druzyna wyjscie_z_grupy final mistrz\n";
    for (int k = 0; k < 24; k++) {
        int t = ranking[k];
        std::cout << teams[t].code << " "
                  << 100.0 * advanced[t] / simulations << "% "
                  << 100.0 * finals[t] / simulations << "% "
                  << 100.0 * champions[t] / simulations << "%\n";
    }

    return 0;
}
