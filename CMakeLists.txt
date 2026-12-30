cmake_minimum_required(VERSION 3.20)
project(MultithreadedKernelSimulator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# 1. Fetch nlohmann_json
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

# 2. Fetch GoogleTest
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
# Prevent GoogleTest from overriding parent compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(nlohmann_json googletest)

# Core simulator library
add_library(kernel_core STATIC
    src/pcb/PCB.cpp
    src/scheduler/Scheduler.cpp
    src/kernel/KernelSimulator.cpp
    src/memory/PageTable.cpp
    src/memory/MemoryManager.cpp
    src/resources/ResourceManager.cpp
)

target_include_directories(kernel_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(kernel_core PUBLIC nlohmann_json::nlohmann_json)

if(NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(kernel_core PUBLIC Threads::Threads)
endif()

if(MSVC)
    target_compile_options(kernel_core PRIVATE /W4 /O2)
else()
    target_compile_options(kernel_core PRIVATE -Wall -Wextra -O2)
endif()

# Main Simulator Executable
add_executable(kernel_sim src/main.cpp)
target_link_libraries(kernel_sim PRIVATE kernel_core)

# GoogleTest Suite
enable_testing()
add_executable(kernel_tests
    tests/test_pcb.cpp
    tests/test_memory.cpp
    tests/test_scheduler.cpp
    tests/test_resources.cpp
)
target_link_libraries(kernel_tests PRIVATE kernel_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(kernel_tests)
foreach(p fcfs rr priority mlfq)
    add_test(NAME e2e_${p} COMMAND kernel_sim --policy ${p} --tick-ms 0 --workload ${CMAKE_SOURCE_DIR}/tests/workload.json)
endforeach()