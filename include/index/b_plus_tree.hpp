#pragma once

#include "buffer/buffer_pool_manager.hpp"
#include "index/b_plus_tree_page.hpp"
#include <optional>

namespace luminadb {

class BPlusTree {
public:
    explicit BPlusTree(page_id_t root_page_id, BufferPoolManager *bpm);

    void CreateNewTree(Page *root_frame, int64_t key, const RID &value);

    bool Find(int64_t key, RID *result);
    bool Insert(int64_t key, const RID &value);
    page_id_t GetRootPageId() const { return root_page_id_; }

private:
    Page *FindLeafPage(int64_t key);
    void InsertIntoLeaf(BPlusTreeLeafPage *leaf, int64_t key, const RID &value);
    void InsertIntoParent(BPlusTreePage *old_node, int64_t key, BPlusTreePage *new_node);
    void CreateNewTree(int64_t key, const RID &value);

    page_id_t root_page_id_;
    BufferPoolManager *bpm_;
};

} // namespace luminadb