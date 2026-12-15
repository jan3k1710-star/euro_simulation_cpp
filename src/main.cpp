#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "calibration.h"
#include "group.h"
#include "knockout.h"
#include "match.h"
#include "modifiers.h"
#include "report.h"
#include "team.h"

struct TeamSeed {
    int team = -1;
    double elo = 0.0;
};

static bool compareTeamSeeds(const TeamSeed& a, const TeamSeed& b) {
    if (a.elo != b.elo) {
        return a.elo > b.elo;
    }
    return a.team < b.team;
}

static bool containsTeam(const std::array<int, 24>& roster, int teamId) {
    for (int id : roster) {
        if (id == teamId) {
            return true;
        }
    }
    return false;
}

static std::array<int, 24> selectTournamentRoster(const std::vector<Team>& teams,
                                                  const std::map<std::string, int>& teamIndex,
                                                  const std::string& hostCode) {
    std::vector<TeamSeed> allSeeds(teams.size());
    for (size_t i = 0; i < teams.size(); i++) {
        allSeeds[i].team = static_cast<int>(i);
        allSeeds[i].elo = teams[i].elo;
    }
    std::sort(allSeeds.begin(), allSeeds.end(), compareTeamSeeds);

    std::array<int, 24> roster = {};
    for (size_t i = 0; i < 24; i++) {
        roster[i] = allSeeds[i].team;
    }

    size_t replaceSlot = 23;

    if (!hostCode.empty()) {
        int hostId = teamIndex.at(hostCode);
        if (!containsTeam(roster, hostId)) {
            roster[replaceSlot] = hostId;
            replaceSlot--;
        }
    }

    auto plIt = teamIndex.find("PL");
    if (plIt != teamIndex.end() && !containsTeam(roster, plIt->second)) {
        roster[replaceSlot] = plIt->second;
    }

    std::array<TeamSeed, 24> rosterSeeds = {};
    for (size_t i = 0; i < 24; i++) {
        int id = roster[i];
        rosterSeeds[i].team = id;
        rosterSeeds[i].elo = teams[static_cast<size_t>(id)].elo;
    }
    std::sort(rosterSeeds.begin(), rosterSeeds.end(), compareTeamSeeds);

    for (size_t i = 0; i < 24; i++) {
        roster[i] = rosterSeeds[i].team;
    }
    return roster;
}

static void drawGroupsFromPots(std::array<int, 6>& pot1,
                               std::array<int, 6>& pot2,
                               std::array<int, 6>& pot3,
                               std::array<int, 6>& pot4,
                               std::array<std::array<int, 4>, 6>& groups,
                               std::mt19937_64& rng) {
    std::shuffle(pot1.begin(), pot1.end(), rng);
    std::shuffle(pot2.begin(), pot2.end(), rng);
    std::shuffle(pot3.begin(), pot3.end(), rng);
    std::shuffle(pot4.begin(), pot4.end(), rng);

    for (size_t g = 0; g < 6; g++) {
        groups[g] = {{pot1[g], pot2[g], pot3[g], pot4[g]}};
    }
}

