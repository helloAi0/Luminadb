#ifndef LUMINADB_PAGE_HPP
#define LUMINADB_PAGE_HPP

#include "common/config.h"
#include <cstring>

namespace luminadb {

class Page {
public:
    Page() { ResetMemory(); }
    ~Page() = default;

    char *GetData() { return data_; }
    page_id_t GetPageId() const { return page_id_; }
    void SetPageId(page_id_t page_id) { page_id_ = page_id; }

    // Recovery Engine requirements
    void MarkDirty() { is_dirty_ = true; }
    void SetClean() { is_dirty_ = false; }
    bool IsDirty() const { return is_dirty_; }

    // Storage test and ARIES logic requirements
    lsn_t GetLsn() const { return lsn_; }
    void SetLsn(lsn_t lsn) { lsn_ = lsn; }

    void ResetMemory() {
        std::memset(data_, 0, PAGE_SIZE);
        page_id_ = INVALID_PAGE_ID;
        is_dirty_ = false;
        pin_count_ = 0;
        lsn_ = 0;
    }

private:
    char data_[PAGE_SIZE];
    page_id_t page_id_{INVALID_PAGE_ID};
    bool is_dirty_{false};
    int pin_count_{0};
    lsn_t lsn_{0};
};

} // namespace luminadb

#endif // LUMINADB_PAGE_HPP