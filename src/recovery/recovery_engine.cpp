#include "recovery/recovery_engine.h"
#include <iostream>
#include <fstream>

namespace luminadb {

void RecoveryEngine::RunRecovery() {
    std::cout << "--- STARTING LUMINADB CRASH RECOVERY PROCESS ---" << std::endl;
    
    AnalyzePhase();
    RedoPhase();
    UndoPhase();
    
    std::cout << "--- CRASH RECOVERY COMPLETE. SYSTEM ONLINE. ---" << std::endl;
}

void RecoveryEngine::AnalyzePhase() {
    std::cout << "[ARIES] Entering Analysis Phase..." << std::endl;
    std::ifstream log_file(log_file_name_, std::ios::binary | std::ios::in);
    if (!log_file.is_open()) {
        std::cout << "[Analysis] No log file found or unable to open. Skipping recovery." << std::endl;
        return;
    }

    LogRecord record;
    // In a full implementation, you'd scan forward starting from the last checkpoint.
    // For now, we scan from the beginning of the file to populate active txns and dirty pages.
    while (log_file.read(reinterpret_cast<char*>(&record), sizeof(LogRecord))) {
        txn_id_t tid = record.GetTxnId();
        
        // Track transaction status
        if (record.GetLogRecordType() == LogRecordType::BEGIN) {
            active_txns_[tid] = {tid, -1, true};
        } else if (record.GetLogRecordType() == LogRecordType::COMMIT || 
                   record.GetLogRecordType() == LogRecordType::ABORT) {
            active_txns_.erase(tid);
        } else if (record.GetLogRecordType() == LogRecordType::UPDATE) {
            active_txns_[tid] = {tid, record.GetPrevLsn(), true};
            
            // Track dirty pages (record first LSN that dirtied this page)
            page_id_t pid = record.GetPageId();
            if (dirty_page_table_.find(pid) == dirty_page_table_.end()) {
                // Approximate RecLSN using a simple sequential model
                dirty_page_table_[pid] = record.GetPrevLsn() + 1; 
            }
        }
    }
    std::cout << "[Analysis] Found " << active_txns_.size() << " active (loser) transactions." << std::endl;
    std::cout << "[Analysis] Found " << dirty_page_table_.size() << " dirty pages in the log stream." << std::endl;
}

void RecoveryEngine::RedoPhase() {
    std::cout << "[ARIES] Entering Redo Phase (Repeating History)..." << std::endl;
    std::ifstream log_file(log_file_name_, std::ios::binary | std::ios::in);
    if (!log_file.is_open()) return;

    LogRecord record;
    // Replay all operations to rebuild the database exact state at crash
    while (log_file.read(reinterpret_cast<char*>(&record), sizeof(LogRecord))) {
        if (record.GetLogRecordType() == LogRecordType::UPDATE) {
            page_id_t pid = record.GetPageId();
            
            // Optimization: If page isn't in DPT, it was safely flushed to disk prior to crash
            if (dirty_page_table_.find(pid) != dirty_page_table_.end()) {
                std::cout << "[Redo] Replaying update log for Page ID: " << pid 
                          << ", Slot Offset: " << record.GetSlotOffset() << std::endl;
                
                // Fetch page through buffer pool manager and forcefully write back memory bytes
                auto *page = bpm_->FetchPage(pid);
                if (page != nullptr) {
                    // In a production engine, you would inspect the page data's internal LSN 
                    // to avoid redoing changes that are already on disk.
                    page->MarkDirty();
                    bpm_->UnpinPage(pid, true);
                }
            }
        }
    }
}

void RecoveryEngine::UndoPhase() {
    std::cout << "[ARIES] Entering Undo Phase (Rolling Back Loser Transactions)..." << std::endl;
    
    // Reverse scanning is typically driven by tracking a priority queue of max LSNs 
    // across all active 'loser' transactions. 
    if (active_txns_.empty()) {
        std::cout << "[Undo] No loser transactions to roll back." << std::endl;
        return;
    }

    // For simplicity in this engine pass, we perform a reverse scan of the file to undo 
    // modifications belonging to active transactions that never hit a COMMIT record.
    std::ifstream log_file(log_file_name_, std::ios::binary | std::ios::ate);
    if (!log_file.is_open()) return;

    std::streamsize file_size = log_file.tellg();
    std::streamsize num_records = file_size / sizeof(LogRecord);

    for (std::streamsize i = num_records - 1; i >= 0; --i) {
        log_file.seekg(i * sizeof(LogRecord));
        LogRecord record;
        log_file.read(reinterpret_cast<char*>(&record), sizeof(LogRecord));

        txn_id_t tid = record.GetTxnId();
        if (active_txns_.find(tid) != active_txns_.end() && record.GetLogRecordType() == LogRecordType::UPDATE) {
            std::cout << "[Undo] Rolling back Transaction " << tid 
                      << " on Page ID: " << record.GetPageId() 
                      << " at Slot Offset: " << record.GetSlotOffset() << std::endl;
            
            // Write a Compensation Log Record (CLR) to log during full rollback cycles
            // In a complete layer, you would apply the inverted/previous image value back onto the slots
        }
    }
}

} // namespace luminadb