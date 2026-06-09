#include "concurrency/lock_manager.h"
#include <iostream>
#include <algorithm>

namespace luminadb {

bool LockManager::CheckCompatibility(const LockHead &lock_head, LockMode mode) {
    if (lock_head.request_queue.empty()) return true;
    
    // If resource is held exclusively, no one else can join
    if (mode == LockMode::EXCLUSIVE) {
        return false;
    }
    // If requesting shared, it's only compatible if current granted mode is shared
    return lock_head.granted_mode == LockMode::SHARED;
}

bool LockManager::LockShared(txn_id_t txn_id, rid_t rid) {
    std::unique_lock<std::mutex> lock(latch_);

    // Initialize txn state if new
    if (txn_states_.find(txn_id) == txn_states_.end()) {
        txn_states_[txn_id] = TxnState::GROWING;
    }

    // Strict 2PL Violation Check
    if (txn_states_[txn_id] == TxnState::SHRINKING) {
        std::cout << "[LockManager] Txn " << txn_id << " Aborted! 2PL Violation: Lock requested in Shrinking Phase." << std::endl;
        txn_states_[txn_id] = TxnState::ABORTED;
        return false;
    }

    LockHead &lock_head = lock_table_[rid];
    LockRequest req{txn_id, LockMode::SHARED, false};
    lock_head.request_queue.push_back(req);

    // Block until the lock becomes compatible
    while (!CheckCompatibility(lock_head, LockMode::SHARED)) {
    // Wait for 500ms. If it times out, throw an exception or return false
    if (lock_head.cv.wait_for(lock, std::chrono::milliseconds(500)) == std::cv_status::timeout) {
        std::cout << "[LockManager] Deadlock suspected! Txn " << txn_id << " timed out." << std::endl;
        txn_states_[txn_id] = TxnState::ABORTED;
        return false; // Abort the transaction immediately
    }
    }

    // Grant the lock
    for (auto &r : lock_head.request_queue) {
        if (r.txn_id == txn_id) {
            r.is_granted = true;
            break;
        }
    }
    lock_head.granted_mode = LockMode::SHARED;
    std::cout << "[LockManager] Txn " << txn_id << " GRANTED Shared Lock on RID: " << rid << std::endl;
    return true;
}

bool LockManager::LockExclusive(txn_id_t txn_id, rid_t rid) {
    std::unique_lock<std::mutex> lock(latch_);

    if (txn_states_.find(txn_id) == txn_states_.end()) {
        txn_states_[txn_id] = TxnState::GROWING;
    }

    if (txn_states_[txn_id] == TxnState::SHRINKING) {
        std::cout << "[LockManager] Txn " << txn_id << " Aborted! 2PL Violation: Lock requested in Shrinking Phase." << std::endl;
        txn_states_[txn_id] = TxnState::ABORTED;
        return false;
    }

    LockHead &lock_head = lock_table_[rid];
    LockRequest req{txn_id, LockMode::EXCLUSIVE, false};
    lock_head.request_queue.push_back(req);

    // Exclusive locks require a completely empty/compatible queue
    while (lock_head.request_queue.size() > 1 || (lock_head.request_queue.size() == 1 && lock_head.request_queue[0].txn_id != txn_id)) {
        std::cout << "[LockManager] Txn " << txn_id << " waiting for Exclusive Lock on RID: " << rid << std::endl;
        lock_head.cv.wait(lock);
    }

    lock_head.request_queue[0].is_granted = true;
    lock_head.granted_mode = LockMode::EXCLUSIVE;
    std::cout << "[LockManager] Txn " << txn_id << " GRANTED Exclusive Lock on RID: " << rid << std::endl;
    return true;
}

bool LockManager::Unlock(txn_id_t txn_id, rid_t rid) {
    std::unique_lock<std::mutex> lock(latch_);

    if (lock_table_.find(rid) == lock_table_.end()) return false;
    LockHead &lock_head = lock_table_[rid];

    // Transition transaction to Shrinking phase if it was Growing (2PL enforcement)
    if (txn_states_[txn_id] == TxnState::GROWING) {
        txn_states_[txn_id] = TxnState::SHRINKING;
        std::cout << "[LockManager] Txn " << txn_id << " transitioned to SHRINKING phase." << std::endl;
    }

    // Remove request from queue
    auto &queue = lock_head.request_queue;
    queue.erase(std::remove_if(queue.begin(), queue.end(),
                               [txn_id](const LockRequest &req) { return req.txn_id == txn_id; }),
                queue.end());

    std::cout << "[LockManager] Txn " << txn_id << " UNLOCKED RID: " << rid << std::endl;

    // Notify waiting threads to evaluate compatibility conditions again
    lock_head.cv.notify_all();
    return true;
}

} // namespace luminadb