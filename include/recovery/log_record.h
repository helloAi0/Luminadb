#ifndef LUMINADB_LOG_RECORD_H
#define LUMINADB_LOG_RECORD_H

#include "common/config.h"

namespace luminadb {

enum class LogRecordType { BEGIN, COMMIT, ABORT, UPDATE };

class LogRecord {
public:
    LogRecord() = default;
    
    LogRecord(txn_id_t txn_id, lsn_t prev_lsn, LogRecordType type)
        : txn_id_(txn_id), prev_lsn_(prev_lsn), type_(type) {}

    LogRecord(txn_id_t txn_id, lsn_t prev_lsn, LogRecordType type, page_id_t page_id, int slot_offset)
        : txn_id_(txn_id), prev_lsn_(prev_lsn), type_(type), page_id_(page_id), slot_offset_(slot_offset) {}

    txn_id_t GetTxnId() const { return txn_id_; }
    lsn_t GetPrevLsn() const { return prev_lsn_; }
    LogRecordType GetLogRecordType() const { return type_; }
    page_id_t GetPageId() const { return page_id_; }
    int GetSlotOffset() const { return slot_offset_; }

private:
    txn_id_t txn_id_{-1};
    lsn_t prev_lsn_{-1};
    LogRecordType type_{LogRecordType::BEGIN};
    page_id_t page_id_{INVALID_PAGE_ID};
    int slot_offset_{-1};
};

} // namespace luminadb

#endif // LUMINADB_LOG_RECORD_H