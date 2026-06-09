#ifndef LUMINADB_RECOVERY_ENGINE_H
#define LUMINADB_RECOVERY_ENGINE_H

#include "recovery/log_record.h"
#include "recovery/log_manager.h"
#include "storage/disk_manager.hpp"
#include "buffer/buffer_pool_manager.hpp"
#include <unordered_map>
#include <vector>
#include <string>

namespace luminadb {

struct TransactionTableEntry {
    txn_id_t txn_id;
    lsn_t last_lsn;
    bool is_active;
};

struct DirtyPageTableEntry {
    page_id_t page_id;
    lsn_t rec_lsn;
};

class RecoveryEngine {
public:
    RecoveryEngine(DiskManager *disk_manager, BufferPoolManager *bpm, const std::string &log_file_name)
        : disk_manager_(disk_manager), bpm_(bpm), log_file_name_(log_file_name) {}

    // Main entry point called on database startup
    void RunRecovery();

private:
    void AnalyzePhase();
    void RedoPhase();
    void UndoPhase();

    DiskManager *disk_manager_;
    BufferPoolManager *bpm_;
    std::string log_file_name_;

    // ARIES runtime state tracking
    std::unordered_map<txn_id_t, TransactionTableEntry> active_txns_;
    std::unordered_map<page_id_t, lsn_t> dirty_page_table_; // page_id -> rec_lsn
};

} // namespace luminadb

#endif // LUMINADB_RECOVERY_ENGINE_H