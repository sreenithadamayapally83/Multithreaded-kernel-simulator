#include "../include/kernel/KernelSimulator.hpp"
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    SchedulingPolicy policy = SchedulingPolicy::ROUND_ROBIN;
    int quantum = 2;
    int tickDelayMs = 100;
    std::string workloadPath = "logs/workload.json";

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--policy" && i + 1 < argc)
        {
            std::string val = argv[++i];
            if (val == "fcfs") policy = SchedulingPolicy::FCFS;
            else if (val == "rr") policy = SchedulingPolicy::ROUND_ROBIN;
            else if (val == "priority") policy = SchedulingPolicy::PRIORITY_AGING;
            else if (val == "mlfq") policy = SchedulingPolicy::MLFQ;
            else
            {
                std::cerr << "Unknown policy: " << val << " (use fcfs | rr | priority | mlfq)\n";
                return 1;
            }
        }
        else if (arg == "--quantum" && i + 1 < argc)
        {
            quantum = std::stoi(argv[++i]);
        }
        else if (arg == "--tick-ms" && i + 1 < argc)
        {
            tickDelayMs = std::stoi(argv[++i]);
        }
        else if (arg == "--workload" && i + 1 < argc)
        {
            workloadPath = argv[++i];
        }
    }

    KernelSimulator kernel(policy, quantum, tickDelayMs);
    kernel.initializeSimulation(workloadPath);
    kernel.runSimulation();
    return 0;
}
