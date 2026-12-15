#include "knockout.h"

#include <algorithm>
#include <stdexcept>

const int GROUP_A = 0;
const int GROUP_B = 1;
const int GROUP_C = 2;
const int GROUP_D = 3;
const int GROUP_E = 4;
const int GROUP_F = 5;

struct ThirdPlaceCombination {
    std::array<int, 4> qualifyingGroups;
    int vs1B;
    int vs1C;
    int vs1E;
    int vs1F;
};

// Oficjalna tabela 15 kombinacji UEFA Euro (Art. 21.05 regulaminu Euro 2020/2024)
const std::array<ThirdPlaceCombination, 15> THIRD_PLACE_TABLE = {{
    {{{GROUP_A, GROUP_B, GROUP_C, GROUP_D}}, GROUP_A, GROUP_D, GROUP_B, GROUP_C}, // A B C D
    {{{GROUP_A, GROUP_B, GROUP_C, GROUP_E}}, GROUP_A, GROUP_E, GROUP_B, GROUP_C}, // A B C E
    {{{GROUP_A, GROUP_B, GROUP_C, GROUP_F}}, GROUP_A, GROUP_F, GROUP_B, GROUP_C}, // A B C F
    {{{GROUP_A, GROUP_B, GROUP_D, GROUP_E}}, GROUP_D, GROUP_E, GROUP_A, GROUP_B}, // A B D E
    {{{GROUP_A, GROUP_B, GROUP_D, GROUP_F}}, GROUP_D, GROUP_F, GROUP_A, GROUP_B}, // A B D F
    {{{GROUP_A, GROUP_B, GROUP_E, GROUP_F}}, GROUP_E, GROUP_F, GROUP_A, GROUP_B}, // A B E F
    {{{GROUP_A, GROUP_C, GROUP_D, GROUP_E}}, GROUP_E, GROUP_D, GROUP_C, GROUP_A}, // A C D E
    {{{GROUP_A, GROUP_C, GROUP_D, GROUP_F}}, GROUP_F, GROUP_D, GROUP_C, GROUP_A}, // A C D F
    {{{GROUP_A, GROUP_C, GROUP_E, GROUP_F}}, GROUP_E, GROUP_F, GROUP_C, GROUP_A}, // A C E F
    {{{GROUP_A, GROUP_D, GROUP_E, GROUP_F}}, GROUP_E, GROUP_F, GROUP_D, GROUP_A}, // A D E F
    {{{GROUP_B, GROUP_C, GROUP_D, GROUP_E}}, GROUP_E, GROUP_D, GROUP_B, GROUP_C}, // B C D E
    {{{GROUP_B, GROUP_C, GROUP_D, GROUP_F}}, GROUP_F, GROUP_D, GROUP_C, GROUP_B}, // B C D F
    {{{GROUP_B, GROUP_C, GROUP_E, GROUP_F}}, GROUP_F, GROUP_E, GROUP_C, GROUP_B}, // B C E F
    {{{GROUP_B, GROUP_D, GROUP_E, GROUP_F}}, GROUP_F, GROUP_E, GROUP_D, GROUP_B}, // B D E F
    {{{GROUP_C, GROUP_D, GROUP_E, GROUP_F}}, GROUP_F, GROUP_E, GROUP_D, GROUP_C}, // C D E F
}};

static bool compareThirdPlace(const GroupStanding& a, const GroupStanding& b) {
    if (a.points != b.points) {
        return a.points > b.points;
    }
    if (a.goalDifference() != b.goalDifference()) {
        return a.goalDifference() > b.goalDifference();
    }
    if (a.goalsFor != b.goalsFor) {
        return a.goalsFor > b.goalsFor;
    }
    return a.wins > b.wins;
}

static bool sameThirdPlaceStats(const GroupStanding& a, const GroupStanding& b) {
    return a.points == b.points &&
           a.goalDifference() == b.goalDifference() &&
           a.goalsFor == b.goalsFor &&
           a.wins == b.wins;
}

static const ThirdPlaceCombination& findCombination(const std::array<int, 4>& sortedGroups) {
    for (const ThirdPlaceCombination& combo : THIRD_PLACE_TABLE) {
        if (combo.qualifyingGroups == sortedGroups) {
            return combo;
        }
    }
    throw std::logic_error("Nie znaleziono kombinacji 3. miejsc w tabeli UEFA");
}

