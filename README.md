# Modular Multithreaded Kernel & RTOS Simulator

[![C++20 Cross-Platform & Sanitizer CI](https://github.com/sreenithadamayapally83/Multithreaded-kernel-simulator/actions/workflows/ci.yml/badge.svg)](https://github.com/sreenithadamayapally83/Multithreaded-kernel-simulator/actions/workflows/ci.yml)
![Language](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus)
![Sanitizers](https://img.shields.io/badge/TSan%20%7C%20ASan%20%7C%20UBSan-Clean-brightgreen)
![Tests](https://img.shields.io/badge/GoogleTest-34%2F34%20Passing-brightgreen)

A deterministic **C++20 Operating System Kernel & RTOS Simulator** implementing preemptive multi-policy CPU scheduling, demand-paged virtual memory with LRU eviction, Process Control Block (PCB) lifecycle telemetry, and strict resource-hierarchy deadlock prevention.

---

## Kernel Subsystem Architecture

```mermaid
flowchart TD
    subgraph Sched["Preemptive CPU Scheduler"]
        Q["Ready Queues<br/>FCFS | Round-Robin | Priority + Aging | MLFQ"]
        PCB["Process Control Blocks (PCB)<br/>NEW -> READY -> RUNNING -> BLOCKED -> TERMINATED"]
        Q <--> PCB
    end
    subgraph VMM["Virtual Memory Manager (MMU)"]
        PT["Per-Process Page Tables<br/>VPN -> PFN Translation"]
        LRU["Physical Frame Pool<br/>Demand Paging + LRU Eviction"]
        PT <--> LRU
    end
    subgraph Sync["Deadlock-Free Resource Manager"]
        ORD["Canonical Resource Ordering<br/>Sorted Lock Acquisition (Prevents Circular Wait)"]
    end
    PCB -->|"Memory Access / Page Fault"| PT
    PCB -->|"Batch Resource Request"| ORD
    style Sched fill:#1e293b,stroke:#38bdf8,color:#f8fafc
    style VMM fill:#0f172a,stroke:#22c55e,color:#f8fafc
    style Sync fill:#1e293b,stroke:#a855f7,color:#f8fafc
```

---

## Core Subsystems & Verification Matrix

| Subsystem | Policies / Algorithms | Verification |
| :--- | :--- | :--- |
| **Multi-Policy Scheduler** | FCFS, Round-Robin (time-quantum preemption), Priority + Dynamic Aging (starvation prevention), 3-Level MLFQ with periodic priority boost | Verified across 34 GoogleTests + 4 end-to-end policy smoke tests (`fcfs`, `rr`, `priority`, `mlfq`) + Jain Fairness telemetry |
| **Demand-Paged Virtual Memory** | Page table translation, cold-miss frame allocation, LRU page-fault victim eviction, dirty-page writeback tracking | Bounds-checked & leak-free under Linux ASan + UBSan |
| **Deadlock Prevention Engine** | Enforces strict global resource ID ordering (`R_i < R_j`) and deduplication before mutex acquisition | Zero deadlocks under concurrent TSan stress tests |

> **Scope Note — Simulation Model:** A single thread acts as the CPU; scheduling ticks and time slices are simulated without hardware interrupts. The 8-thread concurrent stress test targets the deadlock-free resource manager.

## Build & Run

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
