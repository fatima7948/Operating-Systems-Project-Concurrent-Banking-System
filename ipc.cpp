#include "ipc.h"
#include <iostream>
#include <vector>
#include <map>
#include <cstdlib>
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

// ==========================================
// MessageQueue Implementation
// ==========================================
MessageQueue::MessageQueue() {
    InitializeCriticalSection(&queue_cs);
    items_semaphore = CreateSemaphore(NULL, 0, 1000, NULL);
    finished = false;
}

MessageQueue::~MessageQueue() {
    DeleteCriticalSection(&queue_cs);
    CloseHandle(items_semaphore);
}

void MessageQueue::push(const TransactionRequest& req) {
    EnterCriticalSection(&queue_cs);
    q.push(req);
    LeaveCriticalSection(&queue_cs);
    // Increment semaphore count by 1 to signal waiting threads
    ReleaseSemaphore(items_semaphore, 1, NULL);
}

bool MessageQueue::pop(TransactionRequest& req) {
    while (true) {
        EnterCriticalSection(&queue_cs);
        if (q.empty() && finished) {
            LeaveCriticalSection(&queue_cs);
            return false;
        }
        LeaveCriticalSection(&queue_cs);
        
        // Wait up to 100ms for an item to arrive
        DWORD waitResult = WaitForSingleObject(items_semaphore, 100);
        
        EnterCriticalSection(&queue_cs);
        if (waitResult == WAIT_OBJECT_0 && !q.empty()) {
            req = q.front();
            q.pop();
            LeaveCriticalSection(&queue_cs);
            return true;
        }
        LeaveCriticalSection(&queue_cs);
        
        // If timed out and finished is true, exit
        EnterCriticalSection(&queue_cs);
        if (finished && q.empty()) {
            LeaveCriticalSection(&queue_cs);
            return false;
        }
        LeaveCriticalSection(&queue_cs);
    }
}

void MessageQueue::set_finished() {
    EnterCriticalSection(&queue_cs);
    finished = true;
    LeaveCriticalSection(&queue_cs);
    // Release once to wake up any threads blocked in WaitForSingleObject
    ReleaseSemaphore(items_semaphore, 1, NULL);
}

void MessageQueue::reset() {
    EnterCriticalSection(&queue_cs);
    finished = false;
    std::queue<TransactionRequest> empty;
    std::swap(q, empty);
    LeaveCriticalSection(&queue_cs);
    
    CloseHandle(items_semaphore);
    items_semaphore = CreateSemaphore(NULL, 0, 1000, NULL);
}

// ==========================================
// Database & Threads
// ==========================================
static std::map<int, int> bank_accounts; // account_num -> balance
static CRITICAL_SECTION db_cs;

DWORD WINAPI BankServerConsumerFunc(LPVOID lpParam) {
    MessageQueue* req_queue = (MessageQueue*)lpParam;
    std::cout << BLUE << BOLD << "[Server IPC] Bank Server Consumer thread started and listening...\n" << RESET;
    TransactionRequest req;
    
    while (req_queue->pop(req)) {
        std::cout << BLUE << "[Server IPC] Pop Request -> Customer: " << req.customer_name 
                  << ", Type: " << req.type << ", Acc#: " << req.account_num 
                  << ", Amt: $" << req.amount << "\n" << RESET;
                  
        // Simulate database lookup and update time
        Sleep(200);
        
        EnterCriticalSection(&db_cs);
        TransactionResponse res;
        res.customer_name = req.customer_name;
        
        if (bank_accounts.find(req.account_num) == bank_accounts.end()) {
            res.success = false;
            res.balance = 0;
            res.message = "Account not found.";
        } else {
            if (req.type == "DEPOSIT") {
                bank_accounts[req.account_num] += req.amount;
                res.success = true;
                res.balance = bank_accounts[req.account_num];
                res.message = "Deposit successful.";
            } else if (req.type == "WITHDRAWAL") {
                if (bank_accounts[req.account_num] >= req.amount) {
                    bank_accounts[req.account_num] -= req.amount;
                    res.success = true;
                    res.balance = bank_accounts[req.account_num];
                    res.message = "Withdrawal successful.";
                } else {
                    res.success = false;
                    res.balance = bank_accounts[req.account_num];
                    res.message = "Insufficient funds.";
                }
            } else {
                res.success = true;
                res.balance = bank_accounts[req.account_num];
                res.message = "Balance inquiry successful.";
            }
        }
        LeaveCriticalSection(&db_cs);
        
        // Log response dispatch
        if (res.success) {
            std::cout << GREEN << BOLD << "[Server IPC] Response Sent -> SUCCESS. Client: " 
                      << res.customer_name << ". New Balance: $" << res.balance 
                      << " (" << res.message << ")\n" << RESET;
        } else {
            std::cout << RED << BOLD << "[Server IPC] Response Sent -> FAILURE. Client: " 
                      << res.customer_name << ". Msg: " << res.message << "\n" << RESET;
        }
    }
    std::cout << BLUE << BOLD << "[Server IPC] Bank Server consumer thread shutting down...\n" << RESET;
    return 0;
}

