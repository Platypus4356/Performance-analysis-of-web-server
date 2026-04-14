# High Performance C Web Server

A basic HTTP server written in C that demonstrates different concurrent I/O models and static profiling.

## Compilation

```bash
make
```

## Running the Server

```bash
./server 8080 --log --mode=epoll
```

**Supported Modes:**
- `single`: Single-threaded, blocks on accept and handle.
- `pthread`: Multithreaded using a thread pool (size 8 by default).
- `select`: Non-blocking multiplexing using `select()`.
- `poll`: Non-blocking multiplexing using `poll()`.
- `epoll`: High-performance Linux-specific multiplexing using `epoll()`.

**Flags:**
- `--port=XXXX`: Specify custom port.
- `--log`: Enable request logging and average response time calculation (Disable during benchmarks!).
- `--mode=MODE`: Choose the server execution mode.

## Testing & Benchmarking

Ensure you have `wrk`, `python3`, and `pandas` installed (via `mamba` or system packages).

1. Run the benchmark script:
```bash
bash scripts/run_wrk.sh
```

2. Analyze the results:
```python
python3 scripts/analyze_results.py
```

## Final Performance Interpretations

> [!TIP]
> The quantitative tests yielded exceptional profiling results characterizing specific concurrency models dynamically against a native baseline:

- **Epoll Scalability**: Switching `epoll` natively to *Edge-Triggered* (`EPOLLIN | EPOLLET`) with fully-draining non-blocking read/write loops effectively enabled massive async-IO capabilities on a single core context. `epoll` achieved significantly higher throughput than the `single` mode baseline with minimal overhead!
- **Pthread Saturation**: The `pthread` thread pool effectively achieved immense initial throughput and latency improvements under moderate load sizes, but inevitably suffers rapidly from deteriorating CPU capacities over parallel loads!
- **Select Deterioration**: Proving age limitations seamlessly, Linux's legacy bitmap constraints crashed the `select()` event loop accurately upon cresting the `FD_SETSIZE` capacity at >1024 concurrent loads!

*(See Python-generated graphs `throughput_vs_clients` and `latency_vs_clients` in `results/`).*
