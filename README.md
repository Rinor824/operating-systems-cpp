# Operating Systems in C++

Systems programming projects in C++ on Linux/POSIX, covering processes, signals, scheduling, memory management and thread synchronisation.

| Folder | Topic |
|---|---|
| [01-mini-shell](01-mini-shell) | A small Unix shell using `fork`, `exec`, `wait` and signal handling, plus `env2grep`, a tool that searches environment variables |
| [02-cpu-scheduling](02-cpu-scheduling) | Simulation of CPU scheduling algorithms (preemptive and non-preemptive) |
| [03-memory-management](03-memory-management) | Experiments on memory management, with a lab report |
| [04-reader-writer-threads](04-reader-writer-threads) | Three solutions to the reader-writer problem with threads, mutexes and condition variables |

## Tech stack
C++ · POSIX (processes, signals, pthreads) · Linux

## Build
```bash
g++ -std=c++17 -pthread 04-reader-writer-threads/variant-1/reader-writer-threads.cpp -o rw
```

---
Team project (3 students) from the course *Operating Systems* at Darmstadt University of Applied Sciences.
