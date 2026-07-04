#!/usr/bin/env python3
import json
import random
import os

def generate_workload(num_processes=10, filename="logs/workload.json"):
    print(f"[Generator] Creating randomized workload with {num_processes} processes...")
    
    # Ensuring the logs directory exists
    os.makedirs(os.path.dirname(filename), exist_ok=True)
    
    workload = {
        "simulation_metadata": {
            "total_generated": num_processes,
            "max_virtual_pages": 8
        },
        "processes": []
    }

    for i in range(1, num_processes + 1):
        # Randomize process execution characteristics
        burst_time = random.randint(2, 7)
        
        # Randomize resource requests (subset of resources 0, 1, 2, 3)
        num_resources = random.randint(1, 2)
        requested_resources = random.sample([0, 1, 2, 3], num_resources)
        
        proc_data = {
            "pid": i,
            "burst_time": burst_time,
            "resources": requested_resources
        }
        workload["processes"].append(proc_data)

    with open(filename, 'w') as f:
        json.dump(workload, f, indent=4)
        
    print(f"[Generator] Workload successfully written to '{filename}'.")

if __name__ == "__main__":
    generate_workload(15)