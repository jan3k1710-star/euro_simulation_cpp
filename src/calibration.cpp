#include "calibration.h"

#include <cmath>
#include <iostream>
#include <vector>

#include "match.h"
#include "team.h"

double eloExpectedScore(double eloDiff) {
    return 1.0 / (1.0 + std::pow(10.0, -eloDiff / 400.0));
}

void runCalibration(int matchesPerRow, std::mt19937_64& rng) {
    std::vector<int> eloDiffs = {0, 100, 200, 300, 400, 600};

    std::cout << "Kalibracja (" << matchesPerRow << " meczow na wiersz)\n\n";
    std::cout << "roznica golA golB wygr remis przegr wynikSym wynikElo\n";

    for (int diff : eloDiffs) {
        // Neutralne wartości stylu (1.4 + 1.4 = 2.8 -> tempo 1.0) do czystej weryfikacji krzywej Elo
        Team strong;
        strong.code = "A";
        strong.elo = 1800 + diff;
        strong.avgGF = 1.4;
        strong.avgGA = 1.4;
        strong.volatility = 0.0;

        Team weak;
        weak.code = "B";
        weak.elo = 1800;
        weak.avgGF = 1.4;
        weak.avgGA = 1.4;
        weak.volatility = 0.0;

        std::vector<Team> teams = {strong, weak};

        int wins = 0;
        int draws = 0;
        int losses = 0;
        int goalsA = 0;
        int goalsB = 0;

        for (int i = 0; i < matchesPerRow; i++) {
            MatchResult match = simulateMatch(teams, 0, 1, rng);
            goalsA += match.homeGoals;
            goalsB += match.awayGoals;

            if (match.homeGoals > match.awayGoals) {
                wins++;
            } else if (match.homeGoals == match.awayGoals) {
                draws++;
            } else {
                losses++;
            }
        }

        double n = matchesPerRow;
        double simulatedScore = (wins + 0.5 * draws) / n;

        std::cout << diff << " "
                  << goalsA / n << " "
                  << goalsB / n << " "
                  << 100.0 * wins / n << "% "
                  << 100.0 * draws / n << "% "
                  << 100.0 * losses / n << "% "
                  << simulatedScore << " "
                  << eloExpectedScore(diff) << "\n";
    }
}
