#pragma once

#include <vector>
#include <pthread.h>
#include "../pcb/PCB.hpp"
#include "../scheduler/Scheduler.hpp"
#include "../memory/MemoryManager.hpp"
#include "../resources/ResourceManager.hpp"

class KernelSimulator
{
private:
    Scheduler scheduler;
    MemoryManager memoryManager;
    ResourceManager resourceManager; // NEW: Resource Management Subsystem
    std::vector<PCB*> allProcesses;
    bool isRunning;
    pthread_t cpuThread;

    static void* cpuWorkerRoutine(void* arg);
    void runCpuCore();

public:
    KernelSimulator();
    ~KernelSimulator();

    void initializeSimulation();
    void runSimulation();
};