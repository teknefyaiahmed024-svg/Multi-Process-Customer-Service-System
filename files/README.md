# Multi-Process Customer Service System
## OS Project – 4th Semester  |  C++ + ImGui GUI

---

## What This Project Does
This is a **real Operating System project** that demonstrates:
| OS Concept | How Used |
|---|---|
| **Process Creation** | `fork()` creates a real child process for each customer |
| **Process Management** | `wait()`, `exit()`, `getpid()`, `getppid()` |
| **CPU Scheduling** | FCFS, Priority, and Round Robin algorithms |
| **File System** | `open()`, `read()`, `write()`, `close()` for persistent storage |
| **System Call Logging** | Every OS call is logged with timestamp |
| **GUI** | Dear ImGui – professional graphical user interface |

---

## Setup on Windows (WSL)

### Step 1 – Install WSL (if not already installed)
Open **PowerShell as Administrator** and run:
```powershell
wsl --install
```
Restart your PC when asked. Ubuntu will be installed automatically.

### Step 2 – Open VS Code with WSL
1. Open **VS Code**
2. Press `Ctrl + Shift + P`
3. Type: `WSL: Connect to WSL` and press Enter
4. VS Code will now run inside Linux!

### Step 3 – Copy project files to WSL
In VS Code terminal (WSL), go to your project folder.

### Step 4 – Run setup (ONE time only)
```bash
bash setup.sh
```
This automatically:
- Installs g++, SDL2, OpenGL
- Downloads ImGui library
- Builds the project

### Step 5 – Run the project
```bash
make run
```

---

## Project Structure
```
OS_Project/
├── main.cpp           ← Main GUI application
├── scheduler.h        ← FCFS, Priority, Round Robin algorithms
├── process_manager.h  ← fork(), wait(), exit(), getpid(), getppid()
├── file_handler.h     ← open(), read(), write(), close()
├── logger.h           ← System call logger with timestamps
├── Makefile           ← Build system
├── setup.sh           ← One-click setup script
└── README.md          ← This file
```

---

## How to Use the GUI

### Tab 1 – Customer Queue
- See all customers you have added

### Tab 2 – Scheduling Results
- See the order in which customers will be served
- See waiting time and turnaround time for each customer
- See average performance metrics

### Tab 3 – OS Processes
- See real Process IDs (PID) assigned by the OS
- See parent-child process relationship
- See process status (running / done)

### Tab 4 – File Records
- See customer records saved to disk using OS file system calls

### Tab 5 – System Call Log
- See every single OS system call in real-time with timestamps
- Color coded: Orange=Process  Purple=File  Blue=Schedule  Green=System

---

## OS System Calls Used
```cpp
fork()      // Creates a new child process
wait()      // Parent waits for child to finish
waitpid()   // Wait for specific child process
exit()      // Terminates a process
getpid()    // Gets current process ID
getppid()   // Gets parent process ID
open()      // Opens a file (OS file descriptor)
read()      // Reads from file using OS call
write()     // Writes to file using OS call
close()     // Closes file descriptor
```

---

## Why This is a REAL OS Project
- Every customer creates a **real Linux process** visible in `ps aux`
- System calls talk directly to the **Linux Kernel**
- File operations use **OS file descriptors**, not just C++ streams
- Scheduling algorithms simulate what the **OS scheduler** does
- This is NOT just a simulation — it is real OS interaction

---

## Submitted By
- **Name:** ___________________
- **Roll No:** _________________
- **Semester:** 4th
- **Subject:** Operating Systems
