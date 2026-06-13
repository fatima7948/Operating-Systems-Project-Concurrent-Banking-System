#include "scheduling.h"
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <queue>
#include <stdexcept>
#include <limits>

// ANSI Colors
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"
#define ITALIC  "\033[3m"

void run_fcfs(std::vector<Process> processes, std::vector<GanttSegment>& gantt, std::vector<Process>& results, double& avg_wt, double& avg_tat) {
    std::sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        if (a.arrival == b.arrival) return a.name < b.name;
        return a.arrival < b.arrival;
    });
    
    int current_time = 0;
    results.clear();
    gantt.clear();
    
    for (auto& p : processes) {
        if (current_time < p.arrival) {
            gantt.push_back({"IDLE", current_time, p.arrival});
            current_time = p.arrival;
        }
        p.start_time = current_time;
        current_time += p.burst;
        p.completion_time = current_time;
        p.turnaround_time = p.completion_time - p.arrival;
        p.waiting_time = p.turnaround_time - p.burst;
        
        gantt.push_back({p.name, p.start_time, p.completion_time});
        results.push_back(p);
    }
    
    double total_wt = 0, total_tat = 0;
    for (const auto& r : results) {
        total_wt += r.waiting_time;
        total_tat += r.turnaround_time;
    }
    avg_wt = total_wt / processes.size();
    avg_tat = total_tat / processes.size();
}

void run_priority_preemptive(std::vector<Process> processes, std::vector<GanttSegment>& gantt, std::vector<Process>& results, double& avg_wt, double& avg_tat) {
    int n = processes.size();
    for (auto& p : processes) {
        p.remaining = p.burst;
        p.start_time = -1;
        p.completion_time = -1;
    }
    
    int current_time = 0;
    int completed = 0;
    std::vector<GanttSegment> raw_gantt;
    std::string last_process = "";
    int segment_start = 0;
    
    while (completed < n) {
        int idx = -1;
        int highest_priority = -1;
        
        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival <= current_time && processes[i].remaining > 0) {
                if (processes[i].priority > highest_priority) {
                    highest_priority = processes[i].priority;
                    idx = i;
                } else if (processes[i].priority == highest_priority) {
                    // Tie-breaker: earlier arrival, then name
                    if (idx == -1 || processes[i].arrival < processes[idx].arrival) {
                        idx = i;
                    }
                }
            }
        }
        
        if (idx == -1) {
            if (last_process != "") {
                raw_gantt.push_back({last_process, segment_start, current_time});
                last_process = "";
            }
            // Find next arrival
            int next_arrival = -1;
            for (int i = 0; i < n; ++i) {
                if (processes[i].arrival > current_time && processes[i].remaining > 0) {
                    if (next_arrival == -1 || processes[i].arrival < next_arrival) {
                        next_arrival = processes[i].arrival;
                    }
                }
            }
            if (next_arrival != -1) {
                raw_gantt.push_back({"IDLE", current_time, next_arrival});
                current_time = next_arrival;
            } else {
                current_time++;
            }
            segment_start = current_time;
            continue;
        }
        
        auto& curr_p = processes[idx];
        if (last_process != curr_p.name) {
            if (last_process != "") {
                raw_gantt.push_back({last_process, segment_start, current_time});
            }
            last_process = curr_p.name;
            segment_start = current_time;
        }
        
        if (curr_p.start_time == -1) {
            curr_p.start_time = current_time;
        }
        
        curr_p.remaining--;
        current_time++;
        
        if (curr_p.remaining == 0) {
            curr_p.completion_time = current_time;
            curr_p.turnaround_time = curr_p.completion_time - curr_p.arrival;
            curr_p.waiting_time = curr_p.turnaround_time - curr_p.burst;
            completed++;
            
            raw_gantt.push_back({curr_p.name, segment_start, current_time});
            last_process = "";
            segment_start = current_time;
        }
    }
    
    // Merge consecutive segments
    gantt.clear();
    for (const auto& segment : raw_gantt) {
        if (segment.start == segment.end) continue;
        if (!gantt.empty() && gantt.back().name == segment.name && gantt.back().end == segment.start) {
            gantt.back().end = segment.end;
        } else {
            gantt.push_back(segment);
        }
    }
    
    results = processes;
    double total_wt = 0, total_tat = 0;
    for (const auto& r : results) {
        total_wt += r.waiting_time;
        total_tat += r.turnaround_time;
    }
    avg_wt = total_wt / n;
    avg_tat = total_tat / n;
}