std::array<GroupStanding, 4> selectBestThirdPlaced(const std::array<Group, 6>& groups,
                                                   std::mt19937_64& rng) {
    std::array<GroupStanding, 6> allThird = {};
    for (size_t g = 0; g < 6; g++) {
        allThird[g] = groups[g].table[2];
        allThird[g].groupIndex = static_cast<int>(g);
    }

    std::sort(allThird.begin(), allThird.end(), compareThirdPlace);

    size_t runStart = 0;
    while (runStart < 6) {
        size_t runEnd = runStart + 1;
        while (runEnd < 6 && sameThirdPlaceStats(allThird[runStart], allThird[runEnd])) {
            runEnd++;
        }
        if (runEnd - runStart >= 2) {
            std::shuffle(allThird.begin() + runStart, allThird.begin() + runEnd, rng);
        }
        runStart = runEnd;
    }

    std::array<GroupStanding, 4> bestFour = {{
        allThird[0], allThird[1], allThird[2], allThird[3]
    }};
    return bestFour;
}

KnockoutResult simulateKnockout(const std::array<Group, 6>& groups,
                                const std::vector<Team>& teams,
                                std::mt19937_64& rng) {
    std::array<GroupStanding, 4> bestThird = selectBestThirdPlaced(groups, rng);

    std::array<int, 4> qualGroups = {{
        bestThird[0].groupIndex,
        bestThird[1].groupIndex,
        bestThird[2].groupIndex,
        bestThird[3].groupIndex
    }};
    std::sort(qualGroups.begin(), qualGroups.end());

    const ThirdPlaceCombination& combo = findCombination(qualGroups);

    int thirdFor1B = groups[static_cast<size_t>(combo.vs1B)].table[2].team;
    int thirdFor1C = groups[static_cast<size_t>(combo.vs1C)].table[2].team;
    int thirdFor1E = groups[static_cast<size_t>(combo.vs1E)].table[2].team;
    int thirdFor1F = groups[static_cast<size_t>(combo.vs1F)].table[2].team;

    int firstA = groups[GROUP_A].table[0].team;
    int firstB = groups[GROUP_B].table[0].team;
    int firstC = groups[GROUP_C].table[0].team;
    int firstD = groups[GROUP_D].table[0].team;
    int firstE = groups[GROUP_E].table[0].team;
    int firstF = groups[GROUP_F].table[0].team;

    int secondA = groups[GROUP_A].table[1].team;
    int secondB = groups[GROUP_B].table[1].team;
    int secondC = groups[GROUP_C].table[1].team;
    int secondD = groups[GROUP_D].table[1].team;
    int secondE = groups[GROUP_E].table[1].team;
    int secondF = groups[GROUP_F].table[1].team;

    KnockoutResult result;

    // Układ par 1/8 finału zgodny z drzewem Euro 2024:
    // Górna połówka: (1B vs 3A/D/E/F) z (1A vs 2C) oraz (1F vs 3A/B/C) z (2D vs 2E)
    // Dolna połówka: (1E vs 3A/B/C/D) z (1D vs 2F) oraz (1C vs 3D/E/F) z (2A vs 2B)
    result.roundOf16Teams = {{
        firstB, thirdFor1B,
        firstA, secondC,
        firstF, thirdFor1F,
        secondD, secondE,
        firstE, thirdFor1E,
        firstD, secondF,
        firstC, thirdFor1C,
        secondA, secondB
    }};

    for (size_t m = 0; m < 8; m++) {
        int home = result.roundOf16Teams[2 * m];
        int away = result.roundOf16Teams[2 * m + 1];
        result.roundOf16Matches[m] = simulateKnockoutMatch(teams, home, away, rng);
        result.quarterFinalTeams[m] = result.roundOf16Matches[m].winner;
    }

    for (size_t m = 0; m < 4; m++) {
        int home = result.quarterFinalTeams[2 * m];
        int away = result.quarterFinalTeams[2 * m + 1];
        result.quarterFinalMatches[m] = simulateKnockoutMatch(teams, home, away, rng);
        result.semiFinalTeams[m] = result.quarterFinalMatches[m].winner;
    }

    for (size_t m = 0; m < 2; m++) {
        int home = result.semiFinalTeams[2 * m];
        int away = result.semiFinalTeams[2 * m + 1];
        result.semiFinalMatches[m] = simulateKnockoutMatch(teams, home, away, rng);
        result.finalTeams[m] = result.semiFinalMatches[m].winner;
    }

    result.finalMatch = simulateKnockoutMatch(teams, result.finalTeams[0], result.finalTeams[1], rng);
    result.champion = result.finalMatch.winner;

    return result;
}
