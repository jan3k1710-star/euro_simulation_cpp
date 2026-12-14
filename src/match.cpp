#include "match.h"

#include <cmath>

const int QUARTERS = 6;
const double BASE_GOALS = 1.4;
const double ELO_FACTOR = 0.9;

double expectedGoals(const Team& team, const Team& opponent) {
    double eloDiff = team.elo - opponent.elo;
    return BASE_GOALS * std::exp(ELO_FACTOR * eloDiff / 400.0);
}

static int simulateGoals(double expected, std::mt19937_64& rng) {
    double chancePerQuarter = 1.0 - std::exp(-expected / QUARTERS);
    std::bernoulli_distribution goalInQuarter(chancePerQuarter);

    int goals = 0;
    for (int q = 0; q < QUARTERS; q++) {
        if (goalInQuarter(rng)) {
            goals++;
        }
    }
    return goals;
}

MatchResult simulateMatch(const std::vector<Team>& teams, int home, int away, std::mt19937_64& rng) {
    const Team& homeTeam = teams[home];
    const Team& awayTeam = teams[away];

    MatchResult result;
    result.home = home;
    result.away = away;
    result.homeGoals = simulateGoals(expectedGoals(homeTeam, awayTeam), rng);
    result.awayGoals = simulateGoals(expectedGoals(awayTeam, homeTeam), rng);
    return result;
}
