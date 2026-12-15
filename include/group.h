#pragma once

#include <array>
#include <random>
#include <vector>

#include "match.h"
#include "team.h"

struct GroupStanding {
    int team = -1;
    int groupIndex = -1;
    int played = 0;
    int wins = 0;
    int draws = 0;
    int losses = 0;
    int goalsFor = 0;
    int goalsAgainst = 0;
    int points = 0;

    int goalDifference() const { return goalsFor - goalsAgainst; }
};

struct Group {
    int index = -1;
    char name = 'A';
    std::array<int, 4> teams = {};
    std::array<MatchResult, 6> matches = {};
    std::array<GroupStanding, 4> table = {};
};

Group simulateGroup(int groupIndex, char name, const std::array<int, 4>& groupTeams,
                    const std::vector<Team>& teams, std::mt19937_64& rng);
void printGroup(const Group& group, const std::vector<Team>& teams);
