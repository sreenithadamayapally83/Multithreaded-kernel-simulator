#pragma once

#include <vector>
#include <string>
#include "../pcb/PCB.hpp"
#include "../scheduler/Scheduler.hpp"
#include "../memory/MemoryManager.hpp"
#include "../resources/ResourceManager.hpp"
#include "../sync/SyncPrimitives.hpp"

class KernelSimulator
{
private:
    Scheduler scheduler;
    MemoryManager memoryManager;
    ResourceManager resourceManager;
    std::vector<PCB*> allProcesses;
    bool isRunning;
    int tickDelayMs;
    KernelThread cpuThread;

    static void* cpuWorkerRoutine(void* arg);
    void runCpuCore();

public:
    KernelSimulator(SchedulingPolicy policy = SchedulingPolicy::ROUND_ROBIN,
                    int quantum = 2,
                    int tickDelayMs = 100);
    ~KernelSimulator();

    void initializeSimulation(const std::string& workloadPath = "logs/workload.json");
    void runSimulation();
};
