# Multithreaded Kernel Subsystem Simulator

A high-performance C++20 simulation of an operating system kernel architecture. This project shows core low-level operating system mechanics including concurrent multi-threaded scheduling, demand-paged virtual memory management with LRU eviction, deadlock prevention via strict resource ordering, and automated Python telemetry benchmarking.

## Subsystem Architecture

The simulator mimics real kernel processing pipelines through modular, decoupled subsystems:

* **Process Subsystem (`src/pcb`)**: Manages the Process Control Block (PCB) lifecycle states (`NEW`, `READY`, `RUNNING`, `TERMINATED`) and profiles task latency and turnaround telemetry.
* **Scheduler Core (`src/scheduler`)**: A thread-safe ready queue protected by custom Mutex and Condition Variable wrappers around POSIX `pthread` primitives.
* **Memory Management Unit (`src/memory`)**: Simulates virtual demand paging with a structured `PageTable` tracking page hits, page fault traps, and an **LRU (Least Recently Used)** replacement strategy over a restricted physical RAM frame bank.
* **Resource Manager (`src/resources`)**: Prevents circular wait conditions by intercepting process resource requests and forcing a strict **incremental resource ID ordering allocation policy** to mathematically eliminate deadlocks.
* **Kernel Engine (`src/kernel`)**: Orchestrates the master lifecycle loop and coordinates a background execution thread representing a physical CPU core worker.


## Complete Simulation Workflow

[Python Workload Generator] --> (Generated JSON) --> [logs/workload.json]
   |
(Kernel Bootstraps)
   |
[POSIX CPU Thread] <-- (Sync Primitives) <-- [Kernel Simulator]
   |--> 1. Acquires Resource Locks via Enforced Sorting(Deadlock Prevention)
    --> 2. Directs Virtual Addresses to MMU (Pge Table Check/LRU Eviction)
    --> 3. Decrements Task Burst Time and computes Metric Delays

## System Requirements & Prerequisites

This simulator requires a Linux environment (Ubuntu/WSL) equipped with a modern `g++` compiler supporting C++20, `pthread` libraries, and the standard single-header JSON processing library.

To install the necessary JSON header dependencies on Ubuntu, run:
```bash
sudo apt update && sudo apt install nlohmann-json3-dev -y
```

## Building and Running

### Generating Dynamic Workload
Run the Python script to create randomised, chaotic process batch file (i.e., logs/workload.json):
```bash
python3 scripts/workload_generator.py
```

### Compilation
To compile the absolute optimized multithreaded simulation suite, run:
```bash
make clean && make
```
### Execution
To execute simulation manually:
```bash
make run
```
### Automation and Benchmarking
To trigger Python automated performance:
```bash
python3 scripts/benchmark.py
```