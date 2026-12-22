cmake_minimum_required(VERSION 3.16)
project(ManufacturingProductionMonitoring VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

include_directories(include)

set(CORE_SOURCES
    src/Validation.cpp
    src/ProductionManager.cpp
    src/SearchAlgorithms.cpp
    src/SortingAlgorithms.cpp
    src/ReportGenerator.cpp
    src/Benchmark.cpp
)

add_executable(production_monitor
    src/main.cpp
    ${CORE_SOURCES}
)

add_executable(test_runner
    tests/test_main.cpp
    tests/test_cases.cpp
    ${CORE_SOURCES}
)
