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
    int basePriority;
    int effectivePriority;
    int mlfqLevel;
    int readyWaitTicks;

    // Telemetry & Scheduling Metrics
    std::chrono::steady_clock::time_point creationTime;
    std::chrono::steady_clock::time_point firstDispatchTime;
    std::chrono::steady_clock::time_point terminationTime;
    bool hasStarted;
    long long totalWaitTimeMs;
    std::chrono::steady_clock::time_point lastReadyTimestamp;
    int pageFaultCount;

public:
    PCB(int pid, int burstTime, int priority = 5);

    void run();
    bool isFinished() const;
    int getPID() const;
    ProcessState getState() const;
    void setState(ProcessState newState);
    int getBurstTime() const;
    int getRemainingTime() const;

    // Priority & MLFQ accessors
    int getBasePriority() const;
    int getEffectivePriority() const;
    void incrementWaitTickAndAge(int agingInterval = 3);
    void resetAging();
    int getMlfqLevel() const;
    void demoteMlfqLevel(int maxLevel = 2);
    void boostMlfqToTop();

    // Metric Accessors
    void incrementPageFaults();
    int getPageFaults() const;
    void markTerminated();
    long long getTurnaroundTimeMs() const;
    long long getWaitTimeMs() const;
    long long getResponseTimeMs() const;
};
