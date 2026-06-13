#ifndef DEADLOCK_H
#define DEADLOCK_H

#include <vector>
#include <string>

// Checks safety of the system, and computes a safe sequence if it is safe.
// 'need' is computed as max_need[i][j] - allocation[i][j].
bool is_safe_state(const std::vector<std::vector<int>>& allocation,
                    const std::vector<std::vector<int>>& max_need,
                    const std::vector<int>& available,
                    std::vector<int>& safe_sequence);

// Validates a resource request from a process.
// Temporarily allocates resources and tests if the resulting state is safe.
// Updates allocation, max_need, and available if safe.
bool request_resources(int process_id,
                       const std::vector<int>& request,
                       std::vector<std::vector<int>>& allocation,
                       std::vector<std::vector<int>>& max_need,
                       std::vector<int>& available,
                       std::vector<int>& safe_sequence);

// Visualizers
void print_banker_state(const std::vector<std::vector<int>>& allocation,
                        const std::vector<std::vector<int>>& max_need,
                        const std::vector<int>& available);

void run_deadlock_demo();
void run_deadlock_interactive();
void main_deadlock_menu();

#endif // DEADLOCK_H
