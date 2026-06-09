#pragma once

#include "storage/page.hpp"
#include <vector>
#include <optional>

namespace luminadb {

class SlottedPage {
private:
    struct Slot {
        uint16_t offset;
        uint16_t length;
    };

    static constexpr size_t HEADER_SIZE = sizeof(page_id_t) + sizeof(lsn_t) + sizeof(uint32_t) + sizeof(uint32_t);
    static constexpr size_t SLOT_SIZE = sizeof(Slot);

    char *data_;

public:
    explicit SlottedPage(Page *page) : data_(page->GetData()) {}

    void InitWindow();
    
    uint32_t GetSlotCount() const;
    void SetSlotCount(uint32_t count);
    
    uint32_t GetFreeSpacePointer() const;
    void SetFreeSpacePointer(uint32_t ptr);

    std::optional<slot_id_t> InsertRecord(const std::vector<uint8_t> &record);
    std::optional<std::vector<uint8_t>> GetRecord(slot_id_t slot_id) const;
    bool UpdateRecord(slot_id_t slot_id, const std::vector<uint8_t> &new_record);
    bool DeleteRecord(slot_id_t slot_id);

    uint32_t GetFreeSpaceRemaining() const;
};

} // namespace luminadb