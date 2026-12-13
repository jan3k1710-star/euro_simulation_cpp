#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    // Ścieżkę do pliku z drużynami można podać jako argument;
    // domyślnie bierzemy data/europe_master_teams.csv z repozytorium.
    const std::string teamsPath =
        (argc > 1) ? argv[1] : std::string(EURO_DATA_DIR) + "/europe_master_teams.csv";

    std::ifstream file(teamsPath);
    if (!file) {
        std::cerr << "Nie mogę otworzyć pliku: " << teamsPath << '\n';
        return 1;
    }

    std::string header;
    std::getline(file, header);

    int rows = 0;
    for (std::string line; std::getline(file, line);) {
        if (!line.empty()) {
            ++rows;
        }
    }

    std::cout << "Euro simulation — środowisko działa.\n"
              << "Plik: " << teamsPath << '\n'
              << "Wczytano " << rows << " drużyn.\n";
    return 0;
}