void run_round_robin(std::vector<Process> processes, int quantum, std::vector<GanttSegment>& gantt, std::vector<Process>& results, double& avg_wt, double& avg_tat) {
    int n = processes.size();
    for (auto& p : processes) {
        p.remaining = p.burst;
        p.start_time = -1;
        p.completion_time = -1;
    }
    
    std::sort(processes.begin(), processes.end(), [](const Process& a, const Process& b) {
        if (a.arrival == b.arrival) return a.name < b.name;
        return a.arrival < b.arrival;
    });
    
    int current_time = 0;
    gantt.clear();
    results.clear();
    
    std::queue<int> ready_queue;
    std::vector<bool> in_queue(n, false);
    
    for (int i = 0; i < n; ++i) {
        if (processes[i].arrival <= current_time) {
            ready_queue.push(i);
            in_queue[i] = true;
        }
    }
    
    int completed = 0;
    while (completed < n) {
        if (ready_queue.empty()) {
            int next_arrival = -1;
            for (int i = 0; i < n; ++i) {
                if (processes[i].remaining > 0 && !in_queue[i]) {
                    if (next_arrival == -1 || processes[i].arrival < next_arrival) {
                        next_arrival = processes[i].arrival;
                    }
                }
            }
            if (next_arrival != -1) {
                gantt.push_back({"IDLE", current_time, next_arrival});
                current_time = next_arrival;
                for (int i = 0; i < n; ++i) {
                    if (processes[i].arrival <= current_time && !in_queue[i]) {
                        ready_queue.push(i);
                        in_queue[i] = true;
                    }
                }
            } else {
                current_time++;
            }
            continue;
        }
        
        int idx = ready_queue.front();
        ready_queue.pop();
        
        auto& curr_p = processes[idx];
        if (curr_p.start_time == -1) {
            curr_p.start_time = current_time;
        }
        
        int exec_time = std::min(quantum, curr_p.remaining);
        gantt.push_back({curr_p.name, current_time, current_time + exec_time});
        current_time += exec_time;
        curr_p.remaining -= exec_time;
        
        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival <= current_time && !in_queue[i] && processes[i].remaining > 0) {
                ready_queue.push(i);
                in_queue[i] = true;
            }
        }
        
        if (curr_p.remaining > 0) {
            ready_queue.push(idx);
        } else {
            curr_p.completion_time = current_time;
            curr_p.turnaround_time = curr_p.completion_time - curr_p.arrival;
            curr_p.waiting_time = curr_p.turnaround_time - curr_p.burst;
            completed++;
            results.push_back(curr_p);
        }
    }
    
    std::sort(results.begin(), results.end(), [](const Process& a, const Process& b) {
        return a.arrival < b.arrival;
    });
    
    double total_wt = 0, total_tat = 0;
    for (const auto& r : results) {
        total_wt += r.waiting_time;
        total_tat += r.turnaround_time;
    }
    avg_wt = total_wt / n;
    avg_tat = total_tat / n;
}

void print_gantt_chart(const std::vector<GanttSegment>& gantt) {
    if (gantt.empty()) {
        std::cout << "Empty Gantt chart.\n";
        return;
    }
    
    int total_dur = gantt.back().end - gantt.front().start;
    if (total_dur == 0) return;
    
    std::string top = "+";
    std::string middle = "|";
    std::string bottom = "+";
    std::string times = "0";
    
    for (const auto& segment : gantt) {
        int dur = segment.end - segment.start;
        if (dur <= 0) continue;
        
        int width = std::max(9, (int)((double)dur / total_dur * 60));
        
        top += std::string(width, '-') + "+";
        
        std::string label = segment.name;
        if (label.length() > (size_t)(width - 2)) {
            label = label.substr(0, width - 3) + "..";
        }
        int padding = width - label.length();
        int left_pad = padding / 2;
        int right_pad = padding - left_pad;
        middle += std::string(left_pad, ' ') + label + std::string(right_pad, ' ') + "|";
        
        bottom += std::string(width, '-') + "+";
        
        std::string end_str = std::to_string(segment.end);
        times += std::string(width - end_str.length() + 1, ' ') + end_str;
    }
    
    std::cout << "\n" << BOLD << CYAN << "Gantt Chart (CPU Timeline):" << RESET << "\n";
    std::cout << top << "\n";
    std::cout << middle << "\n";
    std::cout << bottom << "\n";
    std::cout << times << "\n";
}

void print_results_table(const std::vector<Process>& results, double avg_wt, double avg_tat) {
    std::cout << "\n" << BOLD << std::left 
              << std::setw(18) << "Customer Name" << " | "
              << std::setw(7) << "Arrival" << " | "
              << std::setw(5) << "Burst" << " | "
              << std::setw(8) << "Priority" << " | "
              << std::setw(5) << "Start" << " | "
              << std::setw(10) << "Completion" << " | "
              << std::setw(7) << "Waiting" << " | "
              << std::setw(10) << "Turnaround" << RESET << "\n";
    std::cout << std::string(88, '-') << "\n";
    
    for (const auto& data : results) {
        std::string color_prefix = "";
        if (data.name.find("VIP") != std::string::npos) color_prefix = RED + std::string(BOLD);
        else if (data.name.find("Prem") != std::string::npos) color_prefix = CYAN;
        else if (data.name.find("Corp") != std::string::npos) color_prefix = YELLOW;
        
        std::cout << color_prefix << std::left << std::setw(18) << data.name << RESET << " | "
                  << std::setw(7) << data.arrival << " | "
                  << std::setw(5) << data.burst << " | "
                  << std::setw(8) << data.priority << " | "
                  << std::setw(5) << data.start_time << " | "
                  << std::setw(10) << data.completion_time << " | "
                  << std::setw(7) << data.waiting_time << " | "
                  << std::setw(10) << data.turnaround_time << "\n";
    }
    std::cout << std::string(88, '-') << "\n";
    std::cout << BOLD << "Average Waiting Time: " << RESET << GREEN << std::fixed << std::setprecision(2) << avg_wt << " ms" << RESET << "\n";
    std::cout << BOLD << "Average Turnaround Time: " << RESET << GREEN << std::fixed << std::setprecision(2) << avg_tat << " ms" << RESET << "\n\n";
}

std::vector<Process> get_scheduling_demo_processes() {
    return {
        {"Reg_Cust_A", 0, 4, 1, 0, 0, 0, 0, 0},
        {"Prem_Cust_B", 1, 3, 3, 0, 0, 0, 0, 0},
        {"Corp_Client_T1", 2, 2, 2, 0, 0, 0, 0, 0},
        {"Corp_Client_T2", 2, 1, 2, 0, 0, 0, 0, 0},
        {"Corp_Client_T3", 2, 1, 2, 0, 0, 0, 0, 0},
        {"VIP_Cust_C", 3, 2, 5, 0, 0, 0, 0, 0}
    };
}

void run_scheduling_demo() {
    std::vector<Process> processes = get_scheduling_demo_processes();
    std::vector<GanttSegment> gantt;
    std::vector<Process> results;
    double avg_wt, avg_tat;
    
    std::cout << "\n" << BOLD << GREEN << "=== RUNNING PRE-DEFINED SCHEDULING DEMO ===" << RESET << "\n";
    std::cout << "Customer requests simulated:\n"
              << "  1. " << BOLD << "Reg_Cust_A" << RESET << " (Regular, Priority 1, Arrives at 0, Burst 4)\n"
              << "  2. " << BOLD << "Prem_Cust_B" << RESET << " (Premium, Priority 3, Arrives at 1, Burst 3)\n"
              << "  3. " << BOLD << "Corp_Client" << RESET << " (Corporate, Priority 2, Arrives at 2, Spawns 3 Threads: T1 [Burst 2], T2 [Burst 1], T3 [Burst 1])\n"
              << "  4. " << BOLD << "VIP_Cust_C" << RESET << " (VIP, Priority 5, Arrives at 3, Burst 2)\n";
              
    // 1. FCFS
    std::cout << "\n" << BOLD << YELLOW << "-----------------------------------------" << RESET << "\n";
    std::cout << BOLD << YELLOW << "1. FIRST-COME, FIRST-SERVED (FCFS) DEMO" << RESET << "\n";
    std::cout << BOLD << YELLOW << "-----------------------------------------" << RESET << "\n";
    run_fcfs(processes, gantt, results, avg_wt, avg_tat);
    print_gantt_chart(gantt);
    print_results_table(results, avg_wt, avg_tat);
    
    // 2. Preemptive Priority
    std::cout << "\n" << BOLD << YELLOW << "-----------------------------------------" << RESET << "\n";
    std::cout << BOLD << YELLOW << "2. PREEMPTIVE PRIORITY SCHEDULING DEMO" << RESET << "\n";
    std::cout << BOLD << YELLOW << "-----------------------------------------" << RESET << "\n";
    std::cout << BOLD << ITALIC << "Notice how VIP_Cust_C (Priority 5) preempts Corporate Client and Premium Customer at t=3!" << RESET << "\n";
    run_priority_preemptive(processes, gantt, results, avg_wt, avg_tat);
    print_gantt_chart(gantt);
    print_results_table(results, avg_wt, avg_tat);
    
    // 3. Round Robin
    int quantum = 2;
    std::cout << "\n" << BOLD << YELLOW << "-----------------------------------------" << RESET << "\n";
    std::cout << BOLD << YELLOW << "3. ROUND ROBIN SCHEDULING (Quantum = " << quantum << " ms) DEMO" << RESET << "\n";
    std::cout << BOLD << YELLOW << "-----------------------------------------" << RESET << "\n";
    run_round_robin(processes, quantum, gantt, results, avg_wt, avg_tat);
    print_gantt_chart(gantt);
    print_results_table(results, avg_wt, avg_tat);
}

void run_scheduling_interactive() {
    std::cout << "\n" << BOLD << GREEN << "=== INTERACTIVE CPU SCHEDULER ===" << RESET << "\n";
    int n;
    std::cout << "Enter the number of customer requests to schedule: ";
    if (!(std::cin >> n) || n <= 0) {
        std::cout << RED << "Invalid number. Aborting.\n" << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    
    std::cout << "\nCustomer Types & Priorities:\n"
              << "  - VIP Customer: Priority 5 (Highest)\n"
              << "  - Premium Customer: Priority 3\n"
              << "  - Corporate Client Thread: Priority 2\n"
              << "  - Regular Customer: Priority 1 (Lowest)\n"
              << "You can use these or enter custom priorities (higher number = higher priority).\n\n";
              
    std::vector<Process> processes;
    for (int i = 0; i < n; ++i) {
        Process p;
        std::cout << "--- Customer Request #" << (i+1) << " ---\n";
        std::cout << "Enter Name: ";
        std::cin >> p.name;
        
        std::cout << "Enter Arrival Time (ms): ";
        while (!(std::cin >> p.arrival) || p.arrival < 0) {
            std::cout << RED << "Invalid arrival. Enter non-negative integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "Enter Burst Time (ms): ";
        while (!(std::cin >> p.burst) || p.burst <= 0) {
            std::cout << RED << "Invalid burst. Enter positive integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "Enter Priority (integer): ";
        while (!(std::cin >> p.priority)) {
            std::cout << RED << "Invalid priority. Enter integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        p.remaining = p.burst;
        p.start_time = p.completion_time = p.waiting_time = p.turnaround_time = 0;
        processes.push_back(p);
    }
    
    std::cout << "\nLoaded " << processes.size() << " requests. Choose scheduling algorithm:\n"
              << "1. First-Come, First-Served (FCFS)\n"
              << "2. Preemptive Priority\n"
              << "3. Round Robin (RR)\n"
              << "Enter choice (1-3): ";
              
    int choice;
    if (!(std::cin >> choice)) {
        std::cout << RED << "Invalid choice.\n" << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    
    std::vector<GanttSegment> gantt;
    std::vector<Process> results;
    double avg_wt, avg_tat;
    
    if (choice == 1) {
        run_fcfs(processes, gantt, results, avg_wt, avg_tat);
        print_gantt_chart(gantt);
        print_results_table(results, avg_wt, avg_tat);
    } else if (choice == 2) {
        run_priority_preemptive(processes, gantt, results, avg_wt, avg_tat);
        print_gantt_chart(gantt);
        print_results_table(results, avg_wt, avg_tat);
    } else if (choice == 3) {
        int quantum;
        std::cout << "Enter Time Quantum (ms): ";
        while (!(std::cin >> quantum) || quantum <= 0) {
            std::cout << RED << "Invalid quantum. Enter positive integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        run_round_robin(processes, quantum, gantt, results, avg_wt, avg_tat);
        print_gantt_chart(gantt);
        print_results_table(results, avg_wt, avg_tat);
    } else {
        std::cout << RED << "Invalid option selected.\n" << RESET;
    }
}

void main_scheduling_menu() {
    int choice;
    while (true) {
        std::cout << "\n" << BOLD << CYAN << "===================================" << RESET << "\n";
        std::cout << BOLD << CYAN << "    TASK 1: CPU SCHEDULER MENU     " << RESET << "\n";
        std::cout << BOLD << CYAN << "===================================" << RESET << "\n";
        std::cout << "1. Run Pre-defined Demo (FCFS, Preemptive Priority, Round Robin)\n"
                  << "2. Run Interactive CPU Simulator\n"
                  << "3. Return to Main Menu\n"
                  << "Select an option (1-3): ";
        if (!(std::cin >> choice)) {
            std::cout << RED << "Invalid choice. Please enter a number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        
        if (choice == 1) {
            run_scheduling_demo();
        } else if (choice == 2) {
            run_scheduling_interactive();
        } else if (choice == 3) {
            break;
        } else {
            std::cout << RED << "Invalid option! Please try again.\n" << RESET;
        }
    }
}
