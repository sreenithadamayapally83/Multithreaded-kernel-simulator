#pragma once
#include <cstddef>

namespace Config 
{
    constexpr int DEFAULT_BURST_TIME = 5;
    constexpr int SIMULATION_SPEED_MS = 100;

    // Memory Architecture Settings
    constexpr size_t PAGE_SIZE = 4096;   // 4 KB Pages
    constexpr size_t PHYSICAL_FRAMES = 4;// Strictly limited RAM to 4 Frames for testing eviction
    constexpr size_t VIRTUAL_PAGES = 8;  // 8 Pages available per process space
}