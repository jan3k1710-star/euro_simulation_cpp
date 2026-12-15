#pragma once

#include <map>
#include <string>
#include <vector>

struct Team {
    std::string code;
    double elo = 0.0;
    double avgGF = 1.4;
    double avgGA = 1.4;
    double volatility = 0.0;
    double penaltyWR = 0.5;
};

std::vector<Team> loadTeams(const std::string& path);
std::map<std::string, int> buildTeamIndex(const std::vector<Team>& teams);
