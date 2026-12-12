# Multithreaded Kernel Subsystem Simulator (C++20)

[![C++20 Cross-Platform & Sanitizer CI](https://github.com/sreenithadamayapally83/Multithreaded-kernel-simulator/actions/workflows/ci.yml/badge.svg)](https://github.com/sreenithadamayapally83/Multithreaded-kernel-simulator/actions/workflows/ci.yml)
![Language](https://img.shields.io/badge/C%2B%2B-20-blue)
![Platform](https://img.shields.io/badge/Platform-Windows%20(Win32)%20%7C%20Linux%20(POSIX)-lightgrey)
![License](https://img.shields.io/badge/License-MIT-green)

A deterministic, multi-policy C++20 operating system kernel subsystem simulator modeling **CPU scheduling (`FCFS`, `Round Robin`, `Priority with Aging`, `3-Level MLFQ`)**, **demand-paged virtual memory with global LRU frame eviction**, and **deadlock-preventing resource allocation** over a native **Win32 API / POSIX Platform Abstraction Layer (PAL)**.

---

## System Architecture

```text
+-------------------------------------------------------------------------+
|                    KernelSimulator (src/kernel)                         |
|   - Reproducible JSON Workload Loader & Telemetry Collector             |
|   - Jain's Fairness Index, Response Time & Context-Switch Profiler      |
+------------------------------------+------------------------------------+
|
v
+-------------------------------------------------------------------------+
|          Multi-Policy CPU Scheduler (src/scheduler & src/pcb)           |
|   - Policies: FCFS | Round Robin | Priority + Aging | 3-Level MLFQ      |
|   - Starvation Prevention (Queue Aging & Periodic MLFQ Boosts)          |
|   - PCB Lifecycle State Machine (NEW -> READY -> RUNNING -> TERMINATED) |
+-------------------+---------------------------------+-------------------+
|                                 |
v                                 v
+-----------------------------------+ +-----------------------------------+
|  Memory Management Unit (MMU)     | |  Resource Manager                 |
|  (src/memory)                     | |  (src/resources)                  |
|  - Per-Process PageTable          | |  - Ascending ID Lock Ordering     |
|  - Physical Frame Pool            | |  - Duplicate-ID Deduplication     |
|  - Global LRU Frame Eviction      | |  - Circular-Wait Prevention       |
+-----------------------------------+ +-----------------------------------+
|                                 |
+----------------+----------------+
v
+-------------------------------------------------------------------------+
|      Win32 / POSIX Platform Abstraction Layer (include/sync)            |
|   - Windows (_WIN32): CRITICAL_SECTION, CONDITION_VARIABLE, Win32 Thread|
|   - Linux/POSIX     : pthread_mutex_t, pthread_cond_t, pthread_create   |
+-------------------------------------------------------------------------+


```

---

## Multi-Policy Scheduling Benchmark Results

Evaluated on a reproducible 15-process workload (`seed=42`, burst times `2–7` ticks, priorities `0–9`, 4 physical frames, 8 virtual pages/process, `25 ms` simulated tick quantum):

| Scheduling Policy | Throughput (proc/s) | Avg Wait (ms) | Avg Response (ms) | Avg Turnaround (ms) | Context Switches | Jain's Fairness | Page Faults |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **FCFS** | 6.62 | 1134.3 | 1134.3 | 1252.8 | 15 | 0.378 | 51 |
| **Round Robin (q=2)** | 6.86 | 1438.7 | 442.6 | 1553.7 | 39 | 0.807 | 64 |
| **Priority + Aging** | 7.09 | 945.3 | 945.3 | 1054.7 | 15 | 0.270 | 53 |
| **MLFQ (3-Level)** | 6.79 | 1443.1 | 225.4 | 1559.5 | 67 | 0.981 | 66 |

### Key Architectural Tradeoffs Observed
- **Locality vs. Responsiveness:** Non-preemptive `FCFS` incurs the fewest context switches (`15`) and lowest page-fault count (`51`) because a process retains its working set in physical frames until exit, but suffers from convoy-effect latency (`1134.3 ms` average response) and low fairness (`0.378`).
- **Tail-Latency & Fairness Optimization:** `3-Level MLFQ` reduces average first-dispatch response time by **80.1%** compared to `FCFS` (`225.4 ms` vs. `1134.3 ms`) and achieves near-ideal **Jain's Fairness Index (`0.981`)**, trading off higher context-switch overhead (`67`) and increased frame contention (`66` page faults).

---

## Build, Test & Sanitizer Verification

### Prerequisites
- CMake `>= 3.20` and a C++20 compiler (`g++` / `clang++` / `MSVC`)
- Python `>= 3.9` (for reproducible workload generation and multi-policy benchmarking)

### Native Build & GoogleTest Suite (34 Tests)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
Run Specific Scheduling Policies & Benchmarks
Bash
python scripts/workload_generator.py
./build/kernel_sim --policy mlfq --tick-ms 25
python scripts/benchmark.py 25
Sanitizer & CI Matrix
Every push to main is verified across 3 automated GitHub Actions jobs (.github/workflows/ci.yml):

Windows Native (windows-latest): Compiles against native Win32 synchronization primitives (CRITICAL_SECTION, CONDITION_VARIABLE, CreateThread) and runs all 34 GoogleTests.

Linux ThreadSanitizer (-fsanitize=thread): Verifies zero data races across multi-producer/multi-consumer scheduler queues and concurrent resource acquisition.

Linux ASan + UBSan (-fsanitize=address,undefined): Verifies zero heap buffer overflows, memory leaks, or undefined behavior across page table teardown and frame eviction.

Bugs Found & Fixed During Verification
Self-Deadlock on Duplicate Resource IDs (ResourceManager::acquireResourceOrdered): Sorting {2, 1, 2} produced {1, 2, 2}, causing a thread to lock R_2 twice sequentially. Fixed by deduplicating sorted resource IDs with std::unique and validating index bounds prior to acquiring any lock so failed batches leave zero partial locks.

Null Pointer Dereference on Unregistered PIDs (MemoryManager::accessMemory): Indexing processPageTables[pid] inserted a null entry for unknown PIDs before dereferencing getPageCount(). Replaced with .find(pid) lookup guards and added zero-frame RAM checks.

Cross-Platform Synchronization Portability (SyncPrimitives.hpp): Replaced raw POSIX pthread_* types with a zero-overhead #ifdef _WIN32 / #else Platform Abstraction Layer backed by Win32 CRITICAL_SECTION / CONDITION_VARIABLE / CreateThread on Windows and pthread primitives on Linux.

Scope & Current Limitations
Single Simulated Execution Core: Models a single hardware execution thread dispatching processes from a thread-safe multi-producer/multi-consumer ready queue rather than multi-core SMP load balancing.

Simulated Tick Granularity: Execution bursts advance in discrete logical ticks (--tick-ms) rather than cycle-accurate instruction retirement.

License
Released under the MIT License.


