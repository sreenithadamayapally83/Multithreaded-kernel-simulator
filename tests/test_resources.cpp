#include <gtest/gtest.h>
#include <vector>
#include <thread>
#include <atomic>
#include "../include/resources/ResourceManager.hpp"

TEST(ResourceManagerTest, AcquiresAndReleasesSingleResource) {
    ResourceManager rm(4);
    EXPECT_TRUE(rm.acquireResourceUnordered(1, 2));
    rm.releaseResources(1, {2});
    EXPECT_TRUE(rm.acquireResourceUnordered(2, 2));
    rm.releaseResources(2, {2});
}

TEST(ResourceManagerTest, RejectsInvalidResourceId) {
    ResourceManager rm(3);
    EXPECT_FALSE(rm.acquireResourceUnordered(1, -1));
    EXPECT_FALSE(rm.acquireResourceUnordered(1, 3));
}

TEST(ResourceManagerTest, EmptyRequestSucceedsImmediately) {
    ResourceManager rm(4);
    EXPECT_TRUE(rm.acquireResourceOrdered(1, {}));
}

TEST(ResourceManagerTest, OrderedAcquisitionPreventsCircularWaitDeadlock) {
    ResourceManager rm(4);
    constexpr int kThreads = 8;
    constexpr int kIterations = 200;
    std::atomic<int> completedOps{0};

    std::vector<std::thread> workers;
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([&, t]() {
            int pid = t + 1;
            std::vector<int> req = (t % 2 == 0) ? std::vector<int>{3, 1, 0} : std::vector<int>{0, 2, 3, 1};
            for (int i = 0; i < kIterations; ++i) {
                ASSERT_TRUE(rm.acquireResourceOrdered(pid, req));
                completedOps.fetch_add(1);
                rm.releaseResources(pid, req);
            }
        });
    }

    for (auto& w : workers) w.join();
    EXPECT_EQ(completedOps.load(), kThreads * kIterations);
}

TEST(ResourceManagerTest, DeduplicatesRepeatedResourceIdsWithoutSelfDeadlock) {
    ResourceManager rm(4);
    EXPECT_TRUE(rm.acquireResourceOrdered(1, {2, 1, 2, 1}));
    rm.releaseResources(1, {2, 1, 2, 1});
}

TEST(ResourceManagerTest, RejectsOutOfRangeIdInOrderedBatchWithoutPartialLock) {
    ResourceManager rm(3);
    EXPECT_FALSE(rm.acquireResourceOrdered(1, {0, 99}));
    // Resource 0 must NOT remain locked after failed batch
    EXPECT_TRUE(rm.acquireResourceUnordered(2, 0));
    rm.releaseResources(2, {0});
}
