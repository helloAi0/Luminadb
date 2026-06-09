#pragma once
#include "storage/slotted_page.hpp"

namespace luminadb {

void SlottedPage::InitWindow() {
    SetSlotCount(0);
    SetFreeSpacePointer(PAGE_SIZE);
}

uint32_t SlottedPage::GetSlotCount() const {
    uint32_t count;
    std::memcpy(&count, data_ + sizeof(page_id_t) + sizeof(lsn_t), sizeof(uint32_t));
    return count;
}

void SlottedPage::SetSlotCount(uint32_t count) {
    std::memcpy(data_ + sizeof(page_id_t) + sizeof(lsn_t), &count, sizeof(uint32_t));
}

uint32_t SlottedPage::GetFreeSpacePointer() const {
    uint32_t ptr;
    std::memcpy(&ptr, data_ + sizeof(page_id_t) + sizeof(lsn_t) + sizeof(uint32_t), sizeof(uint32_t));
    return ptr;
}

void SlottedPage::SetFreeSpacePointer(uint32_t ptr) {
    std::memcpy(data_ + sizeof(page_id_t) + sizeof(lsn_t) + sizeof(uint32_t), &ptr, sizeof(uint32_t));
}

uint32_t SlottedPage::GetFreeSpaceRemaining() const {
    uint32_t slot_count = GetSlotCount();
    uint32_t space_occupied_by_slots = HEADER_SIZE + (slot_count * SLOT_SIZE);
    uint32_t current_free_ptr = GetFreeSpacePointer();
    
    if (current_free_ptr < space_occupied_by_slots) {
        return 0;
    }
    return current_free_ptr - space_occupied_by_slots;
}

std::optional<slot_id_t> SlottedPage::InsertRecord(const std::vector<uint8_t> &record) {
    uint32_t needed_space = SLOT_SIZE + record.size();
    if (GetFreeSpaceRemaining() < needed_space) {
        return std::nullopt; // Page Full
    }

    uint32_t slot_count = GetSlotCount();
    uint32_t new_free_ptr = GetFreeSpacePointer() - record.size();
    
    // Copy payload data to the end of free space
    std::memcpy(data_ + new_free_ptr, record.data(), record.size());

    // Setup new slot metadata descriptor
    Slot new_slot{static_cast<uint16_t>(new_free_ptr), static_cast<uint16_t>(record.size())};
    uint32_t slot_offset = HEADER_SIZE + (slot_count * SLOT_SIZE);
    std::memcpy(data_ + slot_offset, &new_slot, SLOT_SIZE);

    SetFreeSpacePointer(new_free_ptr);
    SetSlotCount(slot_count + 1);

    return static_cast<slot_id_t>(slot_count);
}

std::optional<std::vector<uint8_t>> SlottedPage::GetRecord(slot_id_t slot_id) const {
    if (slot_id >= GetSlotCount()) {
        return std::nullopt;
    }

    Slot slot;
    uint32_t slot_offset = HEADER_SIZE + (slot_id * SLOT_SIZE);
    std::memcpy(&slot, data_ + slot_offset, SLOT_SIZE);

    // Guard against deleted records (sentinel value: length = 0)
    if (slot.length == 0) {
        return std::nullopt;
    }

    std::vector<uint8_t> record(slot.length);
    std::memcpy(record.data(), data_ + slot.offset, slot.length);
    return record;
}

bool SlottedPage::DeleteRecord(slot_id_t slot_id) {
    if (slot_id >= GetSlotCount()) {
        return false;
    }

    uint32_t slot_offset = HEADER_SIZE + (slot_id * SLOT_SIZE);
    Slot slot;
    std::memcpy(&slot, data_ + slot_offset, SLOT_SIZE);

    if (slot.length == 0) {
         return false; // Already deleted
    }

    // Soft delete execution: zero out slot metadata
    slot.length = 0;
    slot.offset = 0;
    std::memcpy(data_ + slot_offset, &slot, SLOT_SIZE);
    return true;
}

bool SlottedPage::UpdateRecord(slot_id_t slot_id, const std::vector<uint8_t> &new_record) {
    if (slot_id >= GetSlotCount()) {
        return false;
    }

    uint32_t slot_offset = HEADER_SIZE + (slot_id * SLOT_SIZE);
    Slot slot;
    std::memcpy(&slot, data_ + slot_offset, SLOT_SIZE);

    if (slot.length == 0) {
        return false; // Cannot update a deleted record
    }

    // In-place optimization if size matches exactly
    if (slot.length == new_record.size()) {
        std::memcpy(data_ + slot.offset, new_record.data(), new_record.size());
        return true;
    }

    // Size mismatch scenario: requires packing fresh entry if space allows
    if (GetFreeSpaceRemaining() < new_record.size()) {
        return false; // Page out of space for updates
    }

    uint32_t new_free_ptr = GetFreeSpacePointer() - new_record.size();
    std::memcpy(data_ + new_free_ptr, new_record.data(), new_record.size());

    slot.offset = static_cast<uint16_t>(new_free_ptr);
    slot.length = static_cast<uint16_t>(new_record.size());
    std::memcpy(data_ + slot_offset, &slot, SLOT_SIZE);

    SetFreeSpacePointer(new_free_ptr);
    return true;
}

} // namespace luminadb