int main(int argc, char* argv[]) {
    std::string teamsPath = std::string(EURO_DATA_DIR) + "/europe_master_teams.csv";
    bool calibrate = false;
    bool fixedGroups = false;
    bool useVolatility = true;
    bool showSample = false;
    std::string hostCode;
    std::string exportPath;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--calibrate") {
            calibrate = true;
        } else if (arg == "--fixed-groups") {
            fixedGroups = true;
        } else if (arg == "--no-volatility") {
            useVolatility = false;
        } else if (arg == "--sample") {
            showSample = true;
        } else if (arg == "--host") {
            if (i + 1 >= argc) {
                std::cerr << "Brak kodu reprezentacji po fladze --host\n";
                return 1;
            }
            i++;
            hostCode = argv[i];
        } else if (arg == "--export") {
            if (i + 1 >= argc) {
                std::cerr << "Brak ścieżki pliku po fladze --export\n";
                return 1;
            }
            i++;
            exportPath = argv[i];
        } else {
            teamsPath = arg;
        }
    }

    std::vector<Team> teams;
    try {
        teams = loadTeams(teamsPath);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    if (teams.size() < 24) {
        std::cerr << "Za mało drużyn do rozegrania turnieju (wymagane min. 24, wczytano "
                  << teams.size() << ") z pliku: " << teamsPath << '\n';
        return 1;
    }

    if (calibrate) {
        std::mt19937_64 calibRng(2026);
        runCalibration(100000, calibRng);
        std::cout << '\n';
    }

    std::map<std::string, int> teamIndex = buildTeamIndex(teams);
    if (!hostCode.empty() && teamIndex.find(hostCode) == teamIndex.end()) {
        std::cerr << "Nieznany kod gospodarza: " << hostCode << '\n';
        return 1;
    }

    std::vector<TeamModifier> modifiers = buildDefaultModifiers(hostCode);
    applyStaticModifiers(teams, modifiers);

    if (!hostCode.empty()) {
        std::cout << "Gospodarz turnieju: " << hostCode
                  << " (+" << HOST_ELO_BONUS << " Elo)\n";
    }

    std::array<int, 24> activeTeams = selectTournamentRoster(teams, teamIndex, hostCode);

    std::array<int, 6> pot1 = {};
    std::array<int, 6> pot2 = {};
    std::array<int, 6> pot3 = {};
    std::array<int, 6> pot4 = {};
    for (size_t i = 0; i < 6; i++) {
        pot1[i] = activeTeams[i];
        pot2[i] = activeTeams[i + 6];
        pot3[i] = activeTeams[i + 12];
        pot4[i] = activeTeams[i + 18];
    }

    std::mt19937_64 rng(2026);
    const std::array<char, 6> groupNames = {{'A', 'B', 'C', 'D', 'E', 'F'}};
    std::array<std::array<int, 4>, 6> groups = {};

    if (fixedGroups) {
        drawGroupsFromPots(pot1, pot2, pot3, pot4, groups, rng);
        std::cout << "Losowanie (stale grupy)\n";
        for (size_t g = 0; g < 6; g++) {
            std::cout << "Grupa " << groupNames[g] << ":";
            for (size_t j = 0; j < 4; j++) {
                std::cout << " " << teams[static_cast<size_t>(groups[g][j])].code;
            }
            std::cout << "\n";
        }
    } else {
        std::cout << "Koszyki (losowanie grup w kazdej symulacji)\n";
        const std::array<const std::array<int, 6>*, 4> potsView = {{&pot1, &pot2, &pot3, &pot4}};
        for (size_t p = 0; p < 4; p++) {
            std::cout << "Koszyk " << (p + 1) << ":";
            for (size_t j = 0; j < 6; j++) {
                int id = (*potsView[p])[j];
                std::cout << " " << teams[static_cast<size_t>(id)].code;
            }
            std::cout << "\n";
        }
    }

    int simulations = 100000;
    std::vector<int> roundOf16Count(teams.size(), 0);
    std::vector<int> quarterCount(teams.size(), 0);
    std::vector<int> semiCount(teams.size(), 0);
    std::vector<int> finalCount(teams.size(), 0);
    std::vector<int> championCount(teams.size(), 0);

    std::vector<Team> workingTeams = teams;
    SampleTournament sample;

    auto startTime = std::chrono::steady_clock::now();

    for (int sim = 0; sim < simulations; sim++) {
        if (!fixedGroups) {
            drawGroupsFromPots(pot1, pot2, pot3, pot4, groups, rng);
        }

        if (useVolatility) {
            applyTournamentVolatility(teams, activeTeams, workingTeams, rng);
        }

        std::array<Group, 6> simulatedGroups;
        for (size_t g = 0; g < 6; g++) {
            simulatedGroups[g] = simulateGroup(static_cast<int>(g), groupNames[g], groups[g], workingTeams, rng);
        }

        KnockoutResult ko = simulateKnockout(simulatedGroups, workingTeams, rng);

        if (sim == 0 && showSample) {
            sample.groups = simulatedGroups;
            sample.knockout = ko;
        }

        for (int teamId : ko.roundOf16Teams) {
            roundOf16Count[static_cast<size_t>(teamId)]++;
        }
        for (int teamId : ko.quarterFinalTeams) {
            quarterCount[static_cast<size_t>(teamId)]++;
        }
        for (int teamId : ko.semiFinalTeams) {
            semiCount[static_cast<size_t>(teamId)]++;
        }
        for (int teamId : ko.finalTeams) {
            finalCount[static_cast<size_t>(teamId)]++;
        }
        championCount[static_cast<size_t>(ko.champion)]++;
    }

    auto endTime = std::chrono::steady_clock::now();
    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    std::array<TeamRankingRow, 24> ranking = buildSummaryRanking(
        activeTeams, roundOf16Count, quarterCount, semiCount, finalCount, championCount);

    printSummaryTable(ranking, teams, simulations, elapsedMs);

    if (showSample) {
        printSampleTournament(sample, teams);
    }

    if (!exportPath.empty()) {
        exportSummaryCsv(exportPath, ranking, teams, simulations);
    }

    return 0;
}
