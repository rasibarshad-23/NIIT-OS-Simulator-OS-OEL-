# NIIT OS Simulator

An integrated Operating Systems Lab project developed in **C++17**.

## Features

### 1. Process Management and CPU Scheduling
- Process creation using `fork()` and `waitpid()`.
- FCFS, SJF, Priority, Round Robin, LJF and LRTF scheduling.
- Gantt charts, CT, TAT, WT, average waiting time and context switches.
- Algorithm comparison and starvation analysis.

### 2. Multithreading and Synchronization
- Producer-Consumer problem using POSIX semaphores and mutex.
- Reader-Writer problem with writer preference.
- Race condition demonstration with and without mutex.

### 3. Deadlock Management
- Banker's Algorithm for safety checks and resource requests.
- Deadlock detection.
- Deadlock recovery through process termination and resource release.

### 4. Memory Management
- Best Fit
- Worst Fit
- Next Fit

### 5. Disk Scheduling
- FCFS
- SCAN
- C-SCAN
- LOOK

### 6. Shell Automation
Automated compilation, execution, logging, output filtering, background process checking and file permissions using Bash.

## Requirements

- Linux or WSL Ubuntu
- GCC / G++ with C++17 support
- GNU Make
- POSIX threads and semaphores

## Installation and Execution

Clone the repository:

```bash
git clone https://github.com/rasibarshad-23/NIIT-OS-Simulator-OS-OEL-.git
cd NIIT-OS-Simulator-OS-OEL-
```

Compile:

```bash
make
```

Run:

```bash
./niitos input.txt
```

Alternatively, compile manually:

```bash
g++ -std=c++17 -Wall -Wextra -pthread niitos.cpp -o niitos
./niitos input.txt
```

Run automation script:

```bash
chmod +x run_all.sh
./run_all.sh
```

## Interactive Menu

| Option | Module |
|---|---|
| 1 | Process Management and CPU Scheduling |
| 2 | Multithreading and Synchronization |
| 3 | Deadlock Management |
| 4 | Memory Management |
| 5 | Disk Scheduling |
| 6 | Run All Modules |
| 0 | Exit |

## Project Structure

```text
NIIT-OS-Simulator/
├── niitos.cpp
├── input.txt
├── Makefile
└── run_all.sh
```

## Notes

This project uses Linux/POSIX system calls and APIs, so it should be compiled and executed on Linux or WSL Ubuntu.

The race-condition demonstration intentionally includes an unsynchronized counter to illustrate data races.

## Academic Project

Developed as an Operating Systems Lab (OEL) project at **NASTP Institute of Information Technology (NIIT)**.
