# CSC 308 — Operating Systems | Week 8
## Practical Assignment: Process Synchronization & IPC

**Student:** Ebubechukwu Okoroafor  
**Course:** CSC 308 — Operating Systems  
**Institution:** Nnamdi Azikiwe University, Awka

---

## Overview

This repository contains four C programs covering process synchronization
and inter-process communication (IPC) in Linux.

| File | Topic |
|------|-------|
| `session1_mutex.c` | Mutex Lock Demonstration |
| `session2_producer_consumer.c` | Producer-Consumer Simulation (POSIX semaphores) |
| `session3_semaphore.c` | Semaphore Implementation — mutex vs semaphore comparison |
| `session4_shared_memory.c` | Shared Memory IPC (shmget/shmat + System V semaphores) |

---

## Build & Run

```bash
# Compile all
make

# Run individually
make run1   # Mutex demo
make run2   # Producer-Consumer
make run3   # Semaphore comparison
make run4   # Shared Memory IPC

# Or compile and run manually
gcc -Wall -o session1_mutex session1_mutex.c -lpthread && ./session1_mutex

# Clean binaries and IPC resources
make clean
```

> **Requirements:** GCC, Linux (POSIX threads + System V IPC).  
> Tested on Ubuntu 22.04 / 24.04.

---

## Session Summaries

### Session 1 — Mutex Lock Demonstration
Runs `NUM_THREADS` threads incrementing a shared counter **with** and
**without** a `pthread_mutex`. Without the mutex the counter is typically
*less* than expected due to race conditions (non-deterministic). With the
mutex the counter is always exact.

### Session 2 — Producer-Consumer Simulation
Classic bounded-buffer problem solved with three POSIX semaphores:
- `sem_mutex = 1` — exclusive buffer access  
- `sem_empty = N` — free slots available  
- `sem_full  = 0` — items ready to consume  

Adjust `PRODUCER_SLEEP_US` / `CONSUMER_SLEEP_US` to watch the buffer
fill or drain at different speeds.

### Session 3 — Semaphore Implementation in C
**Part A:** benchmarks `pthread_mutex` vs a binary POSIX semaphore for
protecting a counter — mutex is typically faster for strict binary exclusion.

**Part B:** counting semaphore (`sem_value = MAX_CONCURRENT`) lets up to
*N* threads enter the critical section simultaneously, demonstrating the
resource-pool pattern (databases, printers, connection pools).

### Session 4 — Shared Memory IPC
Parent (writer) and child (reader) communicate through a `SharedData`
struct in a System V shared memory segment, synchronized with a System V
semaphore set (mutex + empty + full). After all messages are exchanged
the parent cleans up with `shmdt()`, `shmctl(IPC_RMID)`, and
`semctl(IPC_RMID)`.

**Key insight:** Shared memory + semaphores = the foundation of
high-performance IPC in Linux.

---

## Key Concepts

| Concept | API |
|---------|-----|
| Mutex | `pthread_mutex_init/lock/unlock/destroy` |
| POSIX semaphore | `sem_init/wait/post/destroy` |
| System V semaphore | `semget/semop/semctl` |
| Shared memory | `shmget/shmat/shmdt/shmctl` |
| Thread creation | `pthread_create/join` |
| Process creation | `fork/waitpid` |
