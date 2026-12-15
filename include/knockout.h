#pragma once

#include <array>
#include <random>
#include <vector>

#include "group.h"
#include "match.h"
#include "team.h"

struct KnockoutResult {
    std::array<int, 16> roundOf16Teams = {};
    std::array<int, 8> quarterFinalTeams = {};
    std::array<int, 4> semiFinalTeams = {};
    std::array<int, 2> finalTeams = {};
    int champion = -1;

    std::array<MatchResult, 8> roundOf16Matches = {};
    std::array<MatchResult, 4> quarterFinalMatches = {};
    std::array<MatchResult, 2> semiFinalMatches = {};
    MatchResult finalMatch;
};

std::array<GroupStanding, 4> selectBestThirdPlaced(const std::array<Group, 6>& groups,
                                                   std::mt19937_64& rng);

KnockoutResult simulateKnockout(const std::array<Group, 6>& groups,
                                const std::vector<Team>& teams,
                                std::mt19937_64& rng);
