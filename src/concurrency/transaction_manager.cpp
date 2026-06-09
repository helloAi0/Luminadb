#include "concurrency/transaction_manager.h"
#include "concurrency/lock_manager.h"

namespace luminadb {

Transaction* TransactionManager::Begin() {
    std::lock_guard<std::mutex> lock(latch_);
    txn_id_t txn_id = next_txn_id_++;
    auto txn = std::make_unique<Transaction>(txn_id);
    Transaction* ptr = txn.get();
    txn_map_[txn_id] = std::move(txn);
    return ptr;
}

void TransactionManager::Commit(Transaction *txn) {
    std::lock_guard<std::mutex> lock(latch_);
    txn->SetState(TransactionState::COMMITTED);
    // Real engines would flush logs here!
}

void TransactionManager::Abort(Transaction *txn) {
    std::lock_guard<std::mutex> lock(latch_);
    txn->SetState(TransactionState::ABORTED);
}

Transaction* TransactionManager::GetTransaction(txn_id_t txn_id) {
    std::lock_guard<std::mutex> lock(latch_);
    auto iter = txn_map_.find(txn_id);
    if (iter == txn_map_.end()) return nullptr;
    return iter->second.get();
}

} // namespace luminadb