#include <gtest/gtest.h>
#include <thread>
#include <chrono>
#include "../include/pcb/PCB.hpp"

TEST(PCBTest, InitialStateIsNewAndNotFinished) {
    PCB pcb(101, 4);
    EXPECT_EQ(pcb.getPID(), 101);
    EXPECT_EQ(pcb.getBurstTime(), 4);
    EXPECT_EQ(pcb.getState(), ProcessState::NEW);
    EXPECT_FALSE(pcb.isFinished());
    EXPECT_EQ(pcb.getPageFaults(), 0);
}

TEST(PCBTest, DecrementsBurstAndTerminatesAtZero) {
    PCB pcb(102, 3);
    pcb.run();
    EXPECT_FALSE(pcb.isFinished());
    pcb.run();
    EXPECT_FALSE(pcb.isFinished());
    pcb.run();
    EXPECT_TRUE(pcb.isFinished());
    EXPECT_EQ(pcb.getState(), ProcessState::TERMINATED);
}

TEST(PCBTest, ExtraRunCallsAfterTerminationDoNotUnderflow) {
    PCB pcb(103, 1);
    pcb.run();
    EXPECT_TRUE(pcb.isFinished());
    pcb.run();
    EXPECT_TRUE(pcb.isFinished());
    EXPECT_EQ(pcb.getState(), ProcessState::TERMINATED);
}

TEST(PCBTest, TracksPageFaultIncrementsAccurately) {
    PCB pcb(104, 5);
    pcb.incrementPageFaults();
    pcb.incrementPageFaults();
    pcb.incrementPageFaults();
    EXPECT_EQ(pcb.getPageFaults(), 3);
}

TEST(PCBTest, AccumulatesWaitTimeAcrossReadyTransitions) {
    PCB pcb(105, 2);
    pcb.setState(ProcessState::READY);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    pcb.setState(ProcessState::RUNNING);
    EXPECT_GE(pcb.getWaitTimeMs(), 15);
}

TEST(PCBTest, TurnaroundTimeMeasuredOnTermination) {
    PCB pcb(106, 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    pcb.run();
    EXPECT_GE(pcb.getTurnaroundTimeMs(), 15);
}
