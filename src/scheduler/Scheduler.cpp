#include "../../include/scheduler/Scheduler.hpp"

void Scheduler::addProcess(PCB* process)
{
    queueMutex.lock();
    
    process->setState(ProcessState::READY);
    readyQueue.push(process);
    
    queueMutex.unlock();
    queueCondVar.signal(); // Wake up CPU worker thread if it's waiting for work
}

PCB* Scheduler::getNextProcess()
{
    queueMutex.lock();
    
    // Block thread if queue is empty
    while (readyQueue.empty())
    {
        queueMutex.unlock();
        return nullptr; // In this design, return null to let kernel coordinate shutdown
    }

    PCB* process = readyQueue.front();
    readyQueue.pop();

    process->setState(ProcessState::RUNNING);
    
    queueMutex.unlock();
    return process;
}

bool Scheduler::isEmpty() const
{
    queueMutex.lock();
    bool empty = readyQueue.empty();
    queueMutex.unlock();
    return empty;
}

void Scheduler::wakeupAll()
{
    queueCondVar.broadcast();
}