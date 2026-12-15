#include "modifiers.h"

std::vector<TeamModifier> buildDefaultModifiers(const std::string& hostCode) {
    std::vector<TeamModifier> modifiers;

    if (!hostCode.empty()) {
        TeamModifier hostMod;
        hostMod.teamCode = hostCode;
        hostMod.eloDelta = HOST_ELO_BONUS;
        hostMod.penaltyBonus = 0.0;
        modifiers.push_back(hostMod);
    }

    // Miejsce na ręczne wyjątki dla konkretnych reprezentacji, np.:
    // modifiers.push_back({"FR", -35.0, 0.0}); // osłabienie kadrowe

    return modifiers;
}

void applyStaticModifiers(std::vector<Team>& teams,
                          const std::vector<TeamModifier>& modifiers) {
    for (const TeamModifier& mod : modifiers) {
        for (Team& team : teams) {
            if (team.code == mod.teamCode) {
                team.elo += mod.eloDelta;
                team.penaltyWR += mod.penaltyBonus;
                if (team.penaltyWR < 0.05) {
                    team.penaltyWR = 0.05;
                }
                if (team.penaltyWR > 0.95) {
                    team.penaltyWR = 0.95;
                }
            }
        }
    }
}

void applyTournamentVolatility(const std::vector<Team>& baseTeams,
                               const std::array<int, 24>& activeTeams,
                               std::vector<Team>& workingTeams,
                               std::mt19937_64& rng) {
    for (int teamId : activeTeams) {
        size_t idx = static_cast<size_t>(teamId);
        double baseElo = baseTeams[idx].elo;
        double vol = baseTeams[idx].volatility;
        if (vol > 0.0) {
            std::normal_distribution<double> formDist(0.0, VOLATILITY_ELO_SCALE * vol);
            workingTeams[idx].elo = baseElo + formDist(rng);
        } else {
            workingTeams[idx].elo = baseElo;
        }
    }
}
