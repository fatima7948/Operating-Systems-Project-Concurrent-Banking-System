# Concurrent Banking System & OS Concepts Simulation

A modular C++ banking simulation program that connects key Operating System concepts with a practical banking environment. The system models various customer types (Regular, Premium, Corporate, VIP, and Loan Applicants) executing concurrent transactions on a bank server.

---

## 🚀 OS Concepts Demonstrated

### 1. Threading & CPU Scheduling
- **Customer Types**: VIP Customers (Priority 5), Premium Customers (Priority 3), Corporate Clients (Priority 2, spawning sub-transaction threads), and Regular Customers (Priority 1).
- **Algorithms**: FCFS, Preemptive Priority Scheduling (showing VIP preemption), and Round Robin (quantum slicing).
- **Outputs**: Accurate waiting time (WT) & turnaround time (TAT) computation, accompanied by an aligned ASCII Gantt Chart timeline.

### 2. Thread Synchronization
- **Race Condition Demo**: Spawn concurrent threads performing deposits/withdrawals on a shared balance without locks to show data corruption.
- **Mutex Lock Solution**: Protects critical sections using Win32 `CRITICAL_SECTION` to guarantee balance consistency.
- **Semaphore Limit**: Emulates teller/cash counter constraints using Win32 Semaphores. Excess concurrent threads wait dynamically until slots are released.

### 3. Deadlock Handling (Banker's Algorithm)
- Treats loan applications as a resource allocation problem.
- Implements safety evaluation algorithms and resource requests.
- Safely grants resources by searching for a execution path (Safe Sequence) or denies request vectors that place the system in an unsafe state (preventing deadlocks).

### 4. Message Passing & Inter-Process Communication (IPC)
- Simulates client-server architecture using the **Producer-Consumer model**.
- Customer client threads (Producers) push requests to a thread-safe message queue.
- Bank Server thread (Consumer) pulls requests, processes transactions, updates account records, and dispatches logs.

### 5. Memory Management (Page Replacement)
- Emulates the loading of customer profiles into physical cache memory frames.
- Implements **FIFO** and **LRU** replacement algorithms.
- Compares performance metrics such as page faults, page hits, and hit ratios, outputting a step-by-step frame transition table.

---

## 🛠️ Tech Stack & Prerequisites
- **Language**: C++11 standard.
- **API**: Native Win32 API (`windows.h`) for multithreading, critical sections, and semaphores.
- **Compiler**: MinGW `g++` on Windows.

---

## ⚙️ Compilation & Execution

### 1. Compile Codebase
Open PowerShell or Command Prompt in the project directory and run:
```bash
g++ -std=c++11 main.cpp scheduling.cpp synchronization.cpp deadlock.cpp ipc.cpp memory.cpp -o bank_sim.exe
```

### 2. Run Simulator
```bash
.\bank_sim.exe
```

---

## 📂 Codebase Structure
- `main.cpp` — Master interactive menu routing.
- `scheduling.h` & `scheduling.cpp` — CPU Scheduling simulation & Gantt charts.
- `synchronization.h` & `synchronization.cpp` — Mutual exclusion & Semaphore tellers simulation.
- `deadlock.h` & `deadlock.cpp` — Banker's Algorithm deadlock preventer.
- `ipc.h` & `ipc.cpp` — Producer-Consumer thread-safe queue.
- `memory.h` & `memory.cpp` — FIFO and LRU cache replacement simulation.
- `report.md` — Detailed explanatory project report.
