#ifndef SYNCHRONIZATION_H
#define SYNCHRONIZATION_H

#include <windows.h>
#include <string>

// Bank Account Class using Win32 CRITICAL_SECTION for synchronization
class BankAccount {
private:
    int balance;
    CRITICAL_SECTION cs;
public:
    BankAccount(int initial_balance = 1000);
    ~BankAccount();
    int get_balance() const;
    
    // Unsafe operations demonstrating race conditions
    void deposit_unsafe(int amount, const std::string& thread_name);
    void withdraw_unsafe(int amount, const std::string& thread_name);
    
    // Safe operations protected by CRITICAL_SECTION
    void deposit_safe(int amount, const std::string& thread_name);
    void withdraw_safe(int amount, const std::string& thread_name);
};

// Parameter structure for Win32 Mutex thread execution
struct AccountThreadData {
    BankAccount* account;
    int amount;
    std::string thread_name;
    bool is_deposit;
    bool is_safe;
};

// Parameter structure for Win32 Semaphore teller thread execution
struct TellerThreadData {
    int customer_id;
    HANDLE semaphore;
};

// Simulation runners
void run_mutex_demo(int num_deposits, int num_withdrawals, int initial_bal, int txn_amount);
void run_semaphore_demo(int num_customers, int max_concurrent);

void run_synchronization_demo();
void run_synchronization_interactive();
void main_sync_menu();

#endif // SYNCHRONIZATION_H
