#include "buffer/buffer_pool_manager.hpp"

namespace luminadb {

BufferPoolManager::BufferPoolManager(size_t pool_size, DiskManager *disk_manager)
    : pool_size_(pool_size), disk_manager_(disk_manager) {
    
    pool_ = new Page[pool_size_];
    frame_descriptors_.assign(pool_size_, 0);
    dirty_flags_.assign(pool_size_, false);

    // Initially, all frames are completely empty and reside on the free list
    for (size_t i = 0; i < pool_size_; ++i) {
        free_list_.push_back(static_cast<frame_id_t>(i));
    }
}

BufferPoolManager::~BufferPoolManager() {
    FlushAllPages();
    delete[] pool_;
}

bool BufferPoolManager::FindAvailableFrame(frame_id_t *frame_id) {
    // 1. Prioritize completely unallocated frames
    if (!free_list_.empty()) {
        *frame_id = free_list_.front();
        free_list_.pop_front();
        return true;
    }
    // 2. Fall back to evicting an unpinned page using the LRU replacer
    return replacer_.Evict(frame_id);
}

Page *BufferPoolManager::FetchPage(page_id_t page_id) {
    std::lock_guard<std::mutex> lock(latch_);

    // Cache hit: page is already in memory
    auto iter = page_table_.find(page_id);
    if (iter != page_table_.end()) {
        frame_id_t frame_id = iter->second;
        frame_descriptors_[frame_id]++;
        replacer_.Pin(frame_id);
        return &pool_[frame_id];
    }

    // Cache miss: select a victim frame for replacement
    frame_id_t frame_id = -1;
    if (!FindAvailableFrame(&frame_id)) {
        return nullptr; // Out of memory frames: all pages are pinned!
    }

    // If the victim frame contains an existing dirty page, write it back to disk
    if (frame_descriptors_[frame_id] > 0) {
        return nullptr; // Double-check safety guard
    }
    
    page_id_t old_page_id = pool_[frame_id].GetPageId();
    if (old_page_id != INVALID_PAGE_ID) {
        if (dirty_flags_[frame_id]) {
            disk_manager_->WritePage(old_page_id, pool_[frame_id].GetData());
            dirty_flags_[frame_id] = false;
        }
        page_table_.erase(old_page_id);
    }

    // Load target page from disk into the vacated frame
    pool_[frame_id].ResetMemory();
    disk_manager_->ReadPage(page_id, pool_[frame_id].GetData());
    pool_[frame_id].SetPageId(page_id);
    
    page_table_[page_id] = frame_id;
    frame_descriptors_[frame_id] = 1;
    replacer_.Pin(frame_id);

    return &pool_[frame_id];
}

bool BufferPoolManager::UnpinPage(page_id_t page_id, bool is_dirty) {
    std::lock_guard<std::mutex> lock(latch_);
    auto iter = page_table_.find(page_id);
    if (iter == page_table_.end()) {
        return false;
    }

    frame_id_t frame_id = iter->second;
    if (frame_descriptors_[frame_id] <= 0) {
        return false; // Error protection: page is already completely unpinned
    }

    if (is_dirty) {
        dirty_flags_[frame_id] = true;
    }

    frame_descriptors_[frame_id]--;
    if (frame_descriptors_[frame_id] == 0) {
        replacer_.Unpin(frame_id);
    }
    return true;
}

Page *BufferPoolManager::NewPage(page_id_t *page_id) {
    std::lock_guard<std::mutex> lock(latch_);

    frame_id_t frame_id = -1;
    if (!FindAvailableFrame(&frame_id)) {
        return nullptr;
    }

    // Allocate a new ID via the DiskManager
    *page_id = disk_manager_->AllocatePage();

    // Evict old page if the frame was occupied
    page_id_t old_page_id = pool_[frame_id].GetPageId();
    if (old_page_id != INVALID_PAGE_ID) {
        if (dirty_flags_[frame_id]) {
            disk_manager_->WritePage(old_page_id, pool_[frame_id].GetData());
            dirty_flags_[frame_id] = false;
        }
        page_table_.erase(old_page_id);
    }

    // Initialize fresh page space in the frame
    pool_[frame_id].ResetMemory();
    pool_[frame_id].SetPageId(*page_id);

    page_table_[*page_id] = frame_id;
    frame_descriptors_[frame_id] = 1;
    replacer_.Pin(frame_id);

    return &pool_[frame_id];
}

bool BufferPoolManager::FlushPage(page_id_t page_id) {
    std::lock_guard<std::mutex> lock(latch_);
    auto iter = page_table_.find(page_id);
    if (iter == page_table_.end()) {
        return false;
    }

    frame_id_t frame_id = iter->second;
    disk_manager_->WritePage(page_id, pool_[frame_id].GetData());
    dirty_flags_[frame_id] = false;
    return true;
}

void BufferPoolManager::FlushAllPages() {
    std::lock_guard<std::mutex> lock(latch_);
    for (auto const& [page_id, frame_id] : page_table_) {
        if (dirty_flags_[frame_id]) {
            disk_manager_->WritePage(page_id, pool_[frame_id].GetData());
            dirty_flags_[frame_id] = false;
        }
    }
}

bool BufferPoolManager::DeletePage(page_id_t page_id) {
    std::lock_guard<std::mutex> lock(latch_);
    auto iter = page_table_.find(page_id);
    if (iter == page_table_.end()) {
        return true; // Already missing from memory
    }

    frame_id_t frame_id = iter->second;
    if (frame_descriptors_[frame_id] > 0) {
        return false; // Active pin prevent safe cleanups
    }

    page_table_.erase(page_id);
    replacer_.Pin(frame_id);
    pool_[frame_id].ResetMemory();
    dirty_flags_[frame_id] = false;
    frame_descriptors_[frame_id] = 0;
    free_list_.push_back(frame_id);
    return true;
}

} // namespace luminadb