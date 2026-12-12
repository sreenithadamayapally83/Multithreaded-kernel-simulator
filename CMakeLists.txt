cmake_minimum_required(VERSION 3.20)
project(MultithreadedKernelSimulator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Automatically fetch nlohmann_json (works cleanly on Windows & Linux without apt)
include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(nlohmann_json)

# Core simulator library (reused by both main executable and unit tests)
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