#include <gtest/gtest.h>
#include "../include/memory/PageTable.hpp"
#include "../include/memory/MemoryManager.hpp"
#include "../include/pcb/PCB.hpp"
#include "../include/common/Config.hpp"

TEST(PageTableTest, InitializesAllPagesInvalid) {
    PageTable pt(8);
    EXPECT_EQ(pt.getPageCount(), 8u);
    for (size_t i = 0; i < 8; ++i) {
        EXPECT_FALSE(pt.isPageValid(i));
        EXPECT_EQ(pt.getFrame(i), -1);
    }
}

TEST(PageTableTest, MapUpdateTimestampAndInvalidate) {
    PageTable pt(4);
    pt.mapPage(2, 3);
    pt.updateTimestamp(2, 42);
    EXPECT_TRUE(pt.isPageValid(2));
    EXPECT_EQ(pt.getFrame(2), 3);
    EXPECT_EQ(pt.getEntry(2).lastUsed, 42);

    pt.invalidatePage(2);
    EXPECT_FALSE(pt.isPageValid(2));
    EXPECT_EQ(pt.getFrame(2), -1);
}

TEST(PageTableTest, OutOfBoundsQueriesReturnSafeDefaults) {
    PageTable pt(4);
    EXPECT_FALSE(pt.isPageValid(99));
    EXPECT_EQ(pt.getFrame(99), -1);
}

TEST(MemoryManagerTest, ColdMissesAllocateDistinctFramesAndCountFaults) {
    MemoryManager mm(4);
    PCB pcb(1, 10);
    mm.registerProcess(1, 8);

    int f0 = mm.accessMemory(1, 0 * Config::PAGE_SIZE + 12, &pcb);
    int f1 = mm.accessMemory(1, 1 * Config::PAGE_SIZE + 34, &pcb);
    int f2 = mm.accessMemory(1, 2 * Config::PAGE_SIZE + 56, &pcb);

    EXPECT_NE(f0, f1);
    EXPECT_NE(f1, f2);
    EXPECT_EQ(pcb.getPageFaults(), 3);
}

TEST(MemoryManagerTest, PageHitDoesNotIncrementFaultCount) {
    MemoryManager mm(4);
    PCB pcb(1, 10);
    mm.registerProcess(1, 8);

    int firstFrame = mm.accessMemory(1, 2 * Config::PAGE_SIZE, &pcb);
    int secondFrame = mm.accessMemory(1, 2 * Config::PAGE_SIZE + 512, &pcb);

    EXPECT_EQ(firstFrame, secondFrame);
    EXPECT_EQ(pcb.getPageFaults(), 1);
}

TEST(MemoryManagerTest, EvictsLeastRecentlyUsedPageHandComputedSequence) {
    MemoryManager mm(3);
    PCB pcb(1, 10);
    mm.registerProcess(1, 8);

    int f0 = mm.accessMemory(1, 0 * Config::PAGE_SIZE, &pcb);
    int f1 = mm.accessMemory(1, 1 * Config::PAGE_SIZE, &pcb);
    int f2 = mm.accessMemory(1, 2 * Config::PAGE_SIZE, &pcb);
    EXPECT_EQ(mm.accessMemory(1, 0 * Config::PAGE_SIZE, &pcb), f0);

    int f3 = mm.accessMemory(1, 3 * Config::PAGE_SIZE, &pcb);
    EXPECT_EQ(f3, f1);
    EXPECT_EQ(pcb.getPageFaults(), 4);

    EXPECT_EQ(mm.accessMemory(1, 0 * Config::PAGE_SIZE, &pcb), f0);
    EXPECT_EQ(mm.accessMemory(1, 2 * Config::PAGE_SIZE, &pcb), f2);
    EXPECT_EQ(pcb.getPageFaults(), 4);

    mm.accessMemory(1, 1 * Config::PAGE_SIZE, &pcb);
    EXPECT_EQ(pcb.getPageFaults(), 5);
}

TEST(MemoryManagerTest, OutOfBoundsVirtualAddressReturnsMinusOne) {
    MemoryManager mm(4);
    PCB pcb(1, 5);
    mm.registerProcess(1, 4);

    int result = mm.accessMemory(1, 4 * Config::PAGE_SIZE, &pcb);
    EXPECT_EQ(result, -1);
    EXPECT_EQ(pcb.getPageFaults(), 0);
}

TEST(MemoryManagerTest, UnregisterProcessFreesFramesForSubsequentProcess) {
    MemoryManager mm(2);
    PCB p1(1, 5);
    PCB p2(2, 5);
    mm.registerProcess(1, 4);
    mm.registerProcess(2, 4);

    mm.accessMemory(1, 0 * Config::PAGE_SIZE, &p1);
    mm.accessMemory(1, 1 * Config::PAGE_SIZE, &p1);
    mm.unregisterProcess(1);

    int a = mm.accessMemory(2, 0 * Config::PAGE_SIZE, &p2);
    int b = mm.accessMemory(2, 1 * Config::PAGE_SIZE, &p2);
    EXPECT_NE(a, b);
    EXPECT_EQ(p2.getPageFaults(), 2);
}

TEST(MemoryManagerTest, UnregisteredProcessAccessReturnsMinusOneSafely) {
    MemoryManager mm(4);
    PCB pcb(99, 5);
    EXPECT_EQ(mm.accessMemory(99, 0, &pcb), -1);
    EXPECT_EQ(pcb.getPageFaults(), 0);
}

TEST(MemoryManagerTest, DoubleUnregisterIsIdempotent) {
    MemoryManager mm(2);
    mm.registerProcess(1, 4);
    mm.unregisterProcess(1);
    EXPECT_NO_THROW(mm.unregisterProcess(1));
}

TEST(MemoryManagerTest, ZeroFrameMemoryManagerFailsGracefully) {
    MemoryManager mm(0);
    PCB pcb(1, 5);
    mm.registerProcess(1, 4);
    EXPECT_EQ(mm.accessMemory(1, 0, &pcb), -1);
}

TEST(MemoryManagerTest, MultiProcessSharedRAMEvictsGlobalLRU) {
    MemoryManager mm(2);
    PCB p1(1, 5), p2(2, 5);
    mm.registerProcess(1, 4);
    mm.registerProcess(2, 4);

    int f1 = mm.accessMemory(1, 0 * Config::PAGE_SIZE, &p1); // tick 1
    int f2 = mm.accessMemory(2, 0 * Config::PAGE_SIZE, &p2); // tick 2
    mm.accessMemory(1, 0 * Config::PAGE_SIZE, &p1);          // tick 3 -> refreshes p1

    // p2's page (tick 2) is oldest, so p1's new page must evict f2
    int f3 = mm.accessMemory(1, 1 * Config::PAGE_SIZE, &p1);
    EXPECT_EQ(f3, f2);
    EXPECT_NE(f3, f1);
}