DWORD WINAPI CustomerProducerFunc(LPVOID lpParam) {
    ClientThreadData* data = (ClientThreadData*)lpParam;
    std::cout << YELLOW << "[Customer Client: " << data->name << "] Sending " << data->type 
              << " request of $" << data->amount << " to account #" << data->acc_num << "...\n" << RESET;
              
    TransactionRequest req = {data->name, data->type, data->acc_num, data->amount};
    data->req_queue->push(req);
    
    // Wait for server processing time
    Sleep(300);
    std::cout << YELLOW << "[Customer Client: " << data->name << "] Response acknowledged from Server!\n" << RESET;
    return 0;
}

// ==========================================
// Simulation Demos & Interactives
// ==========================================
void run_ipc_demo() {
    std::cout << "\n" << BOLD << GREEN << "=== RUNNING PRE-DEFINED IPC PRODUCER-CONSUMER DEMO ===" << RESET << "\n";
    
    InitializeCriticalSection(&db_cs);
    
    // Initialize standard bank accounts
    {
        EnterCriticalSection(&db_cs);
        bank_accounts.clear();
        bank_accounts[101] = 1000;
        bank_accounts[102] = 2500;
        bank_accounts[103] = 500;
        LeaveCriticalSection(&db_cs);
    }
    
    std::cout << "Initial Bank Database Accounts:\n"
              << "  Account #101: $1000\n"
              << "  Account #102: $2500\n"
              << "  Account #103: $500\n\n";
              
    MessageQueue req_queue;
    
    // Spawn Server Consumer Thread
    HANDLE server_thread = CreateThread(NULL, 0, BankServerConsumerFunc, &req_queue, 0, NULL);
    
    // Set up Customer Producer data
    std::vector<ClientThreadData> client_data = {
        { "Reg_Cust_A", "DEPOSIT", 101, 300, &req_queue },
        { "Prem_Cust_B", "WITHDRAWAL", 102, 400, &req_queue },
        { "VIP_Cust_C", "DEPOSIT", 103, 1000, &req_queue },
        { "Corp_Client_T1", "WITHDRAWAL", 102, 3000, &req_queue } // Insufficient funds
    };
    
    int num_clients = client_data.size();
    std::vector<HANDLE> clients(num_clients);
    
    // Spawn Customer Producer Threads
    for (int i = 0; i < num_clients; ++i) {
        clients[i] = CreateThread(NULL, 0, CustomerProducerFunc, &client_data[i], 0, NULL);
    }
    
    // Join customer threads
    for (int i = 0; i < num_clients; ++i) {
        WaitForSingleObject(clients[i], INFINITE);
        CloseHandle(clients[i]);
    }
    
    // Notify Server that no more requests will arrive
    Sleep(500);
    req_queue.set_finished();
    
    // Join server consumer thread
    WaitForSingleObject(server_thread, INFINITE);
    CloseHandle(server_thread);
    
    DeleteCriticalSection(&db_cs);
    
    std::cout << "\n" << BOLD << GREEN << "IPC Simulation Finished." << RESET << "\n";
    std::cout << BOLD << UNDER << "Final Bank Database Accounts:" << RESET << "\n";
    for (const auto& acc : bank_accounts) {
        std::cout << "  Account #" << acc.first << ": $" << acc.second << "\n";
    }
}

void run_ipc_interactive() {
    std::cout << "\n" << BOLD << GREEN << "=== INTERACTIVE IPC PRODUCER-CONSUMER ===" << RESET << "\n";
    
    int num_accs;
    std::cout << "Enter number of initial accounts to set up: ";
    if (!(std::cin >> num_accs) || num_accs <= 0) {
        std::cout << RED << "Invalid input.\n" << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return;
    }
    
    InitializeCriticalSection(&db_cs);
    
    EnterCriticalSection(&db_cs);
    bank_accounts.clear();
    for (int i = 0; i < num_accs; ++i) {
        int acc_num, balance;
        std::cout << "  Enter Account Number (e.g. 10" << i << "): ";
        while (!(std::cin >> acc_num)) {
            std::cout << RED << "Invalid: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "  Enter Initial Balance ($): ";
        while (!(std::cin >> balance) || balance < 0) {
            std::cout << RED << "Invalid balance: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        bank_accounts[acc_num] = balance;
    }
    LeaveCriticalSection(&db_cs);
    
    int num_txns;
    std::cout << "\nEnter number of customer transactions: ";
    while (!(std::cin >> num_txns) || num_txns <= 0) {
        std::cout << RED << "Invalid. Enter positive integer: " << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    std::vector<ClientThreadData> txns(num_txns);
    MessageQueue req_queue;
    
    // Read transaction structures
    for (int i = 0; i < num_txns; ++i) {
        txns[i].req_queue = &req_queue;
        std::cout << "--- Transaction #" << (i+1) << " ---\n";
        std::cout << "  Enter Customer Name: ";
        std::cin >> txns[i].name;
        
        std::cout << "  Enter Type (DEPOSIT / WITHDRAWAL): ";
        std::cin >> txns[i].type;
        for (auto& c : txns[i].type) c = std::toupper(c);
        while (txns[i].type != "DEPOSIT" && txns[i].type != "WITHDRAWAL") {
            std::cout << RED << "  Invalid Type. Enter DEPOSIT or WITHDRAWAL: " << RESET;
            std::cin >> txns[i].type;
            for (auto& c : txns[i].type) c = std::toupper(c);
        }
        
        std::cout << "  Enter Account Number: ";
        while (!(std::cin >> txns[i].acc_num)) {
            std::cout << RED << "  Invalid: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        
        std::cout << "  Enter Amount ($): ";
        while (!(std::cin >> txns[i].amount) || txns[i].amount <= 0) {
            std::cout << RED << "  Invalid. Enter positive amount: " << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
    
    std::cout << "\nStarting IPC client-server simulation...\n";
    
    // Start Server
    HANDLE server_thread = CreateThread(NULL, 0, BankServerConsumerFunc, &req_queue, 0, NULL);
    
    // Start Clients
    std::vector<HANDLE> clients(num_txns);
    for (int i = 0; i < num_txns; ++i) {
        clients[i] = CreateThread(NULL, 0, CustomerProducerFunc, &txns[i], 0, NULL);
    }
    
    // Join clients
    for (int i = 0; i < num_txns; ++i) {
        WaitForSingleObject(clients[i], INFINITE);
        CloseHandle(clients[i]);
    }
    
    // Shutdown server
    Sleep(500);
    req_queue.set_finished();
    WaitForSingleObject(server_thread, INFINITE);
    CloseHandle(server_thread);
    
    DeleteCriticalSection(&db_cs);
    
    std::cout << "\n" << BOLD << GREEN << "Interactive IPC Simulation Finished." << RESET << "\n";
    std::cout << BOLD << UNDER << "Final Bank Database Accounts:" << RESET << "\n";
    for (const auto& acc : bank_accounts) {
        std::cout << "  Account #" << acc.first << ": $" << acc.second << "\n";
    }
}

void main_ipc_menu() {
    int choice;
    while (true) {
        std::cout << "\n" << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << BOLD << CYAN << "     TASK 4: MESSAGE PASSING & IPC       " << RESET << "\n";
        std::cout << BOLD << CYAN << "=========================================" << RESET << "\n";
        std::cout << "1. Run Pre-defined IPC Demo (Client-Server Queue)\n"
                  << "2. Run Interactive IPC Simulator\n"
                  << "3. Return to Main Menu\n"
                  << "Select an option (1-3): ";
        if (!(std::cin >> choice)) {
            std::cout << RED << "Invalid choice. Please enter a number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        
        if (choice == 1) {
            run_ipc_demo();
        } else if (choice == 2) {
            run_ipc_interactive();
        } else if (choice == 3) {
            break;
        } else {
            std::cout << RED << "Invalid option! Please try again.\n" << RESET;
        }
    }
}
