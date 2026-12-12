#pragma once

enum class ProcessState
{
    NEW,
    READY,
    RUNNING,
    WAITING,
    TERMINATED
};

enum class SchedulingPolicy
{
    FCFS,
    ROUND_ROBIN,
    PRIORITY_AGING,
    MLFQ
};
