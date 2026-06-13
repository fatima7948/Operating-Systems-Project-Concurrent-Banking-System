#ifndef MEMORY_H
#define MEMORY_H

#include <vector>
#include <string>

// Structure to capture simulation outputs for page replacement
struct PagingResult {
    int page_faults;
    int page_hits;
    double hit_ratio;
    double fault_ratio;
    // Holds the state of memory frames at each step
    std::vector<std::vector<int>> frame_history;
    // Identifies if a page fault occurred at each step
    std::vector<bool> page_fault_history;
};

// Paging Algorithms
PagingResult run_fifo(const std::vector<int>& pages, int capacity);
PagingResult run_lru(const std::vector<int>& pages, int capacity);

// Visualizers
void print_paging_steps(const std::string& algo_name,
                         const std::vector<int>& pages,
                         int capacity,
                         const PagingResult& result);

void print_paging_comparison(const std::vector<int>& pages,
                             int capacity,
                             const PagingResult& fifo_res,
                             const PagingResult& lru_res);

// Menu and Demos
void run_memory_demo();
void run_memory_interactive();
void main_memory_menu();

#endif // MEMORY_H
