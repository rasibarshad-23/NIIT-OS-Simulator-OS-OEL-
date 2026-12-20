# NIIT OS Simulator

<p align="center">
  <strong>Understand. Simulate. Explore Operating Systems.</strong>
  <br />
  An integrated simulator demonstrating core Operating Systems concepts through practical C++ implementations.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus" alt="C++17" />
  <img src="https://img.shields.io/badge/Platform-Linux%20%7C%20WSL-FCC624?logo=linux&logoColor=black" alt="Linux" />
  <img src="https://img.shields.io/badge/Compiler-GCC%2FG%2B%2B-A42E2B?logo=gnu" alt="GCC" />
  <img src="https://img.shields.io/badge/Build-GNU%20Make-427819?logo=gnu" alt="GNU Make" />
  <img src="https://img.shields.io/badge/Scripting-Bash-4EAA25?logo=gnubash" alt="Bash" />
</p>

---

## Overview

**NIIT OS Simulator** is an integrated Operating Systems Lab (OEL) project developed in **C++17**. It brings together multiple fundamental Operating Systems concepts in a single interactive application.

The simulator provides practical implementations of CPU scheduling, process management, multithreading, synchronization, deadlock handling, memory allocation, and disk scheduling.

It also includes a Bash automation script for compiling, executing, and managing the project.

---

## Contents

