#include "group.h"

#include <algorithm>
#include <cstddef>
#include <iostream>

struct TiedEntry {
    GroupStanding standing;
    int h2hPoints = 0;
    int h2hGF = 0;
    int h2hGA = 0;

    int h2hGD() const { return h2hGF - h2hGA; }
};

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

static bool compareByPoints(const GroupStanding& a, const GroupStanding& b) {
    return a.points > b.points;
}

static bool compareByH2H(const TiedEntry& a, const TiedEntry& b) {
    if (a.h2hPoints != b.h2hPoints) {
        return a.h2hPoints > b.h2hPoints;
    }
    if (a.h2hGD() != b.h2hGD()) {
        return a.h2hGD() > b.h2hGD();
    }
    return a.h2hGF > b.h2hGF;
}

static bool sameH2H(const TiedEntry& a, const TiedEntry& b) {
    return a.h2hPoints == b.h2hPoints &&
           a.h2hGD() == b.h2hGD() &&
           a.h2hGF == b.h2hGF;
}

static bool compareByOverall(const GroupStanding& a, const GroupStanding& b) {
    if (a.goalDifference() != b.goalDifference()) {
        return a.goalDifference() > b.goalDifference();
    }
    if (a.goalsFor != b.goalsFor) {
        return a.goalsFor > b.goalsFor;
    }
    return a.wins > b.wins;
}

static bool sameOverall(const GroupStanding& a, const GroupStanding& b) {
    return a.goalDifference() == b.goalDifference() &&
           a.goalsFor == b.goalsFor &&
           a.wins == b.wins;
}

static int findInEntries(const std::array<TiedEntry, 4>& entries, size_t count, int team) {
    for (size_t i = 0; i < count; i++) {
        if (entries[i].standing.team == team) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static void resolveByOverallCriteria(std::array<GroupStanding, 4>& table,
                                     size_t start, size_t end,
                                     std::mt19937_64& rng) {
    std::ptrdiff_t s = static_cast<std::ptrdiff_t>(start);
    std::ptrdiff_t e = static_cast<std::ptrdiff_t>(end);
    std::sort(table.begin() + s, table.begin() + e, compareByOverall);

    size_t runStart = start;
    while (runStart < end) {
        size_t runEnd = runStart + 1;
        while (runEnd < end && sameOverall(table[runStart], table[runEnd])) {
            runEnd++;
        }
        if (runEnd - runStart >= 2) {
            std::ptrdiff_t rs = static_cast<std::ptrdiff_t>(runStart);
            std::ptrdiff_t re = static_cast<std::ptrdiff_t>(runEnd);
            std::shuffle(table.begin() + rs, table.begin() + re, rng);
        }
        runStart = runEnd;
    }
}

static void resolveTiedSubgroup(std::array<GroupStanding, 4>& table,
                                size_t start, size_t end,
                                const std::array<MatchResult, 6>& matches,
                                std::mt19937_64& rng) {
    size_t count = end - start;
    std::array<TiedEntry, 4> entries = {};
    for (size_t i = 0; i < count; i++) {
        entries[i].standing = table[start + i];
    }

    for (const MatchResult& match : matches) {
        int homeIdx = findInEntries(entries, count, match.home);
        int awayIdx = findInEntries(entries, count, match.away);
        if (homeIdx != -1 && awayIdx != -1) {
            TiedEntry& homeEntry = entries[static_cast<size_t>(homeIdx)];
            TiedEntry& awayEntry = entries[static_cast<size_t>(awayIdx)];

            homeEntry.h2hGF += match.homeGoals;
            homeEntry.h2hGA += match.awayGoals;
            awayEntry.h2hGF += match.awayGoals;
            awayEntry.h2hGA += match.homeGoals;

            if (match.homeGoals > match.awayGoals) {
                homeEntry.h2hPoints += 3;
            } else if (match.homeGoals < match.awayGoals) {
                awayEntry.h2hPoints += 3;
            } else {
                homeEntry.h2hPoints += 1;
                awayEntry.h2hPoints += 1;
            }
        }
    }

    std::sort(entries.begin(), entries.begin() + static_cast<std::ptrdiff_t>(count), compareByH2H);
    for (size_t i = 0; i < count; i++) {
        table[start + i] = entries[i].standing;
    }

    size_t subStart = 0;
    while (subStart < count) {
        size_t subEnd = subStart + 1;
        while (subEnd < count && sameH2H(entries[subStart], entries[subEnd])) {
            subEnd++;
        }
        size_t subCount = subEnd - subStart;
        if (subCount == count) {
            resolveByOverallCriteria(table, start, end, rng);
        } else if (subCount >= 2) {
            // Ponowne zastosowanie H2H wyłącznie dla zawężonej podgrupy (Art. 20.01(d) UEFA)
            resolveTiedSubgroup(table, start + subStart, start + subEnd, matches, rng);
        }
        subStart = subEnd;
    }
}

Group simulateGroup(int groupIndex, char name, const std::array<int, 4>& groupTeams,
                    const std::vector<Team>& teams, std::mt19937_64& rng) {
    Group group;
    group.index = groupIndex;
    group.name = name;
    group.teams = groupTeams;

    for (size_t i = 0; i < 4; i++) {
        group.table[i].team = groupTeams[i];
        group.table[i].groupIndex = groupIndex;
    }

    size_t matchIdx = 0;
    for (size_t i = 0; i < 4; i++) {
        for (size_t j = i + 1; j < 4; j++) {
            MatchResult match = simulateMatch(teams, groupTeams[i], groupTeams[j], rng);
            group.matches[matchIdx] = match;
            matchIdx++;

            addResult(group.table[i], match.homeGoals, match.awayGoals);
            addResult(group.table[j], match.awayGoals, match.homeGoals);
        }
    }

    std::sort(group.table.begin(), group.table.end(), compareByPoints);

    size_t start = 0;
    while (start < 4) {
        size_t end = start + 1;
        while (end < 4 && group.table[end].points == group.table[start].points) {
            end++;
        }
        if (end - start >= 2) {
            resolveTiedSubgroup(group.table, start, end, group.matches, rng);
        }
        start = end;
    }

    return group;
}

void printGroup(const Group& group, const std::vector<Team>& teams) {
    std::cout << "Grupa " << group.name << "\n";

    for (const MatchResult& match : group.matches) {
        std::cout << "  " << teams[static_cast<size_t>(match.home)].code << " "
                  << match.homeGoals << ":" << match.awayGoals << " "
                  << teams[static_cast<size_t>(match.away)].code << "\n";
    }

    std::cout << "\nmiejsce druzyna mecze wygr remis przegr bramki pkt\n";
    for (size_t i = 0; i < group.table.size(); i++) {
        const GroupStanding& row = group.table[i];
        std::cout << i + 1 << ". "
                  << teams[static_cast<size_t>(row.team)].code << " "
                  << row.played << " "
                  << row.wins << " "
                  << row.draws << " "
                  << row.losses << " "
                  << row.goalsFor << ":" << row.goalsAgainst << " "
                  << row.points << "\n";
    }
}
