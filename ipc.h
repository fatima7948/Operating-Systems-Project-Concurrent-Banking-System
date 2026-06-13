#ifndef IPC_H
#define IPC_H

#include <windows.h>
#include <string>
#include <queue>

// Transaction Request structure (sent from Customer Producer to Bank Server Consumer)
struct TransactionRequest {
    std::string customer_name;
    std::string type;         // "DEPOSIT" or "WITHDRAWAL" or "BALANCE_INQUIRY"
    int account_num;
    int amount;
};

// Transaction Response structure (sent back from Bank Server to Customer Client)
struct TransactionResponse {
    std::string customer_name;
    bool success;
    int balance;
    std::string message;
};

// Thread-safe queue representing the Bank IPC Message Queue using Win32 API
class MessageQueue {
private:
    std::queue<TransactionRequest> q;
    CRITICAL_SECTION queue_cs;
    HANDLE items_semaphore; // Counts items in queue
    bool finished;
public:
    MessageQueue();
    ~MessageQueue();
    void push(const TransactionRequest& req);
    bool pop(TransactionRequest& req);
    void set_finished();
    void reset();
};

// Structures for Win32 thread parameter passing
struct ClientThreadData {
    std::string name;
    std::string type;
    int acc_num;
    int amount;
    MessageQueue* req_queue;
};

void run_ipc_demo();
void run_ipc_interactive();
void main_ipc_menu();

#endif // IPC_H
