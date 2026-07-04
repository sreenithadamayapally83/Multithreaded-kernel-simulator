#pragma once

#include "../common/Enums.hpp"
#include <chrono>

class PCB
{
private:
    int pid;
    ProcessState state;
    int burstTime;
    int remainingTime;

    // PHASE 5: Metrics Performance Tracking
    std::chrono::steady_clock::time_point creationTime;
    std::chrono::steady_clock::time_point terminationTime;
    long long totalWaitTimeMs; // Aggregated time spent in READY state
    std::chrono::steady_clock::time_point lastReadyTimestamp;
    int pageFaultCount;

public:
    PCB(int pid, int burstTime);

    void run();
    bool isFinished() const;
    int getPID() const;
    ProcessState getState() const;
    void setState(ProcessState newState);
    int getBurstTime() const;

    // PHASE 5: Metric Accessors
    void incrementPageFaults();
    int getPageFaults() const;
    void markTerminated();
    long long getTurnaroundTimeMs() const;
    long long getWaitTimeMs() const;
};