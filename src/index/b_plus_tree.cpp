#include "index/b_plus_tree.hpp"

namespace luminadb {

BPlusTree::BPlusTree(page_id_t root_page_id, BufferPoolManager *bpm)
    : root_page_id_(root_page_id), bpm_(bpm) {}

Page *BPlusTree::FindLeafPage(int64_t key) {
    Page *curr_page = bpm_->FetchPage(root_page_id_);
    BPlusTreePage tree_page(curr_page);

    while (tree_page.GetPageType() == BPlusTreePageType::INTERNAL) {
        BPlusTreeInternalPage internal_page(curr_page);
        page_id_t next_pid = internal_page.Lookup(key);
        
        bpm_->UnpinPage(tree_page.GetPageId(), false);
        curr_page = bpm_->FetchPage(next_pid);
        tree_page = BPlusTreePage(curr_page);
    }
    return curr_page;
}

bool BPlusTree::Find(int64_t key, RID *result) {
    if (root_page_id_ == INVALID_PAGE_ID) return false;

    Page *leaf_frame = FindLeafPage(key);
    BPlusTreeLeafPage leaf(leaf_frame);
    bool status = leaf.Lookup(key, result);

    bpm_->UnpinPage(leaf.GetPageId(), false);
    return status;
}

void BPlusTree::CreateNewTree(Page *root_frame, int64_t key, const RID &value) {
    BPlusTreeLeafPage root(root_frame);
    root.Init(root_page_id_, INVALID_PAGE_ID, 3);
    root.Insert(key, value);
}

bool BPlusTree::Insert(int64_t key, const RID &value) {
    if (root_page_id_ == INVALID_PAGE_ID) return false;

    Page *root_check_frame = bpm_->FetchPage(root_page_id_);
    BPlusTreePage root_check(root_check_frame);
    uint32_t r_size = root_check.GetSize();

    if (r_size == 0) {
        CreateNewTree(root_check_frame, key, value);
        bpm_->UnpinPage(root_page_id_, true);
        return true;
    }
    bpm_->UnpinPage(root_page_id_, false);

    Page *leaf_frame = FindLeafPage(key);
    BPlusTreeLeafPage leaf(leaf_frame);

    RID dummy;
    if (leaf.Lookup(key, &dummy)) {
        bpm_->UnpinPage(leaf.GetPageId(), false);
        return false;
    }

    if (leaf.GetSize() < leaf.GetMaxSize()) {
        leaf.Insert(key, value);
        bpm_->UnpinPage(leaf.GetPageId(), true);
        return true;
    }

    // Leaf is full! Split first to protect array bounds from corruption
    page_id_t new_leaf_pid;
    Page *new_leaf_frame = bpm_->NewPage(&new_leaf_pid);
    BPlusTreeLeafPage new_leaf(new_leaf_frame);
    new_leaf.Init(new_leaf_pid, leaf.GetParentPageId(), leaf.GetMaxSize());

    leaf.Split(&new_leaf);

    // Safely insert into whichever half has the cleared room
    if (key < new_leaf.GetKeyAt(0)) {
        leaf.Insert(key, value);
    } else {
        new_leaf.Insert(key, value);
    }

    // Pass up the cleanly updated boundary key
    InsertIntoParent(&leaf, new_leaf.GetKeyAt(0), &new_leaf);

    bpm_->UnpinPage(leaf.GetPageId(), true);
    bpm_->UnpinPage(new_leaf_pid, true);
    return true;
}

void BPlusTree::InsertIntoParent(BPlusTreePage *old_node, int64_t key, BPlusTreePage *new_node) {
    if (old_node->GetPageId() == root_page_id_) {
        page_id_t new_root_pid;
        Page *new_root_frame = bpm_->NewPage(&new_root_pid);
        BPlusTreeInternalPage new_root(new_root_frame);
        new_root.Init(new_root_pid, INVALID_PAGE_ID, old_node->GetMaxSize());
        
        new_root.PopulateNode(old_node->GetPageId(), key, new_node->GetPageId());
        old_node->SetParentPageId(new_root_pid);
        new_node->SetParentPageId(new_root_pid);

        root_page_id_ = new_root_pid;
        bpm_->UnpinPage(new_root_pid, true);
        return;
    }

    page_id_t parent_pid = old_node->GetParentPageId();
    Page *parent_frame = bpm_->FetchPage(parent_pid);
    BPlusTreeInternalPage parent(parent_frame);

    if (parent.GetSize() < parent.GetMaxSize()) {
        parent.InsertNodeAfter(old_node->GetPageId(), key, new_node->GetPageId());
        new_node->SetParentPageId(parent_pid);
        bpm_->UnpinPage(parent_pid, true);
        return;
    }

    // Parent internal node is full! Split first to prevent array bounds corruption
    page_id_t new_parent_pid;
    Page *new_parent_frame = bpm_->NewPage(&new_parent_pid);
    BPlusTreeInternalPage new_parent(new_parent_frame);
    new_parent.Init(new_parent_pid, parent.GetParentPageId(), parent.GetMaxSize());

    int64_t parent_split_key;
    parent.Split(&new_parent, &parent_split_key);

    // Route new internal routing keys to the appropriate safe parent half
    if (key < parent_split_key) {
        parent.InsertNodeAfter(old_node->GetPageId(), key, new_node->GetPageId());
        new_node->SetParentPageId(parent_pid);
    } else {
        new_parent.InsertNodeAfter(old_node->GetPageId(), key, new_node->GetPageId());
        new_node->SetParentPageId(new_parent_pid);
    }

    // Synchronize parent pointers for all nodes shifted over to new_parent
    for (uint32_t i = 0; i < new_parent.GetSize(); ++i) {
        page_id_t child_pid = new_parent.GetValueAt(i);
        Page *child_frame = bpm_->FetchPage(child_pid);
        BPlusTreePage child_wrapper(child_frame);
        child_wrapper.SetParentPageId(new_parent_pid);
        bpm_->UnpinPage(child_pid, true);
    }

    InsertIntoParent(&parent, parent_split_key, &new_parent);

    bpm_->UnpinPage(parent_pid, true);
    bpm_->UnpinPage(new_parent_pid, true);
}

} // namespace luminadb