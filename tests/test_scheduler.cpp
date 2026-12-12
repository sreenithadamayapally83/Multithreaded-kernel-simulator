#include <gtest/gtest.h>
#include <vector>
#include <thread>
#include <atomic>
#include "../include/scheduler/Scheduler.hpp"
#include "../include/pcb/PCB.hpp"

TEST(SchedulerTest, StartsEmptyAndReturnsNullWhenEmpty) {
    Scheduler sched;
    EXPECT_TRUE(sched.isEmpty());
    EXPECT_EQ(sched.getNextProcess(), nullptr);
}

TEST(SchedulerTest, PreservesFIFODispatchOrderAndTransitionsStates) {
    Scheduler sched;
    PCB p1(1, 2), p2(2, 2), p3(3, 2);

    sched.addProcess(&p1);
    sched.addProcess(&p2);
    sched.addProcess(&p3);

    EXPECT_FALSE(sched.isEmpty());
    EXPECT_EQ(p1.getState(), ProcessState::READY);

    PCB* first = sched.getNextProcess();
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->getPID(), 1);
    EXPECT_EQ(first->getState(), ProcessState::RUNNING);

    EXPECT_EQ(sched.getNextProcess()->getPID(), 2);
    EXPECT_EQ(sched.getNextProcess()->getPID(), 3);
    EXPECT_TRUE(sched.isEmpty());
}

TEST(SchedulerTest, MultiProducerMultiConsumerThreadSafety) {
    Scheduler sched;
    constexpr int kProducers = 4;
    constexpr int kItemsPerProducer = 250;
    constexpr int kTotal = kProducers * kItemsPerProducer;

    std::vector<PCB*> pool;
    pool.reserve(kTotal);
    for (int i = 0; i < kTotal; ++i) {
        pool.push_back(new PCB(i, 1));
    }

    std::atomic<int> consumed{0};
    std::atomic<bool> producersDone{false};

    std::vector<std::thread> producers;
    for (int p = 0; p < kProducers; ++p) {
        producers.emplace_back([&, p]() {
            int start = p * kItemsPerProducer;
            for (int i = 0; i < kItemsPerProducer; ++i) {
                sched.addProcess(pool[start + i]);
            }
        });
    }

    std::vector<std::thread> consumers;
    for (int c = 0; c < 4; ++c) {
        consumers.emplace_back([&]() {
            while (!producersDone.load() || !sched.isEmpty()) {
                PCB* proc = sched.getNextProcess();
                if (proc != nullptr) {
                    consumed.fetch_add(1);
                }
            }
        });
    }

    for (auto& t : producers) t.join();
    producersDone.store(true);
    for (auto& t : consumers) t.join();

    EXPECT_EQ(consumed.load(), kTotal);
    EXPECT_TRUE(sched.isEmpty());

    for (PCB* p : pool) delete p;
}

TEST(SyncPrimitivesTest, MutexProtectsSharedCounterUnderContention) {
    Mutex mtx;
    int sharedCounter = 0;
    constexpr int kThreads = 8;
    constexpr int kIters = 5000;

    std::vector<std::thread> workers;
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([&]() {
            for (int i = 0; i < kIters; ++i) {
                mtx.lock();
                sharedCounter++;
                mtx.unlock();
            }
        });
    }
    for (auto& w : workers) w.join();

    EXPECT_EQ(sharedCounter, kThreads * kIters);
}
