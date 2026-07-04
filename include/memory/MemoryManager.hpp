#pragma once

#include <vector>
#include <unordered_map>
#include "PageTable.hpp"
#include "../sync/SyncPrimitives.hpp"

// NEW: Tell the compiler that PCB is a class defined elsewhere
class PCB; 

struct FrameMetadata
{
    int pid = -1;
    size_t pageNum = 0;
    bool allocated = false;
};

class MemoryManager
{
private:
    std::vector<FrameMetadata> physicalRAM;
    std::unordered_map<int, PageTable*> processPageTables;
    Mutex memoryMutex;
    long long systemClockTicks; 

    int findFreeFrame();
    int evictLRUFrame();

public:
    MemoryManager(size_t numFrames);
    ~MemoryManager();

    void registerProcess(int pid, size_t numPages);
    void unregisterProcess(int pid);
    int accessMemory(int pid, size_t virtualAddress, PCB* pcb);
};