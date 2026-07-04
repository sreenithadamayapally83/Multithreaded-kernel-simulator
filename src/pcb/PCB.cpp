#include "../../include/pcb/PCB.hpp"

PCB::PCB(int pid, int burstTime)
{
    this->pid = pid;
    this->burstTime = burstTime;
    this->remainingTime = burstTime;
    this->state = ProcessState::NEW;
    
    // Initializing performance tracking clocks
    this->creationTime = std::chrono::steady_clock::now();
    this->totalWaitTimeMs = 0;
    this->pageFaultCount = 0;
}

void PCB::run()
{
    if (remainingTime > 0)
    {
        remainingTime--;
    }

    if (remainingTime == 0)
    {
        state = ProcessState::TERMINATED;
        markTerminated();
    }
}

bool PCB::isFinished() const
{
    return remainingTime == 0;
}

int PCB::getPID() const
{
    return pid;
}

ProcessState PCB::getState() const
{
    return state;
}

void PCB::setState(ProcessState newState)
{
    auto now = std::chrono::steady_clock::now();
    
    // If transitioning OUT of READY state, accumulate the waiting time
    if (this->state == ProcessState::READY && newState != ProcessState::READY)
    {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastReadyTimestamp).count();
        totalWaitTimeMs += elapsed;
    }
    // If transitioning INTO READY state, log start window
    if (newState == ProcessState::READY)
    {
        lastReadyTimestamp = now;
    }

    this->state = newState;
}

int PCB::getBurstTime() const
{
    return burstTime;
}

void PCB::incrementPageFaults()
{
    pageFaultCount++;
}

int PCB::getPageFaults() const
{
    return pageFaultCount;
}

void PCB::markTerminated()
{
    terminationTime = std::chrono::steady_clock::now();
}

long long PCB::getTurnaroundTimeMs() const
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(terminationTime - creationTime).count();
}

long long PCB::getWaitTimeMs() const
{
    return totalWaitTimeMs;
}