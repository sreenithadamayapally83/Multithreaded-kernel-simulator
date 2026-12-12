# Multithreaded Kernel Subsystem Simulator (C++20)

A C++20 operating system kernel subsystem simulator modeling preemptive process scheduling, demand-paged virtual memory with LRU page replacement, and deadlock-free resource allocation, paired with an automated Python workload generator and telemetry benchmarking suite.

[![C++20 Cross-Platform & Sanitizer CI](https://github.com/sreenithadamayapally83/Multithreaded-kernel-simulator/actions/workflows/ci.yml/badge.svg)](https://github.com/sreenithadamayapally83/Multithreaded-kernel-simulator/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)
![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)

---

## Key Capabilities & Metrics

*Measured across automated JSON process workloads (`scripts/workload_generator.py` + `scripts/benchmark.py`):*

| Subsystem | Implementation | Measured Behavior / Property |
| :--- | :--- | :--- |
| **Process Lifecycle (`src/pcb`)** | `PCB` state machine (`NEW`, `READY`, `RUNNING`, `TERMINATED`) | Tracks per-process wait, response, and turnaround latency |
| **Thread-Safe Scheduler (`src/scheduler`)** | Ready queue guarded by `SyncPrimitives` (Mutex + Condition Variable) | Zero busy-waiting; predicate-guarded wakeup synchronization |
| **Virtual Memory (`src/memory`)** | `MemoryManager` + `PageTable` over bounded physical frame bank | Tracks page hits, page fault traps, and LRU eviction counts |
| **Resource Manager (`src/resources`)** | Strict ascending resource-ID lock ordering policy | Eliminates Coffman circular-wait deadlocks (`0` deadlocks across concurrent runs) |

---

## System Architecture

```text
+-------------------------------------------------------------------------+
|                   Python Workload & Telemetry Suite                     |
|   scripts/workload_generator.py  --->  logs/workload.json               |
|   scripts/benchmark.py           <---  Execution Latency & Fault Stats  |
+------------------------------------+------------------------------------+
                                     |
                                     v
+-------------------------------------------------------------------------+
|                   C++20 Kernel Engine (src/kernel)                      |
|                                                                         |
|  +-----------------------+     +-------------------------------------+  |
|  |   Process Subsystem   |     |           Scheduler Core            |  |
|  |       (src/pcb)       |---->|           (src/scheduler)           |  |
|  |  PCB State & Metrics  |     |  Thread-Safe Ready Queue (Mutex+CV) |  |
|  +-----------------------+     +------------------+------------------+  |
|                                                   |                     |
|                      +----------------------------+                     |
|                      v                            v                     |
|  +-----------------------------------+  +----------------------------+  |
|  |  Memory Management Unit (MMU)     |  |      Resource Manager      |  |
|  |          (src/memory)             |  |       (src/resources)      |  |
|  |  - Per-Process PageTable          |  |  - Enforced Ascending ID   |  |
|  |  - Physical Frame Pool            |  |    Lock Ordering           |  |
|  |  - LRU Eviction on Page Fault     |  |  - Circular-Wait Prevention|  |
|  +-----------------------------------+  +----------------------------+  |
+-------------------------------------------------------------------------+
