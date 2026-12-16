cmake_minimum_required(VERSION 3.10)
project(KnapsackProject CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)   # -O2 : indispensable pour des mesures de temps réalistes
endif()

include_directories(include)

# Bibliothèque commune : les 8 algorithmes + la lecture du dataset.
# (GLOB : après l'ajout d'un nouveau fichier dans src/algorithms, relancer "cmake ..")
file(GLOB ALGO_SOURCES src/algorithms/*.cpp)
add_library(knapsack_lib STATIC ${ALGO_SOURCES} src/dataset.cpp)
if(WIN32)
  target_link_libraries(knapsack_lib psapi)   # mesure mémoire sous Windows
endif()
if(MSVC)
  target_compile_options(knapsack_lib PRIVATE /W3)
else()
  target_compile_options(knapsack_lib PRIVATE -Wall -Wextra)
endif()

# Programme principal et tests
add_executable(knapsack_main src/main.cpp)
add_executable(test_small tests/test_small.cpp)
add_executable(test_dp tests/test_dp.cpp)
add_executable(test_real tests/test_real.cpp)
add_executable(crosscheck src/crosscheck.cpp)

# Bancs de mesure (un programme par membre)
add_executable(bench_dfs src/bench_dfs.cpp)                              # A
add_executable(bench_dfs_all src/bench_dfs_all.cpp)                      # A
add_executable(bench_bfs src/bench_bfs.cpp)                              # B
add_executable(run_dp tools/run_dp.cpp)                                  # C
add_executable(bench_greedy src/bench_greedy.cpp src/greedy_verify.cpp)  # D

foreach(prog knapsack_main test_small test_dp test_real crosscheck
             bench_dfs bench_dfs_all bench_bfs run_dp bench_greedy)
  target_link_libraries(${prog} knapsack_lib)
endforeach()

# Pile de 256 Mo : la DP top-down est récursive (profondeur n, jusqu'à 10 000)
if(WIN32 AND NOT MSVC)
  foreach(prog run_dp test_real)
    target_link_options(${prog} PRIVATE "-Wl,--stack,268435456")
  endforeach()
endif()
