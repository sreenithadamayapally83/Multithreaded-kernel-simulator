#pragma once

#include <queue>
#include "../pcb/PCB.hpp"
#include "../sync/SyncPrimitives.hpp"

class Scheduler
{
private:
    std::queue<PCB*> readyQueue;
    mutable Mutex queueMutex;      // Protects the queue from concurrent access
    ConditionVariable queueCondVar;   // Signals worker threads when a process is added

public:
    void addProcess(PCB* process);
    
    // Blocking call: will sleep the thread if queue is empty
    PCB* getNextProcess();
    
    bool isEmpty() const;
    
    // Used to wake up sleeping threads during kernel shutdown
    void wakeupAll();
};