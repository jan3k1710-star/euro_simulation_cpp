#include "match.h"

#include <cmath>

const int QUARTERS = 6;
const int EXTRA_TIME_QUARTERS = 2;
const double BASE_GOALS = 1.4;
const double BASE_MATCH_GOALS = 2.0 * BASE_GOALS;
const double TEMPO_WEIGHT = 0.5;
const double ELO_FACTOR = 0.9;

double teamStyleTempo(const Team& team) {
    double totalAvg = team.avgGF + team.avgGA;
    if (totalAvg <= 0.0) {
        return 1.0;
    }
    double rawRatio = totalAvg / BASE_MATCH_GOALS;
    return (1.0 - TEMPO_WEIGHT) + TEMPO_WEIGHT * rawRatio;
}

double expectedGoals(const Team& team, const Team& opponent) {
    double matchTempo = 0.5 * (teamStyleTempo(team) + teamStyleTempo(opponent));
    double eloDiff = team.elo - opponent.elo;
    return BASE_GOALS * matchTempo * std::exp(ELO_FACTOR * eloDiff / 400.0);
}

double penaltyWinChance(const Team& team, const Team& opponent) {
    double sum = team.penaltyWR + opponent.penaltyWR;
    if (sum <= 0.0) {
        return 0.5;
    }
    return team.penaltyWR / sum;
}

static double quarterChanceFromExpected(double expected) {
    return 1.0 - std::exp(-expected / QUARTERS);
}

static void computeMatchQuarterChances(const Team& homeTeam, const Team& awayTeam,
                                       double& homeChance, double& awayChance) {
    double baseMatch = BASE_GOALS * 0.5 * (teamStyleTempo(homeTeam) + teamStyleTempo(awayTeam));
    double eloDiff = homeTeam.elo - awayTeam.elo;
    double eloRatio = std::exp(ELO_FACTOR * eloDiff / 400.0);

    double homeExpected = baseMatch * eloRatio;
    double awayExpected = baseMatch / eloRatio;

    homeChance = quarterChanceFromExpected(homeExpected);
    awayChance = quarterChanceFromExpected(awayExpected);
}

static int simulateGoalsFromChance(double chancePerQuarter, int quarters, std::mt19937_64& rng) {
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
    const Team& homeTeam = teams[static_cast<size_t>(home)];
    const Team& awayTeam = teams[static_cast<size_t>(away)];

    double homeChance = 0.0;
    double awayChance = 0.0;
    computeMatchQuarterChances(homeTeam, awayTeam, homeChance, awayChance);

    MatchResult result;
    result.home = home;
    result.away = away;
    result.homeGoals = simulateGoalsFromChance(homeChance, QUARTERS, rng);
    result.awayGoals = simulateGoalsFromChance(awayChance, QUARTERS, rng);
    setWinner(result);
    return result;
}

MatchResult simulateKnockoutMatch(const std::vector<Team>& teams, int home, int away, std::mt19937_64& rng) {
    const Team& homeTeam = teams[static_cast<size_t>(home)];
    const Team& awayTeam = teams[static_cast<size_t>(away)];

    double homeChance = 0.0;
    double awayChance = 0.0;
    computeMatchQuarterChances(homeTeam, awayTeam, homeChance, awayChance);

    MatchResult result;
    result.home = home;
    result.away = away;
    result.homeGoals = simulateGoalsFromChance(homeChance, QUARTERS, rng);
    result.awayGoals = simulateGoalsFromChance(awayChance, QUARTERS, rng);
    setWinner(result);
    if (result.winner != -1) {
        return result;
    }

    result.extraTime = true;
    result.homeGoals += simulateGoalsFromChance(homeChance, EXTRA_TIME_QUARTERS, rng);
    result.awayGoals += simulateGoalsFromChance(awayChance, EXTRA_TIME_QUARTERS, rng);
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
