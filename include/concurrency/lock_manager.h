#ifndef LUMINADB_LOCK_MANAGER_H
#define LUMINADB_LOCK_MANAGER_H

#include <unordered_map>
#include <mutex>
#include <condition_variable>
#include <vector>

namespace luminadb {

using txn_id_t = int32_t;
using rid_t = int32_t; // Simplified resource ID representing a record or page slot

enum class LockMode { SHARED, EXCLUSIVE };
enum class TxnState { GROWING, SHRINKING, COMMITTED, ABORTED };

struct LockRequest {
    txn_id_t txn_id;
    LockMode lock_mode;
    bool is_granted{false};
};

struct LockHead {
    LockMode granted_mode;
    std::vector<LockRequest> request_queue;
    std::condition_variable cv;
};

class LockManager {
public:
    LockManager() = default;

    // Acquire a lock on a specific resource RID
    bool LockShared(txn_id_t txn_id, rid_t rid);
    bool LockExclusive(txn_id_t txn_id, rid_t rid);

    // Release a lock explicitly
    bool Unlock(txn_id_t txn_id, rid_t rid);

    // Track state states manually for testing isolation transitions
    void SetTxnState(txn_id_t txn_id, TxnState state) { txn_states_[txn_id] = state; }
    TxnState GetTxnState(txn_id_t txn_id) { return txn_states_[txn_id]; }

private:
    std::mutex latch_;
    std::unordered_map<rid_t, LockHead> lock_table_;
    std::unordered_map<txn_id_t, TxnState> txn_states_;

    bool CheckCompatibility(const LockHead &lock_head, LockMode mode);
};

} // namespace luminadb

#endif // LUMINADB_LOCK_MANAGER_H