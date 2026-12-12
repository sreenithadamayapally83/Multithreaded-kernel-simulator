#include "../../include/kernel/KernelSimulator.hpp"
#include "../../include/common/Config.hpp"
#include "../../include/pcb/PCB.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

KernelSimulator::KernelSimulator(SchedulingPolicy policy, int quantum, int tickDelayMs)
    : scheduler(policy, quantum),
      memoryManager(Config::PHYSICAL_FRAMES),
      resourceManager(4),
      isRunning(false),
      tickDelayMs(tickDelayMs)
{}

KernelSimulator::~KernelSimulator()
{
    for (PCB* p : allProcesses)
    {
        delete p;
    }
    allProcesses.clear();
}

void KernelSimulator::initializeSimulation(const std::string& workloadPath)
{
    std::cout << "[Kernel] Initializing Benchmark Kernel [Policy: "
              << scheduler.getPolicyName() << "]...\n";

    std::ifstream file(workloadPath);
    if (!file.is_open())
    {
        std::cerr << "[Kernel Error] CRITICAL: Could not find workload file at " << workloadPath << "\n";
        std::cerr << "               Please run 'python scripts/workload_generator.py' first.\n";
        exit(1);
    }

    json workloadData;
    file >> workloadData;

    for (const auto& proc : workloadData["processes"])
    {
        int pid = proc["pid"];
        int burstTime = proc["burst_time"];
        int priority = proc.value("priority", 5);

        PCB* p = new PCB(pid, burstTime, priority);
        memoryManager.registerProcess(pid, Config::VIRTUAL_PAGES);
        scheduler.addProcess(p);

        allProcesses.push_back(p);
    }
    std::cout << "[Kernel] Registered " << allProcesses.size() << " processes to ready queue.\n";
}

void* KernelSimulator::cpuWorkerRoutine(void* arg)
{
    KernelSimulator* simulator = static_cast<KernelSimulator*>(arg);
    simulator->runCpuCore();
    return nullptr;
}

void KernelSimulator::runCpuCore()
{
    srand(42u); // Deterministic seed so policy comparisons use identical memory access patterns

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

            std::vector<int> neededResources;
            if (pid % 3 == 0) neededResources = {1, 0};
            else if (pid % 3 == 1) neededResources = {2, 3};
            else neededResources = {0, 2, 3};

            resourceManager.acquireResourceOrdered(pid, neededResources);

            int ticksToRun = scheduler.getQuantumForProcess(currentProcess);
            for (int t = 0; t < ticksToRun && !currentProcess->isFinished(); ++t)
            {
                size_t targetPage = rand() % Config::VIRTUAL_PAGES;
                size_t virtualAddress = (targetPage * Config::PAGE_SIZE) + (rand() % 100);

                memoryManager.accessMemory(pid, virtualAddress, currentProcess);
                currentProcess->run();

                if (tickDelayMs > 0)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(tickDelayMs));
                }
            }

            resourceManager.releaseResources(pid, neededResources);

            if (!currentProcess->isFinished())
            {
                scheduler.onQuantumExpired(currentProcess);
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
    auto startTime = std::chrono::steady_clock::now();
    isRunning = true;

    cpuThread.start(&KernelSimulator::cpuWorkerRoutine, this);
    cpuThread.join();

    auto endTime = std::chrono::steady_clock::now();
    isRunning = false;

    long long totalDurationMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    if (totalDurationMs == 0) totalDurationMs = 1;

    std::cout << "\n================ SYSTEM PERFORMANCE METRICS [" << scheduler.getPolicyName() << "] ================\n";
    std::cout << std::left << std::setw(6) << "PID"
              << std::setw(10) << "Prio"
              << std::setw(8) << "Burst"
              << std::setw(15) << "Turnaround(ms)"
              << std::setw(13) << "Wait(ms)"
              << std::setw(13) << "Resp(ms)"
              << "Page Faults\n";

    double totalWait = 0.0, totalTurnaround = 0.0, totalResponse = 0.0, totalFaults = 0.0;
    double sumX = 0.0, sumX2 = 0.0;
    const double n = static_cast<double>(allProcesses.size());

    for (PCB* p : allProcesses)
    {
        long long tat = std::max(1LL, p->getTurnaroundTimeMs());
        long long wait = p->getWaitTimeMs();
        long long resp = p->getResponseTimeMs();

        std::cout << std::left << std::setw(6) << p->getPID()
                  << std::setw(10) << p->getBasePriority()
                  << std::setw(8) << p->getBurstTime()
                  << std::setw(15) << tat
                  << std::setw(13) << wait
                  << std::setw(13) << resp
                  << p->getPageFaults() << "\n";

        totalWait += wait;
        totalTurnaround += tat;
        totalResponse += resp;
        totalFaults += p->getPageFaults();

        // Normalized service rate x_i = burst_time / turnaround_time for Jain's Fairness Index
        double xi = static_cast<double>(p->getBurstTime()) / static_cast<double>(tat);
        sumX += xi;
        sumX2 += xi * xi;
    }

    double throughput = (n / totalDurationMs) * 1000.0;
    double jainsFairness = (n > 0 && sumX2 > 0.0) ? ((sumX * sumX) / (n * sumX2)) : 1.0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "--------------------------------------------------------------------------\n";
    std::cout << "Scheduling Policy           : " << scheduler.getPolicyName() << "\n";
    std::cout << "System Execution Throughput : " << throughput << " processes/sec\n";
    std::cout << "Average Queue Latency       : " << (totalWait / n) << " ms\n";
    std::cout << "Average Response Time       : " << (totalResponse / n) << " ms\n";
    std::cout << "Average Turnaround Duration : " << (totalTurnaround / n) << " ms\n";
    std::cout << "Context Switches            : " << scheduler.getContextSwitches() << "\n";
    std::cout << "Jain's Fairness Index       : " << jainsFairness << " (1.000 = ideal)\n";
    std::cout << "Total Page Fault Interrupts : " << static_cast<int>(totalFaults) << " faults\n";
    std::cout << "==========================================================================\n";

    for (PCB* p : allProcesses) delete p;
    allProcesses.clear();
}
