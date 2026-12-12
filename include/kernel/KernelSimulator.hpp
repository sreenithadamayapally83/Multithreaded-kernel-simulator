#pragma once

#include <vector>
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
    KernelThread cpuThread;

    static void* cpuWorkerRoutine(void* arg);
    void runCpuCore();

public:
    KernelSimulator();
    ~KernelSimulator();

    void initializeSimulation();
    void runSimulation();
};