#pragma once

#include <list>
#include <unordered_map>
#include <mutex>
#include <cstdint>

namespace luminadb {

using frame_id_t = int32_t;

/**
 * LRUReplacer tracks unpinned pages to determine which frame to evict
 * when a new page frame allocation is requested.
 */
class LRUReplacer {
public:
    LRUReplacer() = default;
    ~LRUReplacer() = default;

    // Pin a frame, removing it from potential eviction candidates
    void Pin(frame_id_t frame_id);

    // Unpin a frame, making it eligible for eviction if pin count reaches 0
    void Unpin(frame_id_t frame_id);

    // Select the least recently used frame to evict
    bool Evict(frame_id_t *frame_id);

    size_t Size() const;

private:
    mutable std::mutex latch_;
    std::list<frame_id_t> lru_list_;
    std::unordered_map<frame_id_t, std::list<frame_id_t>::iterator> lru_map_;
};

} // namespace luminadb