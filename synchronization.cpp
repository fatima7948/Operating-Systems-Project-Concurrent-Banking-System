#include "synchronization.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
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

// ==========================================
// BankAccount Implementation
// ==========================================
BankAccount::BankAccount(int initial_balance) : balance(initial_balance) {
    InitializeCriticalSection(&cs);
}

BankAccount::~BankAccount() {
    DeleteCriticalSection(&cs);
}

int BankAccount::get_balance() const {
    return balance;
}

void BankAccount::deposit_unsafe(int amount, const std::string& thread_name) {
    std::cout << "[" << thread_name << "] Starting deposit of $" << amount << "...\n";
    int temp = balance;
    // Force context switch
    Sleep(50);
    temp += amount;
    balance = temp;
    std::cout << "[" << thread_name << "] Completed deposit of $" << amount 
              << ". (Simulated Balance: $" << balance << ")\n";
}

void BankAccount::withdraw_unsafe(int amount, const std::string& thread_name) {
    std::cout << "[" << thread_name << "] Starting withdrawal of $" << amount << "...\n";
    int temp = balance;
    Sleep(50);
    if (temp >= amount) {
        temp -= amount;
        balance = temp;
        std::cout << "[" << thread_name << "] Completed withdrawal of $" << amount 
                  << ". (Simulated Balance: $" << balance << ")\n";
    } else {
        std::cout << "[" << thread_name << "] Withdrawal failed! Insufficient funds. (Simulated Balance: $" << balance << ")\n";
    }
}

void BankAccount::deposit_safe(int amount, const std::string& thread_name) {
    EnterCriticalSection(&cs);
    std::cout << GREEN << "[" << thread_name << "] Acquired Lock. Starting deposit of $" << amount << "...\n" << RESET;
    int temp = balance;
    Sleep(50);
    temp += amount;
    balance = temp;
    std::cout << GREEN << "[" << thread_name << "] Completed deposit of $" << amount 
              << ". Balance: $" << balance << ". Releasing Lock.\n" << RESET;
    LeaveCriticalSection(&cs);
}

void BankAccount::withdraw_safe(int amount, const std::string& thread_name) {
    EnterCriticalSection(&cs);
    std::cout << RED << "[" << thread_name << "] Acquired Lock. Starting withdrawal of $" << amount << "...\n" << RESET;
    int temp = balance;
    Sleep(50);
    if (temp >= amount) {
        temp -= amount;
        balance = temp;
        std::cout << RED << "[" << thread_name << "] Completed withdrawal of $" << amount 
                  << ". Balance: $" << balance << ". Releasing Lock.\n" << RESET;
    } else {
        std::cout << RED << "[" << thread_name << "] Withdrawal failed! Insufficient funds ($" 
                  << balance << " < $" << amount << "). Releasing Lock.\n" << RESET;
    }
    LeaveCriticalSection(&cs);
}

// ==========================================
// Thread Runner Callbacks
// ==========================================
DWORD WINAPI AccountThreadFunc(LPVOID lpParam) {
    AccountThreadData* data = (AccountThreadData*)lpParam;
    if (data->is_safe) {
        if (data->is_deposit) {
            data->account->deposit_safe(data->amount, data->thread_name);
        } else {
            data->account->withdraw_safe(data->amount, data->thread_name);
        }
    } else {
        if (data->is_deposit) {
            data->account->deposit_unsafe(data->amount, data->thread_name);
        } else {
            data->account->withdraw_unsafe(data->amount, data->thread_name);
        }
    }
    return 0;
}

static int active_tellers = 0;
static CRITICAL_SECTION teller_cs;

DWORD WINAPI TellerThreadFunc(LPVOID lpParam) {
    TellerThreadData* data = (TellerThreadData*)lpParam;
    std::cout << "  [Customer " << data->customer_id << "] Arrived at bank. Waiting for teller counter...\n";
    
    // Acquire Semaphore (Wait until teller is free)
    WaitForSingleObject(data->semaphore, INFINITE);
    
    EnterCriticalSection(&teller_cs);
    active_tellers++;
    std::cout << "    " << GREEN << BOLD << "[Customer " << data->customer_id 
              << "] ENTERS teller. Active counters: " << active_tellers << RESET << "\n";
    LeaveCriticalSection(&teller_cs);
    
    // Simulate transaction time (500 - 1500 ms)
    int run_time = 500 + (rand() % 1000);
    Sleep(run_time);
    
    EnterCriticalSection(&teller_cs);
    active_tellers--;
    std::cout << "    " << YELLOW << "[Customer " << data->customer_id 
              << "] LEAVES teller after " << (run_time / 1000.0) << "s. Active counters: " 
              << active_tellers << RESET << "\n";
    LeaveCriticalSection(&teller_cs);
    
    // Release Semaphore (Teller is free)
    ReleaseSemaphore(data->semaphore, 1, NULL);
    return 0;
}

// ==========================================
// Mutex & Semaphore Demos
// ==========================================
void run_mutex_demo(int num_deposits, int num_withdrawals, int initial_bal, int txn_amount) {
    std::cout << "\n" << BOLD << GREEN << "=== DEMONSTRATING SHARED MEMORY & MUTEX LOCKS ===" << RESET << "\n";
    std::cout << "Initial Account Balance: $" << initial_bal << "\n";
    std::cout << "Spawning " << num_deposits << " Deposit Threads (each +$" << txn_amount 
              << ") and " << num_withdrawals << " Withdrawal Threads (each -$" << txn_amount << ").\n";
    int expected_bal = initial_bal + (num_deposits - num_withdrawals) * txn_amount;
    std::cout << "Expected final balance should be: $" << expected_bal << "\n\n";
    
    int total_threads = num_deposits + num_withdrawals;
    std::vector<HANDLE> threads(total_threads);
    std::vector<AccountThreadData> thread_data(total_threads);
    
    // CASE 1: Unsafe
    std::cout << BOLD << RED << "-------------------------------------------------------" << RESET << "\n";
    std::cout << BOLD << RED << "CASE 1: Simulating UNSAFE Transactions (No Mutex Lock)" << RESET << "\n";
    std::cout << BOLD << RED << "-------------------------------------------------------" << RESET << "\n";
    
    BankAccount account_unsafe(initial_bal);
    
    int idx = 0;
    for (int i = 0; i < num_deposits; ++i) {
        thread_data[idx] = { &account_unsafe, txn_amount, "Dep_T" + std::to_string(i+1), true, false };
        idx++;
    }
    for (int i = 0; i < num_withdrawals; ++i) {
        thread_data[idx] = { &account_unsafe, txn_amount, "With_T" + std::to_string(i+1), false, false };
        idx++;
    }
    
    // Shuffle indices for random execution order
    std::vector<int> indices(total_threads);
    for (int i = 0; i < total_threads; ++i) indices[i] = i;
    std::srand(std::time(0));
    std::random_shuffle(indices.begin(), indices.end());
    
    for (int i = 0; i < total_threads; ++i) {
        int id = indices[i];
        threads[id] = CreateThread(NULL, 0, AccountThreadFunc, &thread_data[id], 0, NULL);
    }
    
    // Join threads
    for (int i = 0; i < total_threads; ++i) {
        WaitForSingleObject(threads[i], INFINITE);
        CloseHandle(threads[i]);
    }
    
    std::cout << "\n" << BOLD << RED << "Unsafe Simulation Finished." << RESET << "\n";
    std::cout << "Expected Balance: $" << expected_bal << "\n";
    std::cout << "Actual Balance achieved: " << RED << "$" << account_unsafe.get_balance() << RESET << "\n";
    if (account_unsafe.get_balance() != expected_bal) {
        std::cout << RED << BOLD << "Race Condition Detected! Balance is incorrect because threads read/wrote overlapping data.\n" << RESET;
    } else {
        std::cout << YELLOW << "Note: Due to thread scheduling, balance happened to match, but is still vulnerable to race conditions.\n" << RESET;
    }

    // CASE 2: Safe
    std::cout << "\n" << BOLD << GREEN << "-------------------------------------------------------" << RESET << "\n";
    std::cout << BOLD << GREEN << "CASE 2: Simulating SAFE Transactions (With Mutex Lock)" << RESET << "\n";
    std::cout << BOLD << GREEN << "-------------------------------------------------------" << RESET << "\n";
    
    BankAccount account_safe(initial_bal);
    
    idx = 0;
    for (int i = 0; i < num_deposits; ++i) {
        thread_data[idx] = { &account_safe, txn_amount, "Dep_T" + std::to_string(i+1), true, true };
        idx++;
    }
    for (int i = 0; i < num_withdrawals; ++i) {
        thread_data[idx] = { &account_safe, txn_amount, "With_T" + std::to_string(i+1), false, true };
        idx++;
    }
    
    std::random_shuffle(indices.begin(), indices.end());
    for (int i = 0; i < total_threads; ++i) {
        int id = indices[i];
        threads[id] = CreateThread(NULL, 0, AccountThreadFunc, &thread_data[id], 0, NULL);
    }
    
    for (int i = 0; i < total_threads; ++i) {
        WaitForSingleObject(threads[i], INFINITE);
        CloseHandle(threads[i]);
    }
    
    std::cout << "\n" << BOLD << GREEN << "Safe Simulation Finished." << RESET << "\n";
    std::cout << "Expected Balance: $" << expected_bal << "\n";
    std::cout << "Actual Balance achieved: " << GREEN << "$" << account_safe.get_balance() << RESET << "\n";
    std::cout << GREEN << BOLD << "Success! Mutex lock prevented overlapping execution. Critical sections were synchronized.\n" << RESET;
}

void run_semaphore_demo(int num_customers, int max_concurrent) {
    active_tellers = 0;
    InitializeCriticalSection(&teller_cs);
    std::srand(std::time(0));
    
    std::cout << "\n" << BOLD << GREEN << "=== DEMONSTRATING SEMAPHORE (CONCURRENT ACCESS LIMIT) ===" << RESET << "\n";
    std::cout << "Limiting physical tellers/counters to: " << max_concurrent << "\n";
    std::cout << "Spawning " << num_customers << " customer threads arriving simultaneously...\n\n";
    
    // Create Win32 Semaphore
    HANDLE semaphore = CreateSemaphore(NULL, max_concurrent, max_concurrent, NULL);
    
    std::vector<HANDLE> threads(num_customers);
    std::vector<TellerThreadData> thread_data(num_customers);
    
    for (int i = 0; i < num_customers; ++i) {
        thread_data[i] = { i + 1, semaphore };
        threads[i] = CreateThread(NULL, 0, TellerThreadFunc, &thread_data[i], 0, NULL);
    }
    
    // Join threads
    for (int i = 0; i < num_customers; ++i) {
        WaitForSingleObject(threads[i], INFINITE);
        CloseHandle(threads[i]);
    }
    
    CloseHandle(semaphore);
    DeleteCriticalSection(&teller_cs);
    
    std::cout << "\n" << BOLD << GREEN << "Semaphore Simulation Finished. All " << num_customers << " customers processed." << RESET << "\n";
    std::cout << "Observe that no more than " << max_concurrent << " customers were in the counter area at any single time.\n";
}

void run_synchronization_demo() {
    run_mutex_demo(5, 5, 1000, 100);
    std::cout << "\nPress Enter to continue to Semaphore Demo...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    run_semaphore_demo(5, 2);
}

void run_synchronization_interactive() {
    std::cout << "\n" << BOLD << GREEN << "=== INTERACTIVE SYNCHRONIZATION SIMULATOR ===" << RESET << "\n";
    std::cout << "Choose Synchronization Concept to test:\n"
              << "1. Mutex Race Condition Demo\n"
              << "2. Semaphore Concurrency Limit Demo\n"
              << "Enter choice (1-2): ";
              
    int choice;
    if (!(std::cin >> choice)) {
        std::cout << RED << "Invalid choice.\n" << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    
    if (choice == 1) {
        int initial_bal, num_deposits, num_withdrawals, txn_amount;
        
        std::cout << "Enter Initial Account Balance ($): ";
        while (!(std::cin >> initial_bal) || initial_bal < 0) {
            std::cout << RED << "Invalid balance. Enter non-negative integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "Enter Number of Deposit Threads: ";
        while (!(std::cin >> num_deposits) || num_deposits < 0) {
            std::cout << RED << "Invalid number. Enter non-negative integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "Enter Number of Withdrawal Threads: ";
        while (!(std::cin >> num_withdrawals) || num_withdrawals < 0) {
            std::cout << RED << "Invalid number. Enter non-negative integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "Enter Transaction Amount for each ($): ";
        while (!(std::cin >> txn_amount) || txn_amount <= 0) {
            std::cout << RED << "Invalid amount. Enter positive integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        run_mutex_demo(num_deposits, num_withdrawals, initial_bal, txn_amount);
    } else if (choice == 2) {
        int num_customers, max_concurrent;
        
        std::cout << "Enter total number of customers arriving: ";
        while (!(std::cin >> num_customers) || num_customers <= 0) {
            std::cout << RED << "Invalid number. Enter positive integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "Enter Semaphore limit (available teller counters): ";
        while (!(std::cin >> max_concurrent) || max_concurrent <= 0) {
            std::cout << RED << "Invalid limit. Enter positive integer: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        run_semaphore_demo(num_customers, max_concurrent);
    } else {
        std::cout << RED << "Invalid option.\n" << RESET;
    }
}

void main_sync_menu() {
    int choice;
    while (true) {
        std::cout << "\n" << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << BOLD << CYAN << "    TASK 2: SYNCHRONIZATION MENU        " << RESET << "\n";
        std::cout << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << "1. Run Pre-defined Demo (Mutex & Semaphore Demos)\n"
                  << "2. Run Interactive Synchronization Simulator\n"
                  << "3. Return to Main Menu\n"
                  << "Select an option (1-3): ";
        if (!(std::cin >> choice)) {
            std::cout << RED << "Invalid choice. Please enter a number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        
        if (choice == 1) {
            run_synchronization_demo();
        } else if (choice == 2) {
            run_synchronization_interactive();
        } else if (choice == 3) {
            break;
        } else {
            std::cout << RED << "Invalid option! Please try again.\n" << RESET;
        }
    }
}
