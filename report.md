# Operating Systems Final Project: Banking OS Simulation Report

This report explains the design, implementation, and verification of a C++ banking simulation program integrated with five core Operating System concepts: Threading & Scheduling, Synchronization, Deadlock Handling, Inter-Process Communication, and Memory Management.

---

## 1. Executive Summary & Objectives

The goal of this project is to apply theoretical Operating System concepts to a practical, real-world application: a **Banking Transaction and Cache Simulation**. The application simulates various client categories (Regular, Premium, Corporate, VIP, and Loan Applicants) executing concurrent actions on a banking server. 

### Key OS Objectives Met:
- **Multithreading & CPU Scheduling**: Simulating thread queues under FCFS, Priority Preemption, and Round Robin scheduling, computing wait and turnaround times, and rendering visual Gantt charts.
- **Race Condition & Synchronization**: Demonstrating data corruption in shared balances when access is unprotected, solving it via mutual exclusion, and controlling resource limits using Semaphores.
- **Deadlock Handling**: Treating loan requests as a resource allocation problem, applying Banker's Algorithm to check for safety, and rejecting requests that cause unsafe states.
- **Inter-Process Communication (IPC)**: Implementing a thread-safe message passing channel between customer clients (producers) and the bank server (consumer) to execute banking requests.
- **Memory Management**: Simulating cache hits, faults, and replacements (FIFO vs. LRU) when the bank server retrieves customer files into a constrained memory buffer.

---

## 2. System Architecture & Modular Design

The codebase is built in **C++11** using native Win32 APIs for OS-level threading, semaphores, and critical sections. This ensures compilation and execution compatibility across MinGW versions on Windows.

