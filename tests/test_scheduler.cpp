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

TEST(MultiPolicySchedulerTest, FCFSRunsToCompletionWithMinimalContextSwitches) {
    Scheduler sched(SchedulingPolicy::FCFS);
    PCB p1(1, 5), p2(2, 3);
    sched.addProcess(&p1);
    sched.addProcess(&p2);

    PCB* first = sched.getNextProcess();
    ASSERT_EQ(first->getPID(), 1);
    EXPECT_EQ(sched.getQuantumForProcess(first), 5);
    for (int i = 0; i < 5; ++i) first->run();
    EXPECT_TRUE(first->isFinished());

    PCB* second = sched.getNextProcess();
    ASSERT_EQ(second->getPID(), 2);
    EXPECT_EQ(sched.getQuantumForProcess(second), 3);
    for (int i = 0; i < 3; ++i) second->run();
    EXPECT_TRUE(second->isFinished());
    EXPECT_EQ(sched.getContextSwitches(), 2);
}

TEST(MultiPolicySchedulerTest, RoundRobinSlicesQuantumAndRequeuesUnfinished) {
    Scheduler sched(SchedulingPolicy::ROUND_ROBIN, 2);
    PCB p1(1, 5), p2(2, 2);
    sched.addProcess(&p1);
    sched.addProcess(&p2);

    PCB* first = sched.getNextProcess();
    EXPECT_EQ(first->getPID(), 1);
    EXPECT_EQ(sched.getQuantumForProcess(first), 2);
    first->run(); first->run();
    sched.onQuantumExpired(first); // 3 ticks left -> back of queue

    PCB* second = sched.getNextProcess();
    EXPECT_EQ(second->getPID(), 2);
    second->run(); second->run();
    EXPECT_TRUE(second->isFinished());

    PCB* third = sched.getNextProcess();
    EXPECT_EQ(third->getPID(), 1);
    EXPECT_EQ(third->getRemainingTime(), 3);
}

TEST(MultiPolicySchedulerTest, PriorityAgingPreventsStarvationOfLowPriorityProcess) {
    Scheduler sched(SchedulingPolicy::PRIORITY_AGING);
    PCB lowPrio(1, 2, 9); // Lowest priority (9)
    sched.addProcess(&lowPrio);

    bool lowPrioDispatched = false;
    int lowestObservedPrio = lowPrio.getEffectivePriority();

    // Continuously inject priority-1 jobs; aging must promote lowPrio from 9 to 0 until dispatched
    std::vector<std::unique_ptr<PCB>> injected;
    for (int batch = 0; batch < 45; ++batch) {
        injected.push_back(std::make_unique<PCB>(100 + batch, 1, 1));
        sched.addProcess(injected.back().get());
        lowestObservedPrio = std::min(lowestObservedPrio, lowPrio.getEffectivePriority());

        PCB* next = sched.getNextProcess();
        if (next == &lowPrio) {
            lowPrioDispatched = true;
            break;
        }
        next->run();
    }

    EXPECT_LT(lowestObservedPrio, 9);
    EXPECT_TRUE(lowPrioDispatched);
}

TEST(MultiPolicySchedulerTest, MLFQDemotesCpuBoundJobAndAppliesPeriodicBoost) {
    Scheduler sched(SchedulingPolicy::MLFQ);
    PCB cpuBound(1, 10, 5);
    sched.addProcess(&cpuBound);

    // Dispatch 1: Q0 (quantum 1) -> demotes to Q1
    PCB* d1 = sched.getNextProcess();
    EXPECT_EQ(d1->getMlfqLevel(), 0);
    EXPECT_EQ(sched.getQuantumForProcess(d1), 1);
    d1->run();
    sched.onQuantumExpired(d1);
    EXPECT_EQ(cpuBound.getMlfqLevel(), 1);

    // Dispatch 2: Q1 (quantum 2) -> demotes to Q2
    PCB* d2 = sched.getNextProcess();
    EXPECT_EQ(sched.getQuantumForProcess(d2), 2);
    d2->run(); d2->run();
    sched.onQuantumExpired(d2);
    EXPECT_EQ(cpuBound.getMlfqLevel(), 2);
    EXPECT_EQ(sched.getQuantumForProcess(&cpuBound), 4);
}

TEST(MultiPolicySchedulerTest, MLFQPeriodicBoostResetsDemotedProcessesAtDispatch10) {
    Scheduler sched(SchedulingPolicy::MLFQ);
    PCB background(1, 20, 5);
    sched.addProcess(&background);

    // Demote background job to Q2
    PCB* p = sched.getNextProcess(); // dispatch 1
    p->run();
    sched.onQuantumExpired(p);       // now Q1
    p = sched.getNextProcess();      // dispatch 2
    p->run();
    sched.onQuantumExpired(p);       // now Q2
    EXPECT_EQ(background.getMlfqLevel(), 2);

    // Run 8 short jobs to hit dispatchCounter == 10 and trigger starvation boost
    for (int i = 0; i < 8; ++i) {
        PCB shortJob(50 + i, 1, 1);
        sched.addProcess(&shortJob);
        PCB* sj = sched.getNextProcess();
        sj->run();
    }

    EXPECT_EQ(background.getMlfqLevel(), 0);
}

TEST(PCBMetricsTest, TracksFirstDispatchResponseTime) {
    PCB pcb(77, 3, 2);
    pcb.setState(ProcessState::READY);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    pcb.setState(ProcessState::RUNNING);
    EXPECT_GE(pcb.getResponseTimeMs(), 15);
}


