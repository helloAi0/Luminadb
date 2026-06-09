#ifndef LUMINADB_LOG_MANAGER_H
#define LUMINADB_LOG_MANAGER_H

#include "recovery/log_record.h"
#include <string>
#include <fstream>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>

namespace luminadb {

class LogManager {
public:
    explicit LogManager(const std::string &log_file_name);
    ~LogManager();

    void StartFlushThread();
    void StopFlushThread();

    lsn_t AppendLogRecord(LogRecord &log_record);
    void Flush(lsn_t lsn);

private:
    void ExecuteFlushLoop();

    std::atomic<lsn_t> next_lsn_{0};
    std::atomic<lsn_t> persistent_lsn_{-1};

    static constexpr size_t LOG_BUFFER_SIZE = 4096;
    char *log_buffer_;
    char *flush_buffer_;
    size_t log_buffer_offset_{0};
    size_t flush_buffer_offset_{0};

    std::mutex latch_;
    std::condition_variable cv_;
    std::thread flush_thread_;
    std::atomic<bool> enable_flushing_{false};

    std::string log_file_name_;
    std::ofstream log_file_;
};

} // namespace luminadb

#endif // LUMINADB_LOG_MANAGER_H