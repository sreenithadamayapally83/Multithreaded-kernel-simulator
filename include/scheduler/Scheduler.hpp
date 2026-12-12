#pragma once

#include <deque>
#include <array>
#include <string>
#include "../pcb/PCB.hpp"
#include "../common/Enums.hpp"
#include "../sync/SyncPrimitives.hpp"

class Scheduler
{
private:
    SchedulingPolicy policy;
    int timeQuantum;
    int dispatchCounter;
    long long contextSwitches;

    std::deque<PCB*> readyQueue;
    std::array<std::deque<PCB*>, 3> mlfqQueues;

    mutable Mutex queueMutex;
    ConditionVariable queueCondVar;

public:
    explicit Scheduler(SchedulingPolicy policy = SchedulingPolicy::ROUND_ROBIN, int quantum = 2);

    void setPolicy(SchedulingPolicy newPolicy, int quantum = 2);
    SchedulingPolicy getPolicy() const;
    std::string getPolicyName() const;

    void addProcess(PCB* process);
    PCB* getNextProcess();
    int getQuantumForProcess(const PCB* process) const;
    void onQuantumExpired(PCB* process);

    bool isEmpty() const;
    long long getContextSwitches() const;
    void wakeupAll();
};
