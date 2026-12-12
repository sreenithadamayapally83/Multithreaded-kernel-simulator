#include "../../include/scheduler/Scheduler.hpp"
#include <algorithm>

Scheduler::Scheduler(SchedulingPolicy policy, int quantum)
    : policy(policy), timeQuantum(std::max(1, quantum)), dispatchCounter(0), contextSwitches(0)
{}

void Scheduler::setPolicy(SchedulingPolicy newPolicy, int quantum)
{
    queueMutex.lock();
    policy = newPolicy;
    timeQuantum = std::max(1, quantum);
    dispatchCounter = 0;
    contextSwitches = 0;
    queueMutex.unlock();
}

SchedulingPolicy Scheduler::getPolicy() const
{
    return policy;
}

std::string Scheduler::getPolicyName() const
{
    switch (policy)
    {
        case SchedulingPolicy::FCFS:           return "FCFS";
        case SchedulingPolicy::ROUND_ROBIN:    return "RoundRobin(q=" + std::to_string(timeQuantum) + ")";
        case SchedulingPolicy::PRIORITY_AGING: return "PriorityAging";
        case SchedulingPolicy::MLFQ:           return "MLFQ(3-Level)";
    }
    return "Unknown";
}

void Scheduler::addProcess(PCB* process)
{
    queueMutex.lock();
    process->setState(ProcessState::READY);

    if (policy == SchedulingPolicy::MLFQ)
    {
        int lvl = std::clamp(process->getMlfqLevel(), 0, 2);
        mlfqQueues[lvl].push_back(process);
    }
    else
    {
        readyQueue.push_back(process);
    }

    queueMutex.unlock();
    queueCondVar.signal();
}

PCB* Scheduler::getNextProcess()
{
    queueMutex.lock();

    PCB* selected = nullptr;

    if (policy == SchedulingPolicy::MLFQ)
    {
        for (int lvl = 0; lvl < 3; ++lvl)
        {
            if (!mlfqQueues[lvl].empty())
            {
                selected = mlfqQueues[lvl].front();
                mlfqQueues[lvl].pop_front();
                break;
            }
        }
    }
    else if (policy == SchedulingPolicy::PRIORITY_AGING)
    {
        if (!readyQueue.empty())
        {
            auto bestIt = std::min_element(readyQueue.begin(), readyQueue.end(),
                [](const PCB* a, const PCB* b) {
                    if (a->getEffectivePriority() != b->getEffectivePriority())
                        return a->getEffectivePriority() < b->getEffectivePriority();
                    return a->getPID() < b->getPID();
                });
            selected = *bestIt;
            readyQueue.erase(bestIt);

            // Age all remaining ready processes to prevent starvation
            for (PCB* waiting : readyQueue)
            {
                waiting->incrementWaitTickAndAge(3);
            }
            selected->resetAging();
        }
    }
    else
    {
        // FCFS & Round Robin both pop from FIFO readyQueue
        if (!readyQueue.empty())
        {
            selected = readyQueue.front();
            readyQueue.pop_front();
        }
    }

    if (selected == nullptr)
    {
        queueMutex.unlock();
        return nullptr;
    }

    selected->setState(ProcessState::RUNNING);
    contextSwitches++;
    dispatchCounter++;

    // Periodic priority boost in MLFQ every 10 dispatches to prevent starvation
    if (policy == SchedulingPolicy::MLFQ && dispatchCounter % 10 == 0)
    {
        for (int lvl = 1; lvl < 3; ++lvl)
        {
            while (!mlfqQueues[lvl].empty())
            {
                PCB* p = mlfqQueues[lvl].front();
                mlfqQueues[lvl].pop_front();
                p->boostMlfqToTop();
                mlfqQueues[0].push_back(p);
            }
        }
    }

    queueMutex.unlock();
    return selected;
}

int Scheduler::getQuantumForProcess(const PCB* process) const
{
    if (!process) return 1;
    switch (policy)
    {
        case SchedulingPolicy::FCFS:
        case SchedulingPolicy::PRIORITY_AGING:
            return process->getRemainingTime(); // Run to completion
        case SchedulingPolicy::ROUND_ROBIN:
            return std::min(timeQuantum, process->getRemainingTime());
        case SchedulingPolicy::MLFQ:
        {
            int q = (process->getMlfqLevel() == 0) ? 1 : (process->getMlfqLevel() == 1 ? 2 : 4);
            return std::min(q, process->getRemainingTime());
        }
    }
    return 1;
}

void Scheduler::onQuantumExpired(PCB* process)
{
    if (!process || process->isFinished()) return;
    if (policy == SchedulingPolicy::MLFQ)
    {
        process->demoteMlfqLevel(2);
    }
    addProcess(process);
}

bool Scheduler::isEmpty() const
{
    queueMutex.lock();
    bool empty = readyQueue.empty() &&
                 mlfqQueues[0].empty() &&
                 mlfqQueues[1].empty() &&
                 mlfqQueues[2].empty();
    queueMutex.unlock();
    return empty;
}

long long Scheduler::getContextSwitches() const
{
    queueMutex.lock();
    long long switches = contextSwitches;
    queueMutex.unlock();
    return switches;
}

void Scheduler::wakeupAll()
{
    queueCondVar.broadcast();
}
