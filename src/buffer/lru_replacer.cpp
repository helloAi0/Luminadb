#include "buffer/lru_replacer.hpp"

namespace luminadb {

void LRUReplacer::Unpin(frame_id_t frame_id) {
    std::lock_guard<std::mutex> lock(latch_);
    
    // If already tracked as an eviction candidate, do nothing
    if (lru_map_.find(frame_id) != lru_map_.end()) {
        return;
    }
    
    // Add to the back of the LRU tracking queue (most recently unpinned)
    lru_list_.push_back(frame_id);
    lru_map_[frame_id] = std::prev(lru_list_.end());
}

void LRUReplacer::Pin(frame_id_t frame_id) {
    std::lock_guard<std::mutex> lock(latch_);
    
    auto iter = lru_map_.find(frame_id);
    if (iter != lru_map_.end()) {
        // Remove from eviction pool because someone is actively using it
        lru_list_.erase(iter->second);
        lru_map_.erase(iter);
    }
}

bool LRUReplacer::Evict(frame_id_t *frame_id) {
    std::lock_guard<std::mutex> lock(latch_);
    
    if (lru_list_.empty()) {
        return false;
    }
    
    // Target the front of the list (least recently unpinned)
    *frame_id = lru_list_.front();
    lru_map_.erase(*frame_id);
    lru_list_.pop_front();
    return true;
}

size_t LRUReplacer::Size() const {
    std::lock_guard<std::mutex> lock(latch_);
    return lru_list_.size();
}

} // namespace luminadb