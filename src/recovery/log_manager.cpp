#include "recovery/log_manager.h"
#include <iostream>
#include <cstring>
#include <chrono>

namespace luminadb {

LogManager::LogManager(const std::string &log_file_name) 
    : log_file_name_(log_file_name) {
    log_buffer_ = new char[LOG_BUFFER_SIZE];
    flush_buffer_ = new char[LOG_BUFFER_SIZE];
    
    log_file_.open(log_file_name_, std::ios::binary | std::ios::out | std::ios::app);
    if (!log_file_.is_open()) {
        std::cerr << "[LogManager] Failed to open log file: " << log_file_name_ << std::endl;
    }
}

LogManager::~LogManager() {
    StopFlushThread();
    if (log_file_.is_open()) {
        log_file_.close();
    }
    delete[] log_buffer_;
    delete[] flush_buffer_;
}

void LogManager::StartFlushThread() {
    enable_flushing_ = true;
    flush_thread_ = std::thread(&LogManager::ExecuteFlushLoop, this);
}

void LogManager::StopFlushThread() {
    if (enable_flushing_) {
        enable_flushing_ = false;
        cv_.notify_all();
        if (flush_thread_.joinable()) {
            flush_thread_.join();
        }
    }
}

lsn_t LogManager::AppendLogRecord(LogRecord &log_record) {
    std::unique_lock<std::mutex> lock(latch_);
    
    lsn_t current_lsn = next_lsn_++;
    
    if (log_buffer_offset_ + sizeof(LogRecord) > LOG_BUFFER_SIZE) {
        flush_buffer_offset_ = log_buffer_offset_;
        std::swap(log_buffer_, flush_buffer_);
        log_buffer_offset_ = 0;
        cv_.notify_one();
    }
    
    std::memcpy(log_buffer_ + log_buffer_offset_, &log_record, sizeof(LogRecord));
    log_buffer_offset_ += sizeof(LogRecord);
    
    return current_lsn;
}

void LogManager::Flush(lsn_t lsn) {
    std::unique_lock<std::mutex> lock(latch_);
    cv_.notify_one();
}

void LogManager::ExecuteFlushLoop() {
    while (enable_flushing_) {
        std::unique_lock<std::mutex> lock(latch_);
        
        cv_.wait_for(lock, std::chrono::milliseconds(10), [this]() {
            return log_buffer_offset_ > 0 || !enable_flushing_;
        });
        
        if (log_buffer_offset_ > 0 && flush_buffer_offset_ == 0) {
            flush_buffer_offset_ = log_buffer_offset_;
            std::swap(log_buffer_, flush_buffer_);
            log_buffer_offset_ = 0;
        }
        
        if (flush_buffer_offset_ > 0) {
            if (log_file_.is_open()) {
                log_file_.write(flush_buffer_, flush_buffer_offset_);
                log_file_.flush();
            }
            flush_buffer_offset_ = 0;
            persistent_lsn_ = next_lsn_ - 1;
            cv_.notify_all();
        }
    }
}

} // namespace luminadb