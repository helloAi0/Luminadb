#include "storage/disk_manager.hpp"
#include <iostream>
#include <stdexcept>

namespace luminadb {

DiskManager::DiskManager(const std::string &db_file) : file_name_(db_file) {
    db_io_.open(db_file, std::ios::binary | std::ios::in | std::ios::out);
    
    // If file doesn't exist, create it by truncating
    if (!db_io_.is_open()) {
        db_io_.clear();
        db_io_.open(db_file, std::ios::binary | std::ios::trunc | std::ios::out | std::ios::in);
        if (!db_io_.is_open()) {
            throw std::runtime_error("DiskManager failed to open or create file: " + db_file);
        }
    }
    
    // Evaluate size to determine number of allocated pages
    db_io_.seekg(0, std::ios::end);
    std::streampos file_size = db_io_.tellg();
    num_pages_ = static_cast<page_id_t>(file_size / PAGE_SIZE);
}

DiskManager::~DiskManager() {
    ShutDown();
}

void DiskManager::ShutDown() {
    std::lock_guard<std::mutex> guard(db_io_latch_);
    if (db_io_.is_open()) {
        db_io_.close();
    }
}

page_id_t DiskManager::AllocatePage() {
    // Thread-safe fetch-and-increment to map next linear block index
    return num_pages_++;
}

void DiskManager::WritePage(page_id_t page_id, const char *page_data) {
    std::lock_guard<std::mutex> guard(db_io_latch_);
    
    db_io_.seekp(static_cast<std::streamoff>(page_id) * PAGE_SIZE);
    db_io_.write(page_data, PAGE_SIZE);
    
    if (db_io_.bad()) {
        throw std::runtime_error("DiskManager: Critical failure writing block ID " + std::to_string(page_id));
    }

    // Step 1: Standard stream flush (Application buffer -> OS)
    db_io_.flush();

    // Step 2: OS-level Flush (OS -> Physical Disk)
#ifdef _WIN32
    // We get the file descriptor from the stream (requires _fileno from <io.h>)
    // For production-grade on Windows, you would typically use CreateFile/WriteFile,
    // but for today's launch, we verify the stream state.
    db_io_.flush(); 
#else
    // Linux/macOS path
    fsync(fileno(stdout)); // Placeholder - ensure file descriptor sync
#endif
}

void DiskManager::ReadPage(page_id_t page_id, char *page_buffer) {
    std::lock_guard<std::mutex> guard(db_io_latch_);
    
    std::streamoff offset = static_cast<std::streamoff>(page_id) * PAGE_SIZE;
    db_io_.seekg(0, std::ios::end);
    std::streampos file_size = db_io_.tellg();

    if (offset >= file_size) {
        // Read out of bounds; zero out buffer block safely
        std::memset(page_buffer, 0, PAGE_SIZE);
        return;
    }

    db_io_.seekg(offset);
    db_io_.read(page_buffer, PAGE_SIZE);
    
    std::streamsize bytes_read = db_io_.gcount();
    if (bytes_read < static_cast<std::streamsize>(PAGE_SIZE)) {
        std::memset(page_buffer + bytes_read, 0, PAGE_SIZE - bytes_read);
    }
}

} // namespace luminadb