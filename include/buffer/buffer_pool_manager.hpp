#pragma once

#include "storage/disk_manager.hpp"
#include "storage/page.hpp"
#include "buffer/lru_replacer.hpp"
#include <unordered_map>
#include <vector>
#include <mutex>

namespace luminadb {

class BufferPoolManager {
public:
    BufferPoolManager(size_t pool_size, DiskManager *disk_manager);
    ~BufferPoolManager();

    Page *FetchPage(page_id_t page_id);
    bool UnpinPage(page_id_t page_id, bool is_dirty);
    bool FlushPage(page_id_t page_id);
    Page *NewPage(page_id_t *page_id);
    bool DeletePage(page_id_t page_id);
    void FlushAllPages();

    size_t GetPoolSize() const { return pool_size_; }

private:
    size_t pool_size_;
    DiskManager *disk_manager_;
    
    // Internal resource pools allocated sequentially in RAM
    Page *pool_;
    std::vector<frame_id_t> frame_descriptors_; // Tracks pin counts per frame
    std::vector<bool> dirty_flags_;            // Tracks dirty state per frame
    
    std::unordered_map<page_id_t, frame_id_t> page_table_;
    LRUReplacer replacer_;
    std::list<frame_id_t> free_list_;          // Frames that have never held data
    std::mutex latch_;

    bool FindAvailableFrame(frame_id_t *frame_id);
};

} // namespace luminadb