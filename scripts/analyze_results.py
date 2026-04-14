import os
import re
import pandas as pd
import matplotlib.pyplot as plt

results_dir = 'results'
modes = ['single', 'pthread', 'select', 'poll', 'epoll']

data = []

req_sec_pattern = re.compile(r'Requests/sec:\s+([\d.]+)')
latency_pattern = re.compile(r'Latency\s+([\d.]+)(ms|s|us)')
errors_pattern = re.compile(r'Socket errors: connect \d+, read \d+, write \d+, timeout (\d+)')

def robust_avg_cpu(filepath):
    vals = []
    if not os.path.exists(filepath): return 0.0
    with open(filepath, 'r') as f:
        lines = f.readlines()
        for line in lines:
            if 'Average:' in line:
                parts = line.split()
                try:
                    if 'Command' not in line:
                        vals.append(float(parts[-2]))
                except: pass
            elif 'server' in line:
                parts = line.split()
                try:
                    vals.append(float(parts[-3]))
                except: pass
    if len(vals) > 0:
        return round(sum(vals)/len(vals), 2)
    return 0.0

baseline_rps = {}

for mode in modes:
    filepath = os.path.join(results_dir, f"{mode}.txt")
    if not os.path.exists(filepath):
        continue
    with open(filepath, 'r') as f:
        content = f.read()
    runs = content.split('Load: ')[1:]
    for run in runs:
        lines = run.split('\n')
        clients = int(lines[0].replace(' clients', '').strip())
        req_sec = 0.0
        latency_ms = 0.0
        errors = 0
        req_match = req_sec_pattern.search(run)
        if req_match: req_sec = float(req_match.group(1))
        lat_match = latency_pattern.search(run)
        if lat_match:
            val = lat_match.group(1); unit = lat_match.group(2)
            latency_ms = float(val) * (1000 if unit == 's' else 1/1000 if unit == 'us' else 1)
        err_match = errors_pattern.search(run)
        if err_match: errors = int(err_match.group(1))
        cpu_avg = robust_avg_cpu(os.path.join(results_dir, f"{mode}_{clients}_cpu.txt"))
        
        if mode == 'single': baseline_rps[clients] = req_sec
            
        data.append({
            'Mode': mode,
            'Connections': clients,
            'Requests/sec': req_sec,
            'Latency (ms)': round(latency_ms, 2),
            'Errors': errors,
            'CPU Avg %': cpu_avg
        })

df = pd.DataFrame(data)
if not df.empty:
    df['Improvement %'] = df.apply(lambda row: round(((row['Requests/sec'] - baseline_rps.get(row['Connections'], row['Requests/sec'])) / max(1, baseline_rps.get(row['Connections'], 1))) * 100, 2) if baseline_rps.get(row['Connections']) else 0.0, axis=1)
    new_order = ['Mode', 'Connections', 'Requests/sec', 'Latency (ms)', 'Improvement %', 'CPU Avg %', 'Errors']
    df = df[new_order]
    print("=== Performance Comparison ===")
    print(df.to_string(index=False))
    df.to_csv(os.path.join(results_dir, 'summary.csv'), index=False)
    
    # Generate Throughput Plot
    plt.figure(figsize=(10, 6))
    for mode in modes:
        mode_data = df[df['Mode'] == mode]
        plt.plot(mode_data['Connections'], mode_data['Requests/sec'], marker='o', label=mode)
    plt.xscale('log')
    plt.xlabel('Concurrent Connections (Log Scale)')
    plt.ylabel('Throughput (Requests/sec)')
    plt.title('Throughput vs Clients')
    plt.legend()
    plt.grid(True)
    plt.savefig(os.path.join(results_dir, 'throughput_vs_clients.png'))
    plt.close()
    
    # Generate Latency Plot
    plt.figure(figsize=(10, 6))
    for mode in modes:
        mode_data = df[df['Mode'] == mode]
        plt.plot(mode_data['Connections'], mode_data['Latency (ms)'], marker='s', label=mode)
    plt.xscale('log')
    plt.xlabel('Concurrent Connections (Log Scale)')
    plt.ylabel('Latency (ms)')
    plt.title('Latency vs Clients')
    plt.legend()
    plt.grid(True)
    plt.savefig(os.path.join(results_dir, 'latency_vs_clients.png'))
    plt.close()
    
    print("Graphs generated successfully.")
else:
    print("No data found to analyze.")