- [Features](#features)
- [Architecture](#architecture)
- [Repository Structure](#repository-structure)
- [Prerequisites](#prerequisites)
- [Setup and Installation](#setup-and-installation)
- [Execution](#execution)
- [Interactive Menu](#interactive-menu)
- [Input Configuration](#input-configuration)
- [Shell Automation](#shell-automation)
- [Technical Details](#technical-details)
- [Important Notes](#important-notes)
- [Troubleshooting](#troubleshooting)
- [Academic Project](#academic-project)

---

## Features

| Module | Features |
|---|---|
| Process Management | Process creation using `fork()` and `waitpid()` |
| CPU Scheduling | FCFS, SJF, Priority, Round Robin, LJF and LRTF |
| Scheduling Analysis | Gantt charts, CT, TAT, WT, average waiting time and context switches |
| Algorithm Comparison | Scheduling comparison and starvation analysis |
| Producer-Consumer | Bounded buffer synchronization using POSIX semaphores and mutex |
| Reader-Writer | Synchronization with writer preference |
| Race Condition | Demonstration with and without mutex protection |
| Deadlock Management | Banker's safety algorithm, resource requests, detection and recovery |
| Memory Management | Best Fit, Worst Fit and Next Fit |
| Disk Scheduling | FCFS, SCAN, C-SCAN and LOOK |
| Shell Automation | Compilation, execution, logging, output filtering and process checking |

---

## Architecture

The simulator follows a modular, menu-driven execution approach. The main C++ program provides access to individual Operating Systems modules, while `input.txt` supplies the configuration data.

```text
             User
              |
              v
       Interactive Menu
              |
              v
        NIIT OS Simulator
           (C++17)
              |
      +-------+-------+
      |       |       |
      v       v       v
   Process  Threads  Deadlock
   & CPU    & Sync   Management
   Scheduling
      |
      +-------+-------+
      |               |
      v               v
   Memory           Disk
  Management     Scheduling
      |               |
      +-------+-------+
              |
              v
        Results & Analysis
```

### Core Technologies

| Technology | Responsibility |
|---|---|
| C++17 | Main simulator implementation |
| Linux System Calls | Process creation and management |
| POSIX Threads | Concurrent execution |
| POSIX Semaphores | Synchronization |
| Mutex | Shared resource protection |
| Bash | Automation and execution management |
| GNU Make | Compilation and build management |

---

## Repository Structure

```text
NIIT-OS-Simulator/
│
├── niitos.cpp       # Main C++ simulator implementation
├── input.txt        # Input configuration and sample data
├── Makefile         # Compilation configuration
├── run_all.sh       # Shell automation script
└── README.md        # Project documentation
```

---

## Prerequisites

Before running the simulator, make sure you have:

- Linux or WSL Ubuntu
- GCC / G++ with C++17 support
- GNU Make
- POSIX threads and semaphore support
- Bash shell

### Verify Installed Tools

Check your compiler:

```bash
g++ --version
```

Check GNU Make:

```bash
make --version
```

Check Bash:

```bash
bash --version
```

---

## Setup and Installation

### 1. Clone the Repository

```bash
git clone https://github.com/rasibarshad-23/NIIT-OS-Simulator-OS-OEL-.git
```

### 2. Navigate to the Project Directory

```bash
cd NIIT-OS-Simulator-OS-OEL-
```

### 3. Compile the Project

Use GNU Make:

```bash
make
```

This compiles the C++ source code and generates the simulator executable.

---

## Execution

### Run the Simulator

After successful compilation:

```bash
./niitos input.txt
```

The interactive menu will appear, allowing you to select individual modules or execute all modules.

### Alternative: Manual Compilation

You can also compile the project directly using G++:

```bash
g++ -std=c++17 -Wall -Wextra -pthread niitos.cpp -o niitos
```

Run the executable:

```bash
./niitos input.txt
```

---

## Interactive Menu

The simulator provides a menu-driven interface for accessing its modules.

| Option | Module |
|:---:|---|
| `1` | Process Management and CPU Scheduling |
| `2` | Multithreading and Synchronization |
| `3` | Deadlock Management |
| `4` | Memory Management |
| `5` | Disk Scheduling |
| `6` | Run All Modules |
| `0` | Exit Simulator |

---

## Input Configuration

The project uses `input.txt` as its input configuration file.

It contains the data required by different simulator modules, including:

- Process and job information
- Memory holes
- Banker's Algorithm resources
- Scheduling time quantum
- Resource request information
- Deadlock detection data

Keep `input.txt` in the project directory when running the simulator.

---

## Shell Automation

The project includes `run_all.sh` to automate important execution tasks.

### Make the Script Executable

```bash
chmod +x run_all.sh
```

### Run Automation

```bash
./run_all.sh
```

The automation script supports:

- Automated compilation
- Program execution
- Execution logging
- Output filtering
- Background process checking
- File permission management

---

## Technical Details

### Process Management
Uses Linux process-related system calls, including `fork()` and `waitpid()`, to demonstrate process creation and management.

### CPU Scheduling
Implements six scheduling algorithms and provides scheduling metrics for analyzing their performance.

### Synchronization
Demonstrates synchronization problems using POSIX semaphores and mutexes, including Producer-Consumer and Reader-Writer scenarios.

### Deadlock Handling
Implements safety checking, resource allocation requests, deadlock detection, and recovery mechanisms.

### Memory Allocation
Demonstrates three memory allocation strategies: Best Fit, Worst Fit, and Next Fit.

### Disk Scheduling
Implements four disk scheduling algorithms to demonstrate disk-head movement and request servicing.

---

## Important Notes

- This project is designed for Linux-based environments and WSL Ubuntu.
- Windows PowerShell alone does not provide the required Linux/POSIX environment.
- Compile the project with C++17 support.
- The race-condition demonstration intentionally includes an unsynchronized counter to illustrate data race behavior.
- The mutex-protected version demonstrates synchronization as a way to protect shared data.

---

## Troubleshooting

| Problem | Possible Solution |
|---|---|
| `g++: command not found` | Install G++ using `sudo apt install g++` |
| `make: command not found` | Install GNU Make using `sudo apt install make` |
| `Permission denied` | Run `chmod +x run_all.sh` before executing the script |
| `No such file or directory` | Verify that you are in the project directory and that `input.txt` exists |
| Compilation errors | Check the compiler version and ensure C++17 support |
| Program does not execute | Compile the source again using `make` or the manual compilation command |

---

## Academic Project

<p align="center">
  <strong>Operating Systems Lab (OEL)</strong>
  <br />
  NASTP Institute of Information Technology (NIIT)
  <br />
  <br />
  <sub>Developed as an academic project to demonstrate fundamental Operating Systems concepts through practical implementation.</sub>
</p>

---

<p align="center">
  <strong>NIIT OS Simulator</strong>
  <br />
  <sub>Exploring the core concepts of Operating Systems through code.</sub>
</p>
