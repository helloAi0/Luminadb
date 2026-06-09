#pragma once

#include "storage/page.hpp"
#include <string>
#include <fstream>
#include <atomic>
#include <mutex>

namespace luminadb {

class DiskManager {
public:
    explicit DiskManager(const std::string &db_file);
    ~DiskManager();

    void WritePage(page_id_t page_id, const char *page_data);
    void ReadPage(page_id_t page_id, char *page_buffer);
    
    page_id_t AllocatePage();
    void ShutDown();

private:
    std::fstream db_io_;
    std::string file_name_;
    std::atomic<page_id_t> num_pages_{0};
    std::mutex db_io_latch_;
};

} // namespace luminadb