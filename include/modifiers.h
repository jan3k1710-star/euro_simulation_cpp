#pragma once

#include <array>
#include <random>
#include <string>
#include <vector>

#include "team.h"

const double HOST_ELO_BONUS = 60.0;
const double VOLATILITY_ELO_SCALE = 25.0;

struct TeamModifier {
    std::string teamCode;
    double eloDelta = 0.0;
    double penaltyBonus = 0.0;
};

std::vector<TeamModifier> buildDefaultModifiers(const std::string& hostCode);

void applyStaticModifiers(std::vector<Team>& teams,
                          const std::vector<TeamModifier>& modifiers);

void applyTournamentVolatility(const std::vector<Team>& baseTeams,
                               const std::array<int, 24>& activeTeams,
                               std::vector<Team>& workingTeams,
                               std::mt19937_64& rng);
