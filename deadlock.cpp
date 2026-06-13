#include "deadlock.h"
#include <iostream>
#include <iomanip>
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
#define UNDER   "\033[4m"

bool is_safe_state(const std::vector<std::vector<int>>& allocation,
                    const std::vector<std::vector<int>>& max_need,
                    const std::vector<int>& available,
                    std::vector<int>& safe_sequence) {
    int p = allocation.size();
    if (p == 0) return true;
    int r = available.size();
    
    std::vector<int> work = available;
    std::vector<bool> finish(p, false);
    safe_sequence.clear();
    
    // Compute need matrix
    std::vector<std::vector<int>> need(p, std::vector<int>(r));
    for (int i = 0; i < p; ++i) {
        for (int j = 0; j < r; ++j) {
            need[i][j] = max_need[i][j] - allocation[i][j];
        }
    }
    
    // Find an evaluation order
    for (int step = 0; step < p; ++step) {
        bool found = false;
        for (int i = 0; i < p; ++i) {
            if (!finish[i]) {
                bool possible = true;
                for (int j = 0; j < r; ++j) {
                    if (need[i][j] > work[j]) {
                        possible = false;
                        break;
                    }
                }
                
                if (possible) {
                    for (int j = 0; j < r; ++j) {
                        work[j] += allocation[i][j];
                    }
                    finish[i] = true;
                    safe_sequence.push_back(i);
                    found = true;
                    break;
                }
            }
        }
        // If we couldn't find any process to run in this step, system is unsafe
        if (!found) break;
    }
    
    return safe_sequence.size() == (size_t)p;
}

bool request_resources(int process_id,
                       const std::vector<int>& request,
                       std::vector<std::vector<int>>& allocation,
                       std::vector<std::vector<int>>& max_need,
                       std::vector<int>& available,
                       std::vector<int>& safe_sequence) {
    int p = allocation.size();
    int r = available.size();
    
    // Safety check on limits
    for (int j = 0; j < r; ++j) {
        int need_j = max_need[process_id][j] - allocation[process_id][j];
        if (request[j] > need_j) {
            std::cout << RED << BOLD << "  [Banker] DENIED: Process " << process_id 
                      << " requested more than its declared max need! (Req: " << request[j] 
                      << ", Max Need Remaining: " << need_j << ")\n" << RESET;
            return false;
        }
        if (request[j] > available[j]) {
            std::cout << YELLOW << BOLD << "  [Banker] WAITING: Process " << process_id 
                      << " must wait. Resources are currently unavailable in the vault.\n" << RESET;
            return false;
        }
    }
    
    // Temporarily allocate resources
    for (int j = 0; j < r; ++j) {
        available[j] -= request[j];
        allocation[process_id][j] += request[j];
    }
    
    // Verify system safety
    if (is_safe_state(allocation, max_need, available, safe_sequence)) {
        // Safe, allocation confirmed
        return true;
    } else {
        // Unsafe, rollback allocation
        for (int j = 0; j < r; ++j) {
            available[j] += request[j];
            allocation[process_id][j] -= request[j];
        }
        return false;
    }
}

void print_banker_state(const std::vector<std::vector<int>>& allocation,
                        const std::vector<std::vector<int>>& max_need,
                        const std::vector<int>& available) {
    int p = allocation.size();
    int r = available.size();
    
    std::cout << "\n" << BOLD << UNDER << "Current System Resource State:" << RESET << "\n";
    std::cout << "Available Resources (Vault): [ ";
    for (int res : available) std::cout << res << " ";
    std::cout << "]\n\n";
    
    std::cout << std::left << std::setw(10) << "Customer" 
              << " | " << std::setw(15) << "Allocation" 
              << " | " << std::setw(15) << "Max Need" 
              << " | " << std::setw(15) << "Remaining Need" << "\n";
    std::cout << std::string(60, '-') << "\n";
    
    for (int i = 0; i < p; ++i) {
        std::cout << "Customer " << i << "  | [ ";
        for (int j = 0; j < r; ++j) std::cout << allocation[i][j] << " ";
        std::cout << "]   | [ ";
        for (int j = 0; j < r; ++j) std::cout << max_need[i][j] << " ";
        std::cout << "]   | [ ";
        for (int j = 0; j < r; ++j) std::cout << (max_need[i][j] - allocation[i][j]) << " ";
        std::cout << "]\n";
    }
    std::cout << std::string(60, '-') << "\n\n";
}

void run_deadlock_demo() {
    std::cout << "\n" << BOLD << GREEN << "=== RUNNING PRE-DEFINED BANKER'S ALGORITHM DEMO ===" << RESET << "\n";
    
    // Setup 5 customers, 3 resource types (Cash, Gold, Securities)
    std::vector<std::vector<int>> allocation = {
        {0, 1, 0}, // Customer 0 (Regular A)
        {2, 0, 0}, // Customer 1 (Regular B)
        {3, 0, 2}, // Customer 2 (Premium C)
        {2, 1, 1}, // Customer 3 (VIP D)
        {0, 0, 2}  // Customer 4 (Corporate E)
    };
    std::vector<std::vector<int>> max_need = {
        {7, 5, 3},
        {3, 2, 2},
        {9, 0, 2},
        {2, 2, 2},
        {4, 3, 3}
    };
    std::vector<int> available = {3, 3, 2};
    std::vector<int> safe_seq;
    
    print_banker_state(allocation, max_need, available);
    
    // Check initial state
    std::cout << BOLD << "Step 1: Check if the initial state is safe..." << RESET << "\n";
    if (is_safe_state(allocation, max_need, available, safe_seq)) {
        std::cout << GREEN << BOLD << "  [Safe] System is in a SAFE state." << RESET << "\n";
        std::cout << "  Safe Sequence: ";
        for (size_t i = 0; i < safe_seq.size(); ++i) {
            std::cout << "Customer " << safe_seq[i] << (i == safe_seq.size() - 1 ? "" : " -> ");
        }
        std::cout << "\n\n";
    } else {
        std::cout << RED << BOLD << "  [Unsafe] System is in an UNSAFE state!\n\n" << RESET;
    }
    
    // Request Case 1: SAFE REQUEST
    int requester1 = 1;
    std::vector<int> request1 = {1, 0, 2}; // Request within remaining need (1,2,2) and within available (3,3,2)
    std::cout << BOLD << "Step 2: Customer " << requester1 << " requests loans: [ ";
    for (int r : request1) std::cout << r << " ";
    std::cout << "]" << RESET << "\n";
    
    if (request_resources(requester1, request1, allocation, max_need, available, safe_seq)) {
        std::cout << GREEN << BOLD << "  [Granted] Request is safe. Resources allocated successfully." << RESET << "\n";
        std::cout << "  New Safe Sequence: ";
        for (size_t i = 0; i < safe_seq.size(); ++i) {
            std::cout << "Customer " << safe_seq[i] << (i == safe_seq.size() - 1 ? "" : " -> ");
        }
        std::cout << "\n";
        print_banker_state(allocation, max_need, available);
    } else {
        std::cout << RED << BOLD << "  [Denied] Request is unsafe and rejected to prevent deadlock!\n" << RESET;
    }
    
    // Request Case 2: UNSAFE REQUEST (leads to deadlock)
    int requester2 = 0;
    std::vector<int> request2 = {3, 3, 0}; // Available is [2, 3, 0] now. Request is within available.
    std::cout << BOLD << "Step 3: Customer " << requester2 << " requests loans: [ ";
    for (int r : request2) std::cout << r << " ";
    std::cout << "]" << RESET << "\n";
    
    if (request_resources(requester2, request2, allocation, max_need, available, safe_seq)) {
        std::cout << GREEN << BOLD << "  [Granted] Request is safe. Resources allocated." << RESET << "\n";
    } else {
        std::cout << RED << BOLD << "  [Denied] Request rejected! Granting these resources makes the system unsafe (potential deadlock)." << RESET << "\n";
        std::cout << "  Vault contents remain preserved: [ ";
        for (int r : available) std::cout << r << " ";
        std::cout << "]\n";
    }
}

void run_deadlock_interactive() {
    std::cout << "\n" << BOLD << GREEN << "=== INTERACTIVE DEADLOCK PREVENTER ===" << RESET << "\n";
    
    int p, r;
    std::cout << "Enter number of customers: ";
    if (!(std::cin >> p) || p <= 0) {
        std::cout << RED << "Invalid input.\n" << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    
    std::cout << "Enter number of resource types: ";
    if (!(std::cin >> r) || r <= 0) {
        std::cout << RED << "Invalid input.\n" << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    
    std::vector<std::vector<int>> allocation(p, std::vector<int>(r));
    std::vector<std::vector<int>> max_need(p, std::vector<int>(r));
    std::vector<int> available(r);
    
    std::cout << "\nEnter Allocation Matrix (" << p << " x " << r << "):\n";
    for (int i = 0; i < p; ++i) {
        std::cout << "  Customer " << i << ": ";
        for (int j = 0; j < r; ++j) {
            while (!(std::cin >> allocation[i][j]) || allocation[i][j] < 0) {
                std::cout << RED << "Invalid. Enter non-negative integer: " << RESET;
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }
    
    std::cout << "\nEnter Max Need Matrix (" << p << " x " << r << "):\n";
    for (int i = 0; i < p; ++i) {
        std::cout << "  Customer " << i << ": ";
        for (int j = 0; j < r; ++j) {
            while (!(std::cin >> max_need[i][j]) || max_need[i][j] < allocation[i][j]) {
                std::cout << RED << "Invalid (must be >= allocation): " << RESET;
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }
    
    std::cout << "\nEnter Available resources in bank vault (" << r << " values): ";
    for (int j = 0; j < r; ++j) {
        while (!(std::cin >> available[j]) || available[j] < 0) {
            std::cout << RED << "Invalid. Enter non-negative integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
    
    print_banker_state(allocation, max_need, available);
    
    std::vector<int> safe_seq;
    if (is_safe_state(allocation, max_need, available, safe_seq)) {
        std::cout << GREEN << BOLD << "Initial State is SAFE." << RESET << "\n";
        std::cout << "Safe Sequence: ";
        for (size_t i = 0; i < safe_seq.size(); ++i) {
            std::cout << "Customer " << safe_seq[i] << (i == safe_seq.size() - 1 ? "" : " -> ");
        }
        std::cout << "\n";
    } else {
        std::cout << RED << BOLD << "Initial State is UNSAFE! System is already in danger of deadlock.\n" << RESET;
    }
    
    // Ask for request simulation
    std::cout << "\nDo you want to simulate a loan request? (y/n): ";
    char choice;
    std::cin >> choice;
    if (choice == 'y' || choice == 'Y') {
        int req_id;
        std::cout << "Enter requesting Customer ID (0 to " << (p-1) << "): ";
        while (!(std::cin >> req_id) || req_id < 0 || req_id >= p) {
            std::cout << RED << "Invalid ID. Enter within range: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::vector<int> request(r);
        std::cout << "Enter loan request vector (" << r << " values): ";
        for (int j = 0; j < r; ++j) {
            while (!(std::cin >> request[j]) || request[j] < 0) {
                std::cout << RED << "Invalid value: " << RESET;
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
        
        std::cout << "\nProcessing request for Customer " << req_id << "...\n";
        if (request_resources(req_id, request, allocation, max_need, available, safe_seq)) {
            std::cout << GREEN << BOLD << "REQUEST GRANTED! State remains safe." << RESET << "\n";
            std::cout << "New Safe Sequence: ";
            for (size_t i = 0; i < safe_seq.size(); ++i) {
                std::cout << "Customer " << safe_seq[i] << (i == safe_seq.size() - 1 ? "" : " -> ");
            }
            std::cout << "\n";
            print_banker_state(allocation, max_need, available);
        } else {
            std::cout << RED << BOLD << "REQUEST DENIED! Granting makes the system unsafe." << RESET << "\n";
        }
    }
}

void main_deadlock_menu() {
    int choice;
    while (true) {
        std::cout << "\n" << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << BOLD << CYAN << "      TASK 3: DEADLOCK HANDLING          " << RESET << "\n";
        std::cout << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << "1. Run Pre-defined Banker's Demo (Safe & Unsafe requests)\n"
                  << "2. Run Interactive Banker's Simulator\n"
                  << "3. Return to Main Menu\n"
                  << "Select an option (1-3): ";
        if (!(std::cin >> choice)) {
            std::cout << RED << "Invalid choice. Please enter a number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        
        if (choice == 1) {
            run_deadlock_demo();
        } else if (choice == 2) {
            run_deadlock_interactive();
        } else if (choice == 3) {
            break;
        } else {
            std::cout << RED << "Invalid option! Please try again.\n" << RESET;
        }
    }
}
