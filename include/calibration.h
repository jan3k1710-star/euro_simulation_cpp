#pragma once

#include <random>

double eloExpectedScore(double eloDiff);
void runCalibration(int matchesPerRow, std::mt19937_64& rng);