### File Structure:
- [main.cpp](file:///d:/OS-4A/OS%20Final%20project/main.cpp) — Orchestrates the primary menu and routes user selections to each module.
- [scheduling.h](file:///d:/OS-4A/OS%20Final%20project/scheduling.h) & [scheduling.cpp](file:///d:/OS-4A/OS%20Final%20project/scheduling.cpp) — Implements FCFS, Preemptive Priority, and Round Robin scheduling and prints text-based Gantt charts.
- [synchronization.h](file:///d:/OS-4A/OS%20Final%20project/synchronization.h) & [synchronization.cpp](file:///d:/OS-4A/OS%20Final%20project/synchronization.cpp) — Manages thread safety, shared balance race conditions, and tellers using Win32 API.
- [deadlock.h](file:///d:/OS-4A/OS%20Final%20project/deadlock.h) & [deadlock.cpp](file:///d:/OS-4A/OS%20Final%20project/deadlock.cpp) — Implements Banker's Algorithm (safety checks and resource requests) to prevent deadlocks.
- [ipc.h](file:///d:/OS-4A/OS%20Final%20project/ipc.h) & [ipc.cpp](file:///d:/OS-4A/OS%20Final%20project/ipc.cpp) — Thread-safe Message Queue simulating client-server IPC.
- [memory.h](file:///d:/OS-4A/OS%20Final%20project/memory.h) & [memory.cpp](file:///d:/OS-4A/OS%20Final%20project/memory.cpp) — Page replacement simulation and comparison (FIFO vs. LRU).

---

## 3. Module Details & Operating System Concepts

### Module 1: Threading & CPU Scheduling
Each bank customer transaction represents a task scheduled on the CPU.
- **Customer Types**:
  - **Regular Customers**: Priority 1 (lowest).
  - **Corporate Clients**: Priority 2. They typically spawn multiple concurrent transactions (e.g. payroll processing threads).
  - **Premium Customers**: Priority 3.
  - **VIP Customers**: Priority 5 (highest). VIPs have preemptive priority over others.
- **Algorithms**:
  - **FCFS**: Transactions run sequentially based on arrival time.
  - **Preemptive Priority**: The scheduler constantly selects the thread with the highest priority. If a VIP customer arrives, they immediately preempt lower-priority threads.
  - **Round Robin (RR)**: Each thread gets a fixed time quantum (e.g., 2 ms). Active transactions cycle in a ready queue until completion.
- **Metrics Calculated**:
  - **Waiting Time (WT)**: Total time a customer spends waiting in the ready queue.
  - **Turnaround Time (TAT)**: Total time from customer arrival to transaction completion.
  - **Gantt Chart**: ASCII timeline showing which customer has control of the bank teller CPU at each time unit.

### Module 2: Thread Synchronization
Demonstrates how shared bank balances are vulnerable to race conditions when accessed concurrently.
- **Race Condition (Unsafe)**: Multiple threads update the same account balance simultaneously. Without protection, a context switch during the read-modify-write cycle leads to lost updates (corrupted final balance).
- **Mutex Solution (Safe)**: Win32 `CRITICAL_SECTION` locks the account balance. Only one thread can enter the critical section to update the balance at any time, ensuring data consistency.
- **Semaphore limit**: A Win32 Semaphore initialized to a count of $N$ (e.g., 2) represents $N$ open bank tellers. If $M$ customers ($M > N$) arrive, only $N$ are granted teller access concurrently. Remaining customers wait until a teller finishes and releases a semaphore slot.

### Module 3: Deadlock Handling (Banker's Algorithm)
Loan applicants request credit resources. Since the bank has finite funds, allocating resources to customers indiscriminately can lead to unsafe states where no customer can finish (deadlock).
- **Banker's Algorithm**:
  - Tracks **Available** bank credit, current **Allocation** vectors, and **Max Need** vectors.
  - **Safety Check**: Checks if there exists an order (Safe Sequence) in which all customers can retrieve their remaining needs and complete.
  - **Resource Request Check**: Before granting a loan, the bank temporarily allocates the funds and runs a safety check. If the resulting state is safe, the loan is granted; if unsafe, the request is denied to prevent deadlock.

### Module 4: Message Passing & Inter-Process Communication (IPC)
Simulates communication between Customer Processes (clients) and the Bank Server.
- **Producer-Consumer Pattern**:
  - **Customers (Producers)** spawn threads, generate requests (e.g., "Deposit $300 to Account #101"), and push them to a thread-safe `MessageQueue`.
  - **Bank Server (Consumer)** pops requests from the queue, executes transactions on the database, and logs response flows.
  - Synchronization is achieved using Win32 Critical Sections (mutual exclusion on the queue) and a Windows Semaphore (tracking queue item counts to wake up the server thread).

### Module 5: Memory Management (FIFO vs. LRU)
The server retrieves customer profile records into a small RAM cache. The cache has a limited frame capacity, representing physical page frames.
- **Page Replacement**:
  - **FIFO (First In First Out)**: Evicts the oldest loaded customer record.
  - **LRU (Least Recently Used)**: Evicts the customer record that hasn't been accessed for the longest time.
- **Metrics**:
  - Measures page hits, page faults, hit ratio, and fault ratio.
  - Generates a step-by-step frame transition table showing cache updates at each request, comparing FIFO and LRU performance.

---

## 4. Compilation & Execution Guide

### Prerequisites:
- A C++ compiler supporting C++11 (e.g., MinGW `g++`).

### Compilation:
Run the following command in your terminal:
```bash
g++ -std=c++11 main.cpp scheduling.cpp synchronization.cpp deadlock.cpp ipc.cpp memory.cpp -o bank_sim.exe
```

### Running:
Execute the compiled binary:
```bash
bank_sim.exe
```

---

## 5. Test Case Scenarios & Sample Outputs

### CPU Scheduling (Pre-defined Demo)
- Spawns tasks: Regular (arrival 0, burst 4), Premium (arrival 1, burst 3), Corporate (spawns 3 threads at arrival 2), and VIP (arrival 3, burst 2).
- Preemptive Priority Gantt Chart Output:
  - `Reg_Cust_A` runs $t=0$ to $3$.
  - At $t=3$, `VIP_Cust_C` arrives and preempts the running customer (priority 5 vs priority 3 of Premium or 2 of Corporate).
  - `VIP_Cust_C` runs $t=3$ to $5$.
  - Premium customer, Corporate client threads, and the remaining regular task run in priority order.

### Mutex Synchronization (Pre-defined Demo)
- Spawns 5 deposit threads (+100) and 5 withdrawal threads (-100) on a $1000 balance.
- **Without Mutex**: Context switches cause race conditions, resulting in final balances like $900 or $1100.
- **With Mutex**: Proper lock ordering guarantees the final balance is exactly $1000.

### Banker's Algorithm (Pre-defined Demo)
- Vault holds resources Cash (A), Gold (B), Securities (C) with available `[3, 3, 2]`.
- Initial state is evaluated as Safe with sequence: `Customer 1 -> Customer 3 -> Customer 4 -> Customer 0 -> Customer 2`.
- Safe request `[1, 0, 2]` by Customer 1 is granted.
- Unsafe request `[3, 3, 0]` by Customer 0 is denied as it leads to deadlock.
