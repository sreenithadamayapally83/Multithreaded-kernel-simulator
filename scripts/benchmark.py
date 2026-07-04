#!/usr/bin/env python3
import subprocess
import re
import os

def run_kernel_simulation():
    print("[Benchmarker] Executing Kernel Simulator Binary...")
    binary_path = "./kernel_sim"
    
    if not os.path.exists(binary_path):
        print(f"[Error] Binary {binary_path} not found. Run 'make' first.")
        return None

    # Execute and capture the terminal stdout text profile
    result = subprocess.run([binary_path], capture_output=True, text=True)
    return result.stdout

def parse_metrics(output_text):
    metrics = {}
    
    # regex matches to pull the system report out of C++ formatting
    throughput_match = re.search(r"System Execution Throughput\s*:\s*([\d\.]+)", output_text)
    latency_match = re.search(r"Average Queue Latency\s*:\s*([\d\.]+)", output_text)
    turnaround_match = re.search(r"Average Turnaround Duration\s*:\s*([\d\.]+)", output_text)
    faults_match = re.search(r"Total Page Fault Interrupts\s*:\s*(\d+)", output_text)

    if throughput_match: metrics['throughput'] = float(throughput_match.group(1))
    if latency_match: metrics['latency'] = float(latency_match.group(1))
    if turnaround_match: metrics['turnaround'] = float(turnaround_match.group(1))
    if faults_match: metrics['faults'] = int(faults_match.group(1))

    return metrics

def main():
    print("KERNEL SIMULATOR AUTOMATION SUITE")
    
    raw_output = run_kernel_simulation()
    if not raw_output:
        return

    data = parse_metrics(raw_output)

    # Output a processed summary evaluation directly to the console window
    print("\n[Benchmarker] Aggregated Benchmark Analysis Summary:")
    print(f"  » Computed Throughput Capacity : {data.get('throughput', 0.0)} tasks/sec")
    print(f"  » Mean Task Queue Latency       : {data.get('latency', 0.0)} ms")
    print(f"  » Mean Task Lifecycle Duration  : {data.get('turnaround', 0.0)} ms")
    print(f"  » Captured Page Fault Signals   : {data.get('faults', 0)} events")
    print("====================================================================")

if __name__ == "__main__":
    main()