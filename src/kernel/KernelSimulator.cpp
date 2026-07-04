#include "../../include/kernel/KernelSimulator.hpp"
#include "../../include/common/Config.hpp"
#include "../../include/pcb/PCB.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <iomanip>
#include <fstream>
#include <nlohmann/json.hpp> 

// Enforce namespace globally for this file scope
using json = nlohmann::json;

KernelSimulator::KernelSimulator() 
    : memoryManager(Config::PHYSICAL_FRAMES), resourceManager(4), isRunning(false), cpuThread(0) {}

KernelSimulator::~KernelSimulator() {}

void KernelSimulator::initializeSimulation()
{
    std::cout << "[Kernel] Initializing Phase 5 Metric Benchmark Kernel...\n";
    std::string workloadPath = "logs/workload.json";
    
    std::ifstream file(workloadPath);
    if (!file.is_open())
    {
        std::cerr << "[Kernel Error] CRITICAL: Could not find workload file at " << workloadPath << "\n";
        std::cerr << "               Please run 'python3 scripts/workload_generator.py' first.\n";
        exit(1);
    }

    json workloadData;
    file >> workloadData;

    std::cout << "[Kernel] Loading processes from generated workload profile...\n";
    
    for (const auto& proc : workloadData["processes"])
    {
        int pid = proc["pid"];
        int burstTime = proc["burst_time"];
        
        PCB* p = new PCB(pid, burstTime);
        memoryManager.registerProcess(pid, Config::VIRTUAL_PAGES);
        scheduler.addProcess(p);
        
        allProcesses.push_back(p);
        std::cout << "  » Loaded PID " << pid << " [Burst: " << burstTime << "]\n";
    }
    std::cout << "[Kernel] Successfully registered " << allProcesses.size() << " processes to execution queue.\n\n";
}

void* KernelSimulator::cpuWorkerRoutine(void* arg)
{
    KernelSimulator* simulator = static_cast<KernelSimulator*>(arg);
    simulator->runCpuCore();
    return nullptr;
}

void KernelSimulator::runCpuCore()
{
    srand(static_cast<unsigned>(time(nullptr)));

    while (isRunning)
    {
        if (scheduler.isEmpty())
        {
            bool allDone = true;
            for (PCB* p : allProcesses)
            {
                if (!p->isFinished()) allDone = false;
            }
            if (allDone) break;
        }

        PCB* currentProcess = scheduler.getNextProcess();
        
        if (currentProcess != nullptr)
        {
            int pid = currentProcess->getPID();
            
            // Dynamic deadlock-free resource demands 
            std::vector<int> neededResources;
            if (pid % 3 == 0) neededResources = {1, 0}; 
            else if (pid % 3 == 1) neededResources = {2, 3};
            else neededResources = {0, 2, 3};

            resourceManager.acquireResourceOrdered(pid, neededResources);

            size_t targetPage = rand() % Config::VIRTUAL_PAGES;
            size_t virtualAddress = (targetPage * Config::PAGE_SIZE) + (rand() % 100);
            
            memoryManager.accessMemory(pid, virtualAddress, currentProcess);

            currentProcess->run();

            std::this_thread::sleep_for(std::chrono::milliseconds(Config::SIMULATION_SPEED_MS));

            resourceManager.releaseResources(pid, neededResources);

            if (!currentProcess->isFinished())
            {
                scheduler.addProcess(currentProcess);
            }
            else
            {
                memoryManager.unregisterProcess(pid);
            }
        }
    }
}

void KernelSimulator::runSimulation()
{
    std::cout << "\n[Kernel] Spawning Threads and Launching Benchmark Performance Suites\n";
    
    auto startTime = std::chrono::steady_clock::now();
    isRunning = true;

    pthread_create(&cpuThread, nullptr, &KernelSimulator::cpuWorkerRoutine, this);
    pthread_join(cpuThread, nullptr);
    
    auto endTime = std::chrono::steady_clock::now();
    isRunning = false;
    
    long long totalDurationMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();

    std::cout << "                     SYSTEM PERFORMANCE METRICS                     \n";
    std::cout << std::left << std::setw(6) << "PID" 
              << std::setw(12) << "Burst Time" 
              << std::setw(16) << "Turnaround (ms)" 
              << std::setw(14) << "Latency (ms)" 
              << "Page Faults\n";

    double totalWait = 0, totalTurnaround = 0, totalFaults = 0;
    
    for (PCB* p : allProcesses)
    {
        std::cout << std::left << std::setw(6) << p->getPID()
                  << std::setw(12) << p->getBurstTime()
                  << std::setw(16) << p->getTurnaroundTimeMs()
                  << std::setw(14) << p->getWaitTimeMs()
                  << p->getPageFaults() << "\n";

        totalWait += p->getWaitTimeMs();
        totalTurnaround += p->getTurnaroundTimeMs();
        totalFaults += p->getPageFaults();
    }

    double throughput = (static_cast<double>(allProcesses.size()) / totalDurationMs) * 1000.0;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "System Execution Throughput : " << throughput << " processes/sec\n";
    std::cout << "Average Queue Latency       : " << (totalWait / allProcesses.size()) << " ms\n";
    std::cout << "Average Turnaround Duration : " << (totalTurnaround / allProcesses.size()) << " ms\n";
    std::cout << "Total Page Fault Interrupts : " << static_cast<int>(totalFaults) << " faults\n";

    for (PCB* p : allProcesses) delete p;
    allProcesses.clear();
}