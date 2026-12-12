#include "../../include/memory/MemoryManager.hpp"
#include "../../include/common/Config.hpp"
#include "../../include/pcb/PCB.hpp"
#include <iostream>

MemoryManager::MemoryManager(size_t numFrames) : systemClockTicks(0)
{
    physicalRAM.resize(numFrames);
}

MemoryManager::~MemoryManager()
{
    for (auto const& [pid, table] : processPageTables)
    {
        delete table;
    }
}

void MemoryManager::registerProcess(int pid, size_t numPages)
{
    memoryMutex.lock();
    if (processPageTables.find(pid) != processPageTables.end())
    {
        delete processPageTables[pid];
    }
    processPageTables[pid] = new PageTable(numPages);
    memoryMutex.unlock();
}

void MemoryManager::unregisterProcess(int pid)
{
    memoryMutex.lock();
    auto it = processPageTables.find(pid);
    if (it == processPageTables.end())
    {
        memoryMutex.unlock();
        return;
    }

    for (size_t i = 0; i < physicalRAM.size(); ++i)
    {
        if (physicalRAM[i].pid == pid)
        {
            physicalRAM[i].allocated = false;
            physicalRAM[i].pid = -1;
        }
    }
    delete it->second;
    processPageTables.erase(it);
    memoryMutex.unlock();
}

int MemoryManager::findFreeFrame()
{
    for (size_t i = 0; i < physicalRAM.size(); ++i)
    {
        if (!physicalRAM[i].allocated) return static_cast<int>(i);
    }
    return -1;
}

int MemoryManager::evictLRUFrame()
{
    long long oldestTime = -1;
    int targetFrame = -1;

    for (size_t i = 0; i < physicalRAM.size(); ++i)
    {
        if (physicalRAM[i].allocated)
        {
            int ownerPid = physicalRAM[i].pid;
            size_t ownerPage = physicalRAM[i].pageNum;
            PageTable* table = processPageTables[ownerPid];

            long long lastAccess = table->getEntry(ownerPage).lastUsed;
            if (oldestTime == -1 || lastAccess < oldestTime)
            {
                oldestTime = lastAccess;
                targetFrame = static_cast<int>(i);
            }
        }
    }

    if (targetFrame != -1)
    {
        int victimPid = physicalRAM[targetFrame].pid;
        size_t victimPage = physicalRAM[targetFrame].pageNum;

        std::cout << "  [LRU Eviction] Evicting Frame " << targetFrame
                  << " (Owned by PID " << victimPid << ", Page " << victimPage << ")\n";

        processPageTables[victimPid]->invalidatePage(victimPage);
    }

    return targetFrame;
}

int MemoryManager::accessMemory(int pid, size_t virtualAddress, PCB* pcb)
{
    memoryMutex.lock();
    auto it = processPageTables.find(pid);
    if (it == processPageTables.end() || physicalRAM.empty())
    {
        memoryMutex.unlock();
        return -1;
    }

    systemClockTicks++;
    size_t pageNum = virtualAddress / Config::PAGE_SIZE;
    PageTable* table = it->second;

    if (pageNum >= table->getPageCount())
    {
        std::cout << "  [Memory Error] Segmentation Fault. PID " << pid << " accessed invalid space.\n";
        memoryMutex.unlock();
        return -1;
    }

    if (table->isPageValid(pageNum))
    {
        table->updateTimestamp(pageNum, systemClockTicks);
        int frame = table->getFrame(pageNum);
        memoryMutex.unlock();
        return frame;
    }

    std::cout << "  [Page Fault] PID " << pid << " missed Page " << pageNum << "\n";
    if (pcb != nullptr)
    {
        pcb->incrementPageFaults();
    }

    int frameNum = findFreeFrame();
    if (frameNum == -1)
    {
        frameNum = evictLRUFrame();
    }

    physicalRAM[frameNum].allocated = true;
    physicalRAM[frameNum].pid = pid;
    physicalRAM[frameNum].pageNum = pageNum;

    table->mapPage(pageNum, frameNum);
    table->updateTimestamp(pageNum, systemClockTicks);

    memoryMutex.unlock();
    return frameNum;
}
