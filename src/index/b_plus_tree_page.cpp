#include "index/b_plus_tree_page.hpp"
#include <algorithm>
#include <cstring>

namespace luminadb {

// -- Base Class Layout Getters / Setters --
BPlusTreePageType BPlusTreePage::GetPageType() const { 
    BPlusTreePageType type;
    std::memcpy(&type, data_, sizeof(BPlusTreePageType));
    return type;
}
void BPlusTreePage::SetPageType(BPlusTreePageType type) { *reinterpret_cast<BPlusTreePageType *>(data_) = type; }

uint32_t BPlusTreePage::GetSize() const { 
    uint32_t size;
    std::memcpy(&size, data_ + sizeof(BPlusTreePageType), sizeof(uint32_t));
    return size;
}
void BPlusTreePage::SetSize(uint32_t size) { *reinterpret_cast<uint32_t *>(data_ + sizeof(BPlusTreePageType)) = size; }

uint32_t BPlusTreePage::GetMaxSize() const { 
    uint32_t max_size;
    std::memcpy(&max_size, data_ + sizeof(BPlusTreePageType) + sizeof(uint32_t), sizeof(uint32_t));
    return max_size;
}
void BPlusTreePage::SetMaxSize(uint32_t max_size) { *reinterpret_cast<uint32_t *>(data_ + sizeof(BPlusTreePageType) + sizeof(uint32_t)) = max_size; }

page_id_t BPlusTreePage::GetParentPageId() const { 
    page_id_t parent_id;
    std::memcpy(&parent_id, data_ + sizeof(BPlusTreePageType) + (sizeof(uint32_t) * 2), sizeof(page_id_t));
    return parent_id;
}
void BPlusTreePage::SetParentPageId(page_id_t parent_id) { *reinterpret_cast<page_id_t *>(data_ + sizeof(BPlusTreePageType) + (sizeof(uint32_t) * 2)) = parent_id; }

page_id_t BPlusTreePage::GetPageId() const { 
    page_id_t page_id;
    std::memcpy(&page_id, data_ + sizeof(BPlusTreePageType) + (sizeof(uint32_t) * 2) + sizeof(page_id_t), sizeof(page_id_t));
    return page_id;
}
void BPlusTreePage::SetPageId(page_id_t page_id) { *reinterpret_cast<page_id_t *>(data_ + sizeof(BPlusTreePageType) + (sizeof(uint32_t) * 2) + sizeof(page_id_t)) = page_id; }

// -- Internal Page Symmetrical Logic --
void BPlusTreeInternalPage::Init(page_id_t page_id, page_id_t parent_id, uint32_t max_size) {
    SetPageType(BPlusTreePageType::INTERNAL);
    SetSize(0);
    SetMaxSize(max_size);
    SetParentPageId(parent_id);
    SetPageId(page_id);
}

int64_t BPlusTreeInternalPage::GetKeyAt(uint32_t index) const {
    int64_t key;
    std::memcpy(&key, data_ + INDEX_HEADER_SIZE + (index * sizeof(int64_t)), sizeof(int64_t));
    return key;
}
void BPlusTreeInternalPage::SetKeyAt(uint32_t index, int64_t key) {
    std::memcpy(data_ + INDEX_HEADER_SIZE + (index * sizeof(int64_t)), &key, sizeof(int64_t));
}

page_id_t BPlusTreeInternalPage::GetValueAt(uint32_t index) const {
    size_t val_offset = INDEX_HEADER_SIZE + (GetMaxSize() * sizeof(int64_t)) + (index * sizeof(page_id_t));
    page_id_t val;
    std::memcpy(&val, data_ + val_offset, sizeof(page_id_t));
    return val;
}
void BPlusTreeInternalPage::SetValueAt(uint32_t index, page_id_t value) {
    size_t val_offset = INDEX_HEADER_SIZE + (GetMaxSize() * sizeof(int64_t)) + (index * sizeof(page_id_t));
    std::memcpy(data_ + val_offset, &value, sizeof(page_id_t));
}

page_id_t BPlusTreeInternalPage::Lookup(int64_t key) const {
    uint32_t size = GetSize();
    for (uint32_t i = 1; i < size; ++i) {
        if (key < GetKeyAt(i)) {
            return GetValueAt(i - 1);
        }
    }
    return GetValueAt(size - 1);
}

void BPlusTreeInternalPage::PopulateNode(page_id_t val0, int64_t key1, page_id_t val1) {
    SetValueAt(0, val0);
    SetKeyAt(1, key1);
    SetValueAt(1, val1);
    SetSize(2);
}

void BPlusTreeInternalPage::InsertNodeAfter(page_id_t old_value, int64_t new_key, page_id_t new_value) {
    uint32_t size = GetSize();
    uint32_t target_idx = 0;
    
    for (uint32_t i = 0; i < size; ++i) {
        if (GetValueAt(i) == old_value) {
            target_idx = i + 1;
            break;
        }
    }
    
    for (uint32_t i = size; i > target_idx; --i) {
        SetKeyAt(i, GetKeyAt(i - 1));
        SetValueAt(i, GetValueAt(i - 1));
    }
    
    SetKeyAt(target_idx, new_key);
    SetValueAt(target_idx, new_value);
    SetSize(size + 1);
}

// UPDATE: Preserves precise index separation and clear cutoff sizing assignments
void BPlusTreeInternalPage::Split(BPlusTreeInternalPage *recipient, int64_t *split_key) {
    uint32_t size = GetSize();
    uint32_t mid_idx = size / 2; 

    *split_key = GetKeyAt(mid_idx);
    
    // The child pointer associated with the split key becomes the 
    // leftmost child pointer (index 0) of the new right sibling
    recipient->SetValueAt(0, GetValueAt(mid_idx));

    uint32_t rec_idx = 1;
    for (uint32_t i = mid_idx + 1; i < size; ++i) {
        recipient->SetKeyAt(rec_idx, GetKeyAt(i));
        recipient->SetValueAt(rec_idx, GetValueAt(i));
        rec_idx++;
    }

    recipient->SetSize(rec_idx);
    SetSize(mid_idx); 
}

// -- Leaf Page Symmetrical Logic --
void BPlusTreeLeafPage::Init(page_id_t page_id, page_id_t parent_id, uint32_t max_size) {
    SetPageType(BPlusTreePageType::LEAF);
    SetSize(0);
    SetMaxSize(max_size);
    SetParentPageId(parent_id);
    SetPageId(page_id);
    SetNextPageId(INVALID_PAGE_ID);
}

page_id_t BPlusTreeLeafPage::GetNextPageId() const {
    size_t next_pid_offset = INDEX_HEADER_SIZE + (GetMaxSize() * sizeof(int64_t)) + (GetMaxSize() * sizeof(RID));
    page_id_t next_id;
    std::memcpy(&next_id, data_ + next_pid_offset, sizeof(page_id_t));
    return next_id;
}
void BPlusTreeLeafPage::SetNextPageId(page_id_t next_id) {
    size_t next_pid_offset = INDEX_HEADER_SIZE + (GetMaxSize() * sizeof(int64_t)) + (GetMaxSize() * sizeof(RID));
    std::memcpy(data_ + next_pid_offset, &next_id, sizeof(page_id_t));
}

int64_t BPlusTreeLeafPage::GetKeyAt(uint32_t index) const {
    size_t offset = INDEX_HEADER_SIZE + (index * sizeof(int64_t));
    int64_t key;
    std::memcpy(&key, data_ + offset, sizeof(int64_t));
    return key;
}
void BPlusTreeLeafPage::SetKeyAt(uint32_t index, int64_t key) {
    size_t offset = INDEX_HEADER_SIZE + (index * sizeof(int64_t));
    std::memcpy(data_ + offset, &key, sizeof(int64_t));
}
RID BPlusTreeLeafPage::GetValueAt(uint32_t index) const {
    size_t offset = INDEX_HEADER_SIZE + (GetMaxSize() * sizeof(int64_t)) + (index * sizeof(RID));
    RID val;
    std::memcpy(&val, data_ + offset, sizeof(RID));
    return val;
}
void BPlusTreeLeafPage::SetValueAt(uint32_t index, const RID &value) {
    size_t offset = INDEX_HEADER_SIZE + (GetMaxSize() * sizeof(int64_t)) + (index * sizeof(RID));
    std::memcpy(data_ + offset, &value, sizeof(RID));
}

int BPlusTreeLeafPage::KeyIndex(int64_t key) const {
    uint32_t size = GetSize();
    for (uint32_t i = 0; i < size; ++i) {
        if (GetKeyAt(i) >= key) return i;
    }
    return size;
}

bool BPlusTreeLeafPage::Lookup(int64_t key, RID *result) const {
    uint32_t size = GetSize();
    int idx = KeyIndex(key);
    if (idx < static_cast<int>(size) && GetKeyAt(idx) == key) {
        *result = GetValueAt(idx);
        return true;
    }
    return false;
}

uint32_t BPlusTreeLeafPage::Insert(int64_t key, const RID &value) {
    uint32_t size = GetSize();
    uint32_t idx = KeyIndex(key);

    if (idx < size && GetKeyAt(idx) == key) {
        return size; 
    }

    for (uint32_t i = size; i > idx; --i) {
        SetKeyAt(i, GetKeyAt(i - 1));
        SetValueAt(i, GetValueAt(i - 1));
    }
    SetKeyAt(idx, key);
    SetValueAt(idx, value);
    SetSize(size + 1);
    return size + 1;
}

void BPlusTreeLeafPage::Split(BPlusTreeLeafPage *recipient) {
    uint32_t move_count = GetSize() / 2;
    uint32_t start_idx = GetSize() - move_count;

    for (uint32_t i = start_idx, rec_idx = 0; i < GetSize(); ++i, ++rec_idx) {
        recipient->SetKeyAt(rec_idx, GetKeyAt(i));
        recipient->SetValueAt(rec_idx, GetValueAt(i));
    }
    recipient->SetNextPageId(GetNextPageId());
    SetNextPageId(recipient->GetPageId());

    recipient->SetSize(move_count);
    SetSize(start_idx);
}

} // namespace luminadb