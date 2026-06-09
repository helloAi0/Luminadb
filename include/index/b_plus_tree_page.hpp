#pragma once

#include "storage/page.hpp"
#include <cstdint>

namespace luminadb {

enum class BPlusTreePageType { LEAF, INTERNAL };

struct RID {
    page_id_t page_id{INVALID_PAGE_ID};
    slot_id_t slot_id{0};

    bool operator==(const RID &other) const {
        return page_id == other.page_id && slot_id == other.slot_id;
    }
};

class BPlusTreePage {
public:
    explicit BPlusTreePage(Page *page) : data_(page->GetData()) {}
    virtual ~BPlusTreePage() = default;

    BPlusTreePageType GetPageType() const;
    void SetPageType(BPlusTreePageType type);

    uint32_t GetSize() const;
    void SetSize(uint32_t size);

    uint32_t GetMaxSize() const;
    void SetMaxSize(uint32_t max_size);

    page_id_t GetParentPageId() const;
    void SetParentPageId(page_id_t parent_page_id);

    page_id_t GetPageId() const;
    void SetPageId(page_id_t page_id);

    static constexpr size_t INDEX_HEADER_SIZE = sizeof(BPlusTreePageType) + (sizeof(uint32_t) * 2) + (sizeof(page_id_t) * 2);

protected:
    char *data_;
};

class BPlusTreeInternalPage : public BPlusTreePage {
public:
    explicit BPlusTreeInternalPage(Page *page) : BPlusTreePage(page) {}

    void Init(page_id_t page_id, page_id_t parent_id = INVALID_PAGE_ID, uint32_t max_size = 3);

    int64_t GetKeyAt(uint32_t index) const;
    void SetKeyAt(uint32_t index, int64_t key);

    page_id_t GetValueAt(uint32_t index) const;
    void SetValueAt(uint32_t index, page_id_t value);

    page_id_t Lookup(int64_t key) const;
    void PopulateNode(page_id_t val0, int64_t key1, page_id_t val1);
    void InsertNodeAfter(page_id_t old_value, int64_t new_key, page_id_t new_value);
    void Split(BPlusTreeInternalPage *recipient, int64_t *split_key);
};

class BPlusTreeLeafPage : public BPlusTreePage {
public:
    explicit BPlusTreeLeafPage(Page *page) : BPlusTreePage(page) {}

    void Init(page_id_t page_id, page_id_t parent_id = INVALID_PAGE_ID, uint32_t max_size = 3);

    page_id_t GetNextPageId() const;
    void SetNextPageId(page_id_t next_page_id);

    int64_t GetKeyAt(uint32_t index) const;
    void SetKeyAt(uint32_t index, int64_t key);

    RID GetValueAt(uint32_t index) const;
    void SetValueAt(uint32_t index, const RID &value);

    int KeyIndex(int64_t key) const;
    bool Lookup(int64_t key, RID *result) const;
    uint32_t Insert(int64_t key, const RID &value);
    void Split(BPlusTreeLeafPage *recipient);
};

} // namespace luminadb