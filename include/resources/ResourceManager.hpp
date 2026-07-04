#pragma once

#include <vector>
#include <string>
#include "../sync/SyncPrimitives.hpp"

struct ResourceUnit
{
    int id;
    std::string name;
    Mutex resourceLock;
    int holdingPid = -1; // Tracking which process currently owns the resource
};

class ResourceManager
{
private:
    std::vector<ResourceUnit*> systemResources;
    Mutex managerMutex; // Protects manager logging data structures

public:
    ResourceManager(int numResources);
    ~ResourceManager();

    // Deadlock-Prone / Unordered Request
    bool acquireResourceUnordered(int pid, int resourceId);

    // Deadlock Prevention via Strict Resource Ordering Enforcement
    bool acquireResourceOrdered(int pid, const std::vector<int>& requestedIds);

    void releaseResources(int pid, const std::vector<int>& resourceIds);
};