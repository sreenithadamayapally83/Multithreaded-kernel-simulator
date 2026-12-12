#!/usr/bin/env python3
import subprocess
import re
import os
import sys

POLICIES = [
    ("FCFS", ["fcfs"]),
    ("Round Robin (q=2)", ["rr", "--quantum", "2"]),
    ("Priority + Aging", ["priority"]),
    ("MLFQ (3-Level)", ["mlfq"]),
]

def find_binary():
    candidates = [
        "./build/kernel_sim.exe",
        "./build/Release/kernel_sim.exe",
        "./build/kernel_sim",
        "./kernel_sim",
    ]
    for path in candidates:
        if os.path.exists(path):
            return path
    return None

def parse_metrics(output_text):
    patterns = {
        "throughput": r"System Execution Throughput\s*:\s*([\d\.]+)",
        "latency": r"Average Queue Latency\s*:\s*([\d\.]+)",
        "response": r"Average Response Time\s*:\s*([\d\.]+)",
        "turnaround": r"Average Turnaround Duration\s*:\s*([\d\.]+)",
        "switches": r"Context Switches\s*:\s*(\d+)",
        "fairness": r"Jain's Fairness Index\s*:\s*([\d\.]+)",
        "faults": r"Total Page Fault Interrupts\s*:\s*(\d+)",
    }
    metrics = {}
    for key, pat in patterns.items():
        m = re.search(pat, output_text)
        if m:
            metrics[key] = float(m.group(1)) if "." in m.group(1) else int(m.group(1))
    return metrics

def main():
    binary = find_binary()
    if not binary:
        print("[Error] Could not find compiled kernel_sim binary in ./build/. Run 'cmake --build build' first.")
        sys.exit(1)

    tick_ms = sys.argv[1] if len(sys.argv) > 1 else "25"
    print(f"[Benchmarker] Running head-to-head comparison using {binary} (tick={tick_ms}ms)...\n")

    rows = []
    for label, policy_args in POLICIES:
        cmd = [binary, "--policy", *policy_args, "--tick-ms", str(tick_ms)]
        res = subprocess.run(cmd, capture_output=True, text=True, check=True)
        m = parse_metrics(res.stdout)
        rows.append((label, m))

    print("| Scheduling Policy | Throughput (proc/s) | Avg Wait (ms) | Avg Response (ms) | Avg Turnaround (ms) | Context Switches | Jain's Fairness | Page Faults |")
    print("| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |")
    for label, m in rows:
        print(
            f"| **{label}** | {m.get('throughput', 0):.2f} | {m.get('latency', 0):.1f} | "
            f"{m.get('response', 0):.1f} | {m.get('turnaround', 0):.1f} | "
            f"{m.get('switches', 0)} | {m.get('fairness', 0):.3f} | {m.get('faults', 0)} |"
        )

if __name__ == "__main__":
    main()
