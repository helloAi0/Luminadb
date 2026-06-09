#ifndef LUMINADB_TRANSACTION_MANAGER_H
#define LUMINADB_TRANSACTION_MANAGER_H

#include "concurrency/transaction.h"
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <memory>

namespace luminadb {

class LockManager; // Clean forward declaration

class TransactionManager {
public:
    explicit TransactionManager(LockManager *lock_manager) 
        : next_txn_id_(1), lock_manager_(lock_manager) {}

    Transaction* Begin();
    void Commit(Transaction *txn);
    void Abort(Transaction *txn);

    Transaction* GetTransaction(txn_id_t txn_id);

private:
    std::atomic<txn_id_t> next_txn_id_;
    LockManager *lock_manager_;
    std::mutex latch_;
    std::unordered_map<txn_id_t, std::unique_ptr<Transaction>> txn_map_;
};

} // namespace luminadb

#endif // LUMINADB_TRANSACTION_MANAGER_H