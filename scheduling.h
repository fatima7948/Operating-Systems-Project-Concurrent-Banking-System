#ifndef SCHEDULING_H
#define SCHEDULING_H

#include <string>
#include <vector>

// Structure representing a customer transaction request (process)
struct Process {
    std::string name;
    int arrival;
    int burst;
    int priority;
    int remaining;          // Used for preemptive and RR scheduling
    int start_time;
    int completion_time;
    int waiting_time;
    int turnaround_time;
};

// Structure representing an execution block on the Gantt chart
struct GanttSegment {
    std::string name;
    int start;
    int end;
};

// Core algorithms
void run_fcfs(std::vector<Process> processes, std::vector<GanttSegment>& gantt, std::vector<Process>& results, double& avg_wt, double& avg_tat);
void run_priority_preemptive(std::vector<Process> processes, std::vector<GanttSegment>& gantt, std::vector<Process>& results, double& avg_wt, double& avg_tat);
void run_round_robin(std::vector<Process> processes, int quantum, std::vector<GanttSegment>& gantt, std::vector<Process>& results, double& avg_wt, double& avg_tat);

// Visualizers
void print_gantt_chart(const std::vector<GanttSegment>& gantt);
void print_results_table(const std::vector<Process>& results, double avg_wt, double avg_tat);

// Menus and demos
std::vector<Process> get_scheduling_demo_processes();
void run_scheduling_demo();
void run_scheduling_interactive();
void main_scheduling_menu();

#endif // SCHEDULING_H
