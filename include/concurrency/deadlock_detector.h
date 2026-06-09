#ifndef LUMINADB_DEADLOCK_DETECTOR_H
#define LUMINADB_DEADLOCK_DETECTOR_H

#include "concurrency/transaction.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace luminadb {

class LockManager;

class DeadlockDetector {
public:
    explicit DeadlockDetector(LockManager *lm) : lock_manager_(lm) {}

    // Add a directed waits-for edge: t1 is waiting for t2
    void AddEdge(txn_id_t t1, txn_id_t t2);
    
    // Remove a directed waits-for edge
    void RemoveEdge(txn_id_t t1, txn_id_t t2);

    // Evaluates graph via DFS to check for cycles. Returns true if a deadlock exists.
    bool HasDeadlock(txn_id_t *abort_txn_id);

    // Helper to clear the graph between evaluation intervals
    void ClearGraph() { wait_edges_.clear(); }

private:
    LockManager *lock_manager_;
    std::unordered_map<txn_id_t, std::unordered_set<txn_id_t>> wait_edges_;

    // Recursive DFS traversal worker method
    bool DFS(txn_id_t current_node, 
             std::unordered_set<txn_id_t> &visited, 
             std::unordered_set<txn_id_t> &on_stack, 
             txn_id_t *abort_txn_id);
};

} // namespace luminadb

#endif // LUMINADB_DEADLOCK_DETECTOR_H