#include "../../include/pcb/PCB.hpp"
#include <algorithm>

PCB::PCB(int pid, int burstTime, int priority)
    : pid(pid),
      state(ProcessState::NEW),
      burstTime(burstTime),
      remainingTime(burstTime),
      basePriority(priority),
      effectivePriority(priority),
      mlfqLevel(0),
      readyWaitTicks(0),
      creationTime(std::chrono::steady_clock::now()),
      hasStarted(false),
      totalWaitTimeMs(0),
      pageFaultCount(0)
{}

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

bool PCB::isFinished() const { return remainingTime == 0; }
int PCB::getPID() const { return pid; }
ProcessState PCB::getState() const { return state; }
int PCB::getBurstTime() const { return burstTime; }
int PCB::getRemainingTime() const { return remainingTime; }
int PCB::getBasePriority() const { return basePriority; }
int PCB::getEffectivePriority() const { return effectivePriority; }
int PCB::getMlfqLevel() const { return mlfqLevel; }

void PCB::incrementWaitTickAndAge(int agingInterval)
{
    readyWaitTicks++;
    if (agingInterval > 0 && (readyWaitTicks % agingInterval == 0))
    {
        effectivePriority = std::max(0, effectivePriority - 1);
    }
}

void PCB::resetAging()
{
    readyWaitTicks = 0;
    effectivePriority = basePriority;
}

void PCB::demoteMlfqLevel(int maxLevel)
{
    mlfqLevel = std::min(maxLevel, mlfqLevel + 1);
}

void PCB::boostMlfqToTop()
{
    mlfqLevel = 0;
}

void PCB::setState(ProcessState newState)
{
    auto now = std::chrono::steady_clock::now();

    if (this->state == ProcessState::READY && newState != ProcessState::READY)
    {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastReadyTimestamp).count();
        totalWaitTimeMs += elapsed;
    }
    if (newState == ProcessState::READY)
    {
        lastReadyTimestamp = now;
    }
    if (newState == ProcessState::RUNNING && !hasStarted)
    {
        hasStarted = true;
        firstDispatchTime = now;
    }

    this->state = newState;
}

void PCB::incrementPageFaults() { pageFaultCount++; }
int PCB::getPageFaults() const { return pageFaultCount; }
void PCB::markTerminated() { terminationTime = std::chrono::steady_clock::now(); }

long long PCB::getTurnaroundTimeMs() const
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(terminationTime - creationTime).count();
}

long long PCB::getWaitTimeMs() const { return totalWaitTimeMs; }

long long PCB::getResponseTimeMs() const
{
    if (!hasStarted) return 0;
    return std::chrono::duration_cast<std::chrono::milliseconds>(firstDispatchTime - creationTime).count();
}
