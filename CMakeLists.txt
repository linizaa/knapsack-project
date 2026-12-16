cmake_minimum_required(VERSION 3.10)
project(KnapsackProject CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)   # -O2 : indispensable pour des mesures de temps réalistes
endif()

include_directories(include)

# NB : si vous ajoutez un nouveau .cpp dans src/algorithms, relancez "cmake .." (GLOB).
file(GLOB ALGO_SOURCES src/algorithms/*.cpp)
add_library(knapsack_lib STATIC ${ALGO_SOURCES} src/dataset.cpp)
if(WIN32)
  target_link_libraries(knapsack_lib psapi)   # mesure mémoire sous Windows
endif()

add_executable(knapsack_main src/main.cpp)
target_link_libraries(knapsack_main knapsack_lib)

add_executable(bench_bfs src/bench_bfs.cpp)
target_link_libraries(bench_bfs knapsack_lib)

add_executable(test_small tests/test_small.cpp)
target_link_libraries(test_small knapsack_lib)

if(MSVC)
  target_compile_options(knapsack_lib PRIVATE /W3)
else()
  target_compile_options(knapsack_lib PRIVATE -Wall -Wextra)
endif()
