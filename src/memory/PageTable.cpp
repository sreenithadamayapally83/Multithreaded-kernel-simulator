#include "../../include/memory/PageTable.hpp"
#include <stdexcept>

PageTable::PageTable(size_t numPages)
{
    entries.resize(numPages);
}

bool PageTable::isPageValid(size_t pageNum) const
{
    if (pageNum >= entries.size()) return false;
    return entries[pageNum].valid;
}

int PageTable::getFrame(size_t pageNum) const
{
    if (pageNum >= entries.size()) return -1;
    return entries[pageNum].frameNumber;
}

void PageTable::mapPage(size_t pageNum, int frameNum)
{
    if (pageNum < entries.size())
    {
        entries[pageNum].frameNumber = frameNum;
        entries[pageNum].valid = true;
    }
}

void PageTable::invalidatePage(size_t pageNum)
{
    if (pageNum < entries.size())
    {
        entries[pageNum].frameNumber = -1;
        entries[pageNum].valid = false;
    }
}

void PageTable::updateTimestamp(size_t pageNum, long long clockTick)
{
    if (pageNum < entries.size())
    {
        entries[pageNum].lastUsed = clockTick;
    }
}