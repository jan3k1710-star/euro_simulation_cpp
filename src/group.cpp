#include "group.h"

#include <algorithm>
#include <iostream>

static GroupStanding& findStanding(std::vector<GroupStanding>& table, int team) {
    for (GroupStanding& row : table) {
        if (row.team == team) {
            return row;
        }
    }
    return table[0];
}

static void addResult(GroupStanding& row, int scored, int conceded) {
    row.played++;
    row.goalsFor += scored;
    row.goalsAgainst += conceded;

    if (scored > conceded) {
        row.wins++;
        row.points += 3;
    } else if (scored == conceded) {
        row.draws++;
        row.points += 1;
    } else {
        row.losses++;
    }
}

static bool isBetter(const GroupStanding& a, const GroupStanding& b) {
    if (a.points != b.points) {
        return a.points > b.points;
    }
    if (a.goalDifference() != b.goalDifference()) {
        return a.goalDifference() > b.goalDifference();
    }
    
    return a.goalsFor > b.goalsFor;
}

Group simulateGroup(const std::string& name, const std::vector<int>& groupTeams, const std::vector<Team>& teams, std::mt19937_64& rng) {
    Group group;
    group.name = name;
    group.teams = groupTeams;

    for (int team : groupTeams) {
        GroupStanding row;
        row.team = team;
        group.table.push_back(row);
    }

    for (int i = 0; i < groupTeams.size(); i++) {
        for (int j = i + 1; j < groupTeams.size(); j++) {
            MatchResult match = simulateMatch(teams, groupTeams[i], groupTeams[j], rng);
            group.matches.push_back(match);

            addResult(findStanding(group.table, match.home), match.homeGoals, match.awayGoals);
            addResult(findStanding(group.table, match.away), match.awayGoals, match.homeGoals);
        }
    }

    std::shuffle(group.table.begin(), group.table.end(), rng);
    std::stable_sort(group.table.begin(), group.table.end(), isBetter);

    return group;
}

void printGroup(const Group& group, const std::vector<Team>& teams) {
    std::cout << "Grupa " << group.name << "\n";

    for (const MatchResult& match : group.matches) {
        std::cout << "  " << teams[match.home].code << " "
                  << match.homeGoals << ":" << match.awayGoals << " "
                  << teams[match.away].code << "\n";
    }

    std::cout << "\nmiejsce druzyna mecze wygr remis przegr bramki pkt\n";
    for (size_t i = 0; i < group.table.size(); i++) {
        const GroupStanding& row = group.table[i];
        std::cout << i + 1 << ". "
                  << teams[row.team].code << " "
                  << row.played << " "
                  << row.wins << " "
                  << row.draws << " "
                  << row.losses << " "
                  << row.goalsFor << ":" << row.goalsAgainst << " "
                  << row.points << "\n";
    }
}
