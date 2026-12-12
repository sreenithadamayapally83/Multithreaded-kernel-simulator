#include "../../include/resources/ResourceManager.hpp"
#include <iostream>
#include <algorithm>

ResourceManager::ResourceManager(int numResources)
{
    for (int i = 0; i < numResources; ++i)
    {
        ResourceUnit* res = new ResourceUnit();
        res->id = i;
        res->name = "Resource_" + std::to_string(i);
        systemResources.push_back(res);
    }
}

ResourceManager::~ResourceManager()
{
    for (ResourceUnit* res : systemResources)
    {
        delete res;
    }
    systemResources.clear();
}

bool ResourceManager::acquireResourceUnordered(int pid, int resourceId)
{
    if (resourceId < 0 || resourceId >= static_cast<int>(systemResources.size())) return false;

    ResourceUnit* res = systemResources[resourceId];

    managerMutex.lock();
    std::cout << "  [Resource Check] PID " << pid << " attempting to lock " << res->name << " (Unordered)\n";
    managerMutex.unlock();

    res->resourceLock.lock();
    res->holdingPid = pid;

    return true;
}

bool ResourceManager::acquireResourceOrdered(int pid, const std::vector<int>& requestedIds)
{
    if (requestedIds.empty()) return true;

    // Validate bounds before acquiring any locks to prevent partial acquisition
    for (int id : requestedIds)
    {
        if (id < 0 || id >= static_cast<int>(systemResources.size()))
        {
            return false;
        }
    }

    // Sort and deduplicate IDs so duplicate requests never self-deadlock
    std::vector<int> sortedIds = requestedIds;
    std::sort(sortedIds.begin(), sortedIds.end());
    sortedIds.erase(std::unique(sortedIds.begin(), sortedIds.end()), sortedIds.end());

    managerMutex.lock();
    std::cout << "  [Deadlock Prevention] PID " << pid << " requesting resources in enforced order: ";
    for (int id : sortedIds) std::cout << "R_" << id << " ";
    std::cout << "\n";
    managerMutex.unlock();

    for (int id : sortedIds)
    {
        systemResources[id]->resourceLock.lock();
        systemResources[id]->holdingPid = pid;
    }
    return true;
}

void ResourceManager::releaseResources(int pid, const std::vector<int>& resourceIds)
{
    std::vector<int> uniqueIds = resourceIds;
    std::sort(uniqueIds.begin(), uniqueIds.end());
    uniqueIds.erase(std::unique(uniqueIds.begin(), uniqueIds.end()), uniqueIds.end());

    managerMutex.lock();
    std::cout << "  [Resource Release] PID " << pid << " releasing allocated resources.\n";
    managerMutex.unlock();

    for (int id : uniqueIds)
    {
        if (id >= 0 && id < static_cast<int>(systemResources.size()))
        {
            if (systemResources[id]->holdingPid == pid)
            {
                systemResources[id]->holdingPid = -1;
                systemResources[id]->resourceLock.unlock();
            }
        }
    }
}
