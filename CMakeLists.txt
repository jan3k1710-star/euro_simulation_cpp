cmake_minimum_required(VERSION 3.16)

project(EuroSimulation
    VERSION 0.1.0
    DESCRIPTION "Symulacja Monte Carlo Mistrzostw Europy w piłce nożnej"
    LANGUAGES CXX
)

# --- Standard C++ -----------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# compile_commands.json dla IDE (VS Code / clangd)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Domyślnie Release — 100 000 symulacji w Debug działa wyraźnie wolniej
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Typ builda" FORCE)
endif()

# --- Źródła -----------------------------------------------------------------
# Nowe pliki .cpp dopisujemy tutaj (nagłówki trzymamy w include/).
set(EURO_SOURCES
    src/main.cpp
    src/team.cpp
    src/match.cpp
    src/calibration.cpp
    src/group.cpp
    src/knockout.cpp
    src/modifiers.cpp
    src/report.cpp
)

add_executable(euro_sim ${EURO_SOURCES})

target_include_directories(euro_sim PRIVATE ${CMAKE_SOURCE_DIR}/include)

# Ścieżka do katalogu data/, żeby program znajdował CSV niezależnie od tego,
# z którego katalogu go uruchomimy.
target_compile_definitions(euro_sim PRIVATE
    EURO_DATA_DIR="${CMAKE_SOURCE_DIR}/data"
)

# --- Ostrzeżenia kompilatora ------------------------------------------------
if(MSVC)
    target_compile_options(euro_sim PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(euro_sim PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()
