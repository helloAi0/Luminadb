#include "concurrency/deadlock_detector.h"
#include <algorithm>
#include <iostream>

namespace luminadb {

void DeadlockDetector::AddEdge(txn_id_t t1, txn_id_t t2) {
    wait_edges_[t1].insert(t2);
}

void DeadlockDetector::RemoveEdge(txn_id_t t1, txn_id_t t2) {
    if (wait_edges_.find(t1) != wait_edges_.end()) {
        wait_edges_[t1].erase(t2);
    }
}

bool DeadlockDetector::DFS(txn_id_t current_node, 
                           std::unordered_set<txn_id_t> &visited, 
                           std::unordered_set<txn_id_t> &on_stack, 
                           txn_id_t *abort_txn_id) {
    visited.insert(current_node);
    on_stack.insert(current_node);

    // Inspect downstream dependency edges
    for (txn_id_t neighbor : wait_edges_[current_node]) {
        // If the neighbor node is currently active on our current recursion stack, we found a cycle!
        if (on_stack.find(neighbor) != on_stack.end()) {
            // Pick a victim to abort (e.g., the transaction with the higher ID number)
            *abort_txn_id = std::max(current_node, neighbor);
            return true;
        }
        
        if (visited.find(neighbor) == visited.end()) {
            if (DFS(neighbor, visited, on_stack, abort_txn_id)) {
                return true;
            }
        }
    }

    on_stack.erase(current_node);
    return false;
}

bool DeadlockDetector::HasDeadlock(txn_id_t *abort_txn_id) {
    std::unordered_set<txn_id_t> visited;
    std::unordered_set<txn_id_t> on_stack;

    for (const auto &pair : wait_edges_) {
        txn_id_t start_node = pair.first;
        if (visited.find(start_node) == visited.end()) {
            if (DFS(start_node, visited, on_stack, abort_txn_id)) {
                std::cout << "[DeadlockDetector] Cycle found! Selected Victim Txn ID to abort: " << *abort_txn_id << std::endl;
                return true;
            }
        }
    }
    return false;
}

} // namespace luminadb