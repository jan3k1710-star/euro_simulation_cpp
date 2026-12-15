#include "team.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

static std::vector<std::string> splitLine(const std::string& line, char separator) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, separator)) {
        fields.push_back(field);
    }
    return fields;
}

std::vector<Team> loadTeams(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Nie można otworzyć pliku: " + path);
    }
    std::vector<Team> teams;
    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }

        std::vector<std::string> fields = splitLine(line, ';');
        if (fields.size() < 16) {
            throw std::runtime_error("Za mało kolumn w wierszu: " + line);
        }

        Team team;
        team.code = fields[1];
        team.elo = std::stod(fields[2]);
        team.avgGF = std::stod(fields[10]);
        team.avgGA = std::stod(fields[11]);
        team.volatility = std::stod(fields[12]);
        team.penaltyWR = std::stod(fields[15]);
        teams.push_back(team);
    }

    return teams;
}

std::map<std::string, int> buildTeamIndex(const std::vector<Team>& teams) {
    std::map<std::string, int> index;
    for (size_t i = 0; i < teams.size(); i++) {
        index[teams[i].code] = static_cast<int>(i);
    }
    return index;
}
