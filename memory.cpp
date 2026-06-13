#include "memory.h"
#include <iostream>
#include <iomanip>
#include <map>
#include <algorithm>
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

PagingResult run_fifo(const std::vector<int>& pages, int capacity) {
    PagingResult res;
    res.page_faults = 0;
    res.page_hits = 0;
    
    std::vector<int> frames;
    int next_to_replace = 0;
    
    for (int page : pages) {
        bool hit = false;
        for (int f : frames) {
            if (f == page) {
                hit = true;
                break;
            }
        }
        
        if (hit) {
            res.page_hits++;
            res.page_fault_history.push_back(false);
        } else {
            res.page_faults++;
            res.page_fault_history.push_back(true);
            if (frames.size() < (size_t)capacity) {
                frames.push_back(page);
            } else {
                frames[next_to_replace] = page;
                next_to_replace = (next_to_replace + 1) % capacity;
            }
        }
        res.frame_history.push_back(frames);
    }
    
    res.hit_ratio = (double)res.page_hits / pages.size();
    res.fault_ratio = (double)res.page_faults / pages.size();
    return res;
}

PagingResult run_lru(const std::vector<int>& pages, int capacity) {
    PagingResult res;
    res.page_faults = 0;
    res.page_hits = 0;
    
    std::vector<int> frames;
    std::map<int, int> last_used_time; // page -> last access time step (index)
    
    for (size_t i = 0; i < pages.size(); ++i) {
        int page = pages[i];
        bool hit = false;
        for (int f : frames) {
            if (f == page) {
                hit = true;
                break;
            }
        }
        
        if (hit) {
            res.page_hits++;
            res.page_fault_history.push_back(false);
            last_used_time[page] = i;
        } else {
            res.page_faults++;
            res.page_fault_history.push_back(true);
            if (frames.size() < (size_t)capacity) {
                frames.push_back(page);
                last_used_time[page] = i;
            } else {
                // Find LRU page among the pages in frames
                int lru_page = -1;
                int min_time = 1e9;
                int replace_idx = -1;
                
                for (size_t k = 0; k < frames.size(); ++k) {
                    int frame_page = frames[k];
                    if (last_used_time[frame_page] < min_time) {
                        min_time = last_used_time[frame_page];
                        lru_page = frame_page;
                        replace_idx = k;
                    }
                }
                
                // Evict lru_page
                frames[replace_idx] = page;
                last_used_time[page] = i;
            }
        }
        res.frame_history.push_back(frames);
    }
    
    res.hit_ratio = (double)res.page_hits / pages.size();
    res.fault_ratio = (double)res.page_faults / pages.size();
    return res;
}

void print_paging_steps(const std::string& algo_name,
                         const std::vector<int>& pages,
                         int capacity,
                         const PagingResult& result) {
    std::cout << "\n" << BOLD << YELLOW << "Step-by-Step Paging for " << algo_name 
              << " (Frames: " << capacity << "):" << RESET << "\n";
    std::cout << "Page Request: ";
    for (int p : pages) std::cout << std::setw(3) << p;
    std::cout << "\n" << std::string(14 + pages.size() * 3, '-') << "\n";
    
    for (int row = 0; row < capacity; ++row) {
        std::cout << "Frame " << row << "    : ";
        for (size_t col = 0; col < pages.size(); ++col) {
            if (row < (int)result.frame_history[col].size()) {
                std::cout << std::setw(3) << result.frame_history[col][row];
            } else {
                std::cout << "   ";
            }
        }
        std::cout << "\n";
    }
    std::cout << "Page Fault  : ";
    for (size_t col = 0; col < pages.size(); ++col) {
        if (result.page_fault_history[col]) {
            std::cout << RED << std::setw(3) << "F" << RESET;
        } else {
            std::cout << GREEN << std::setw(3) << "H" << RESET;
        }
    }
    std::cout << "\n" << std::string(14 + pages.size() * 3, '-') << "\n";
    std::cout << "Total Faults: " << RED << result.page_faults << RESET 
              << " | Total Hits: " << GREEN << result.page_hits << RESET 
              << " | Hit Ratio: " << GREEN << (result.hit_ratio * 100) << "%" << RESET << "\n";
}

