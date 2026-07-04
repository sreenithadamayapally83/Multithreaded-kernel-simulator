#pragma once
#include <vector>
#include <cstddef>

struct PageTableEntry
{
    int frameNumber = -1;  // Physical frame reference
    bool valid = false;
    long long lastUsed = 0; // Accessing timestamp for LRU eviction calculation
};

class PageTable
{
private:
    std::vector<PageTableEntry> entries;

public:
    PageTable(size_t numPages);
    
    bool isPageValid(size_t pageNum) const;
    int getFrame(size_t pageNum) const;
    void mapPage(size_t pageNum, int frameNum);
    void invalidatePage(size_t pageNum);
    void updateTimestamp(size_t pageNum, long long clockTick);
    
    size_t getPageCount() const { return entries.size(); }
    const PageTableEntry& getEntry(size_t pageNum) const { return entries[pageNum]; }
};