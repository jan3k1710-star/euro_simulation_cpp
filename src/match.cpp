#include "match.h"

#include <cmath>

const int QUARTERS = 6;
const int EXTRA_TIME_QUARTERS = 2;
const double BASE_GOALS = 1.4;
const double ELO_FACTOR = 0.9;

double expectedGoals(const Team& team, const Team& opponent) {
    double eloDiff = team.elo - opponent.elo;
    return BASE_GOALS * std::exp(ELO_FACTOR * eloDiff / 400.0);
}

double penaltyWinChance(const Team& team, const Team& opponent) {
    return team.penaltyWR / (team.penaltyWR + opponent.penaltyWR);
}

static int simulateGoals(double expected, int quarters, std::mt19937_64& rng) {
    double chancePerQuarter = 1.0 - std::exp(-expected / QUARTERS);
    std::bernoulli_distribution goalInQuarter(chancePerQuarter);

    int goals = 0;
    for (int q = 0; q < quarters; q++) {
        if (goalInQuarter(rng)) {
            goals++;
        }
    }
    return goals;
}

static void setWinner(MatchResult& result) {
    if (result.homeGoals > result.awayGoals) {
        result.winner = result.home;
    } else if (result.awayGoals > result.homeGoals) {
        result.winner = result.away;
    } else {
        result.winner = -1;
    }
}

MatchResult simulateMatch(const std::vector<Team>& teams, int home, int away, std::mt19937_64& rng) {
    const Team& homeTeam = teams[home];
    const Team& awayTeam = teams[away];

    MatchResult result;
    result.home = home;
    result.away = away;
    result.homeGoals = simulateGoals(expectedGoals(homeTeam, awayTeam), QUARTERS, rng);
    result.awayGoals = simulateGoals(expectedGoals(awayTeam, homeTeam), QUARTERS, rng);
    setWinner(result);
    return result;
}

MatchResult simulateKnockoutMatch(const std::vector<Team>& teams, int home, int away, std::mt19937_64& rng) {
    MatchResult result = simulateMatch(teams, home, away, rng);
    if (result.winner != -1) {
        return result;
    }

    const Team& homeTeam = teams[home];
    const Team& awayTeam = teams[away];

    result.extraTime = true;
    result.homeGoals += simulateGoals(expectedGoals(homeTeam, awayTeam), EXTRA_TIME_QUARTERS, rng);
    result.awayGoals += simulateGoals(expectedGoals(awayTeam, homeTeam), EXTRA_TIME_QUARTERS, rng);
    setWinner(result);
    if (result.winner != -1) {
        return result;
    }

    result.penalties = true;
    std::bernoulli_distribution homeWinsPenalties(penaltyWinChance(homeTeam, awayTeam));
    if (homeWinsPenalties(rng)) {
        result.winner = home;
    } else {
        result.winner = away;
    }
    return result;
}