void print_paging_comparison(const std::vector<int>& pages,
                             int capacity,
                             const PagingResult& fifo_res,
                             const PagingResult& lru_res) {
    std::cout << "\n" << BOLD << CYAN << "=== PAGE REPLACEMENT ALGORITHMS COMPARISON ===" << RESET << "\n";
    std::cout << std::left << std::setw(15) << "Algorithm" 
              << " | " << std::setw(12) << "Page Faults" 
              << " | " << std::setw(12) << "Page Hits" 
              << " | " << std::setw(12) << "Hit Ratio" 
              << " | " << std::setw(12) << "Fault Ratio" << "\n";
    std::cout << std::string(75, '-') << "\n";
    
    std::cout << "FIFO            " 
              << " | " << std::setw(12) << fifo_res.page_faults 
              << " | " << std::setw(12) << fifo_res.page_hits 
              << " | " << std::fixed << std::setprecision(2) << (fifo_res.hit_ratio * 100) << "%" 
              << " | " << (fifo_res.fault_ratio * 100) << "%\n";
              
    std::cout << "LRU             " 
              << " | " << std::setw(12) << lru_res.page_faults 
              << " | " << std::setw(12) << lru_res.page_hits 
              << " | " << (lru_res.hit_ratio * 100) << "%" 
              << " | " << (lru_res.fault_ratio * 100) << "%\n";
    std::cout << std::string(75, '-') << "\n";
    
    if (lru_res.page_faults < fifo_res.page_faults) {
        std::cout << GREEN << BOLD << "LRU performed better with fewer page faults!" << RESET << "\n";
    } else if (lru_res.page_faults > fifo_res.page_faults) {
        std::cout << GREEN << BOLD << "FIFO performed better in this instance (Belady's Anomaly / specific sequence)!" << RESET << "\n";
    } else {
        std::cout << YELLOW << BOLD << "Both algorithms performed equally on this sequence." << RESET << "\n";
    }
}

void run_memory_demo() {
    std::cout << "\n" << BOLD << GREEN << "=== RUNNING PRE-DEFINED PAGE REPLACEMENT DEMO ===" << RESET << "\n";
    
    // Simulate loading customer account files (page references)
    std::vector<int> pages = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    int capacity = 3;
    
    std::cout << "Simulated Page Access Sequence (Customer Accounts): [ ";
    for (int p : pages) std::cout << p << " ";
    std::cout << "]\n";
    std::cout << "Physical Frame Limit (Ram Cache Capacity): " << capacity << "\n";
    
    PagingResult fifo_res = run_fifo(pages, capacity);
    PagingResult lru_res = run_lru(pages, capacity);
    
    print_paging_steps("First-In, First-Out (FIFO)", pages, capacity, fifo_res);
    print_paging_steps("Least Recently Used (LRU)", pages, capacity, lru_res);
    
    print_paging_comparison(pages, capacity, fifo_res, lru_res);
}

void run_memory_interactive() {
    std::cout << "\n" << BOLD << GREEN << "=== INTERACTIVE PAGE REPLACEMENT SIMULATOR ===" << RESET << "\n";
    
    int n, capacity;
    std::cout << "Enter number of page accesses (references): ";
    while (!(std::cin >> n) || n <= 0) {
        std::cout << RED << "Invalid. Enter positive integer: " << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    std::vector<int> pages(n);
    std::cout << "Enter page access sequence (space-separated integers representing customer account indices): ";
    for (int i = 0; i < n; ++i) {
        while (!(std::cin >> pages[i]) || pages[i] < 0) {
            std::cout << RED << "Invalid value: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
    
    std::cout << "Enter frame memory capacity: ";
    while (!(std::cin >> capacity) || capacity <= 0) {
        std::cout << RED << "Invalid capacity: " << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    PagingResult fifo_res = run_fifo(pages, capacity);
    PagingResult lru_res = run_lru(pages, capacity);
    
    print_paging_steps("First-In, First-Out (FIFO)", pages, capacity, fifo_res);
    print_paging_steps("Least Recently Used (LRU)", pages, capacity, lru_res);
    
    print_paging_comparison(pages, capacity, fifo_res, lru_res);
}

void main_memory_menu() {
    int choice;
    while (true) {
        std::cout << "\n" << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << BOLD << CYAN << "      TASK 5: MEMORY MANAGEMENT          " << RESET << "\n";
        std::cout << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << "1. Run Pre-defined Paging Demo (FIFO vs LRU)\n"
                  << "2. Run Interactive Paging Simulator\n"
                  << "3. Return to Main Menu\n"
                  << "Select an option (1-3): ";
        if (!(std::cin >> choice)) {
            std::cout << RED << "Invalid choice. Please enter a number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        
        if (choice == 1) {
            run_memory_demo();
        } else if (choice == 2) {
            run_memory_interactive();
        } else if (choice == 3) {
            break;
        } else {
            std::cout << RED << "Invalid option! Please try again.\n" << RESET;
        }
    }
}
