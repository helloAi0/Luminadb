#ifndef LUMINADB_TRANSACTION_H
#define LUMINADB_TRANSACTION_H

#include <unordered_set>
#include <cstdint>

namespace luminadb {

using txn_id_t = int32_t;
using page_id_t = int32_t;

enum class TransactionState { GROWING, SHRINKING, COMMITTED, ABORTED };

class Transaction {
public:
    explicit Transaction(txn_id_t txn_id) 
        : txn_id_(txn_id), state_(TransactionState::GROWING) {}

    txn_id_t GetTxnId() const { return txn_id_; }
    
    void SetState(TransactionState state) { state_ = state; }
    TransactionState GetState() const { return state_; }

    void AddWritePage(page_id_t page_id) { write_set_.insert(page_id); }
    const std::unordered_set<page_id_t>& GetWriteSet() const { return write_set_; }

private:
    txn_id_t txn_id_;
    TransactionState state_;
    std::unordered_set<page_id_t> write_set_;
};

} // namespace luminadb

#endif // LUMINADB_TRANSACTION_H