#pragma once

#include <random>
#include <vector>

#include "team.h"

struct MatchResult {
    int home = -1;
    int away = -1;
    int homeGoals = 0;
    int awayGoals = 0;
};

double expectedGoals(const Team& team, const Team& opponent);
MatchResult simulateMatch(const std::vector<Team>& teams, int home, int away, std::mt19937_64& rng);
