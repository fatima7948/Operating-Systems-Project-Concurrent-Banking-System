#include <iostream>
#include <limits>
#include "scheduling.h"
#include "synchronization.h"
#include "deadlock.h"
#include "ipc.h"
#include "memory.h"

// ANSI Colors
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"

void print_banner() {
    std::cout << CYAN << BOLD;
    std::cout << "\n=================================================================\n";
    std::cout << "          BANKING SYSTEM OPERATING SYSTEM SIMULATOR             \n";
    std::cout << "=================================================================\n";
    std::cout << RESET;
}

int main() {
    int choice;
    while (true) {
        print_banner();
        std::cout << BOLD << "MAIN SIMULATION MENU:\n" << RESET
                  << "1. Threading & CPU Scheduling (FCFS, Preemptive Priority, RR)\n"
                  << "2. Thread Synchronization (Mutex Locks & Semaphores)\n"
                  << "3. Deadlock Handling (Banker's Resource Allocation)\n"
                  << "4. Inter-Process Communication (Producer-Consumer Message Queue)\n"
                  << "5. Memory Management (FIFO vs LRU Page Replacement)\n"
                  << "6. Exit Simulator\n"
                  << BOLD << "Select module to execute (1-6): " << RESET;
                  
        if (!(std::cin >> choice)) {
            std::cout << RED << "Invalid entry. Please enter a valid menu number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        
        switch (choice) {
            case 1:
                main_scheduling_menu();
                break;
            case 2:
                main_sync_menu();
                break;
            case 3:
                main_deadlock_menu();
                break;
            case 4:
                main_ipc_menu();
                break;
            case 5:
                main_memory_menu();
                break;
            case 6:
                std::cout << GREEN << BOLD << "\nThank you for using the Banking OS Simulator. Goodbye!\n" << RESET;
                return 0;
            default:
                std::cout << RED << "Invalid choice! Enter a number between 1 and 6.\n" << RESET;
                break;
        }
    }
    return 0;
}
