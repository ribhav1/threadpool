# threadpool

A lightweight thread pool implementation in C using POSIX threads (pthreads), built to explore multithreading, synchronization, and concurrent task execution.

## Features

- Configurable number of worker threads
- Dynamically resizing circular task queue
- Task synchronization using mutexes and condition variables
- Graceful shutdown with completion of queued tasks
- Comparative performance benchmarking

## Benchmarking

The benchmarking suite compares three task execution strategies:

- Sequential execution
- Creating a new thread for each task
- Executing tasks using a thread pool

Benchmarks vary task count, computational workload, and pool size across multiple trials. Task results are compared against sequential execution to check correctness.

### Running the benchmarks

Requires GCC, Make, and POSIX threads.

```bash
cd benchmark
make test
```
