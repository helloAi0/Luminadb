#include "storage/page.hpp"
#include "storage/slotted_page.hpp"
#include "storage/disk_manager.hpp"
#include "buffer/buffer_pool_manager.hpp"
#include "index/b_plus_tree.hpp"

// Volcano Execution Engine Includes
#include "execution/seq_scan_executor.h"
#include "execution/filter_executor.h"
#include "execution/projection_executor.h"
#include "execution/execution_engine.h"
#include "execution/column_value_expression.h"

// Frontend Compiler Includes
#include "frontend/sql_frontend.h"

// Concurrency Subsystem Includes
#include "concurrency/lock_manager.h" // Include our new lock manager header

// Catalog Subsystem Includes
#include "catalog/catalog.h"
#include "catalog/schema.h"

#include <iostream>
#include <cassert>
#include <vector>
#include <filesystem>
#include <cstring>
#include <memory>

void VerifySlottedPage() {
    std::cout << "[Test] Initializing Slotted Page Tests..." << std::endl;
    luminadb::Page raw_page;
    raw_page.SetPageId(101);
    raw_page.SetLsn(55);

    luminadb::SlottedPage slotted(&raw_page);
    slotted.InitWindow();

    std::vector<uint8_t> tuple_1 = {'M', 'A', 'A', 'N', 'G'};
    std::vector<uint8_t> tuple_2 = {'S', 'Y', 'S', 'T', 'E', 'M', 'S'};

    auto id1 = slotted.InsertRecord(tuple_1);
    auto id2 = slotted.InsertRecord(tuple_2);

    assert(id1.has_value() && id1.value() == 0);
    assert(id2.has_value() && id2.value() == 1);

    auto res1 = slotted.GetRecord(0);
    assert(res1.has_value());
    assert(res1.value() == tuple_1);

    std::vector<uint8_t> update_tuple = {'D', 'A', 'T', 'A', 'B', 'A', 'S', 'E'};
    bool up_ok = slotted.UpdateRecord(0, update_tuple);
    assert(up_ok);

    auto res_update = slotted.GetRecord(0);
    assert(res_update.has_value() && res_update.value() == update_tuple);

    bool del_ok = slotted.DeleteRecord(1);
    assert(del_ok);
    
    auto res_del = slotted.GetRecord(1);
    assert(!res_del.has_value());

    std::cout << "[Pass] Slotted Page assertions successful." << std::endl;
}

void VerifyDiskManager() {
    std::cout << "[Test] Initializing Disk Manager Tests..." << std::endl;
    std::string test_db = "test_cluster.db";
    
    if (std::filesystem::exists(test_db)) {
        std::filesystem::remove(test_db);
    }

    {
        luminadb::DiskManager disk_mgr(test_db);
        luminadb::page_id_t pid = disk_mgr.AllocatePage();
        assert(pid == 0);

        luminadb::Page mock_page;
        mock_page.SetPageId(pid);
        std::memcpy(mock_page.GetData() + 50, "Persistent Engine Data", 22);

        disk_mgr.WritePage(pid, mock_page.GetData());
    } 

    {
        luminadb::DiskManager disk_mgr(test_db);
        luminadb::Page read_target;
        disk_mgr.ReadPage(0, read_target.GetData());

        read_target.SetPageId(0);

        assert(read_target.GetPageId() == 0);
        assert(std::strcmp(read_target.GetData() + 50, "Persistent Engine Data") == 0);
    }

    std::filesystem::remove(test_db);
    std::cout << "[Pass] Disk Manager durability assertions successful." << std::endl;
}

void VerifyBufferPoolFlow() {
    std::cout << "[Test] Initializing Buffer Pool Engine Tests..." << std::endl;
    std::string test_db = "buffer_pool_test.db";
    if (std::filesystem::exists(test_db)) {
        std::filesystem::remove(test_db);
    }

    {
        luminadb::DiskManager disk_mgr(test_db);
        luminadb::BufferPoolManager bpm(3, &disk_mgr);

        luminadb::page_id_t p0, p1, p2, p3;
        luminadb::Page *page0 = bpm.NewPage(&p0);
        luminadb::Page *page1 = bpm.NewPage(&p1);
        luminadb::Page *page2 = bpm.NewPage(&p2);

        assert(page0 != nullptr && p0 == 0);
        assert(page1 != nullptr && p1 == 1);
        assert(page2 != nullptr && p2 == 2);

        std::memcpy(page0->GetData() + 100, "BufferPoolCacheHit", 18);

        bpm.UnpinPage(p0, true);  
        bpm.UnpinPage(p1, false);
        bpm.UnpinPage(p2, false);

        luminadb::Page *page3 = bpm.NewPage(&p3);
        assert(page3 != nullptr && p3 == 3);

        luminadb::Page *re_fetch_p0 = bpm.FetchPage(p0);
        assert(re_fetch_p0 != nullptr);
        assert(std::strcmp(re_fetch_p0->GetData() + 100, "BufferPoolCacheHit") == 0);
        
        bpm.UnpinPage(p0, false);
    }

    std::filesystem::remove(test_db);
    std::cout << "[Pass] Buffer Pool Engine flow assertions successful." << std::endl;
}

void VerifyBPlusTreeIndex() {
    std::cout << "[Test] Initializing B+ Tree Structural Splitting Tests..." << std::endl;
    std::string test_db = "index_test.db";
    if (std::filesystem::exists(test_db)) {
        std::filesystem::remove(test_db);
    }

    {
        luminadb::DiskManager disk_mgr(test_db);
        luminadb::BufferPoolManager bpm(10, &disk_mgr);

        luminadb::page_id_t root_pid;
        bpm.NewPage(&root_pid); 

        luminadb::BPlusTree tree(root_pid, &bpm);

        assert(tree.Insert(10, luminadb::RID{1, 0}) == true);
        assert(tree.Insert(20, luminadb::RID{1, 1}) == true);
        assert(tree.Insert(30, luminadb::RID{1, 2}) == true);

        assert(tree.Insert(40, luminadb::RID{2, 0}) == true);

        luminadb::RID res;
        bool found1 = tree.Find(10, &res);
        assert(found1 && res.page_id == 1 && res.slot_id == 0);

        bool found2 = tree.Find(40, &res);
        assert(found2 && res.page_id == 2 && res.slot_id == 0);

        bool found3 = tree.Find(999, &res);
        assert(!found3);
    }

    std::filesystem::remove(test_db);
    std::cout << "[Pass] B+ Tree indexing splits validated successfully." << std::endl;
}

void VerifyLockManager2PL() {
    std::cout << "\n--- STARTING TWO-PHASE LOCKING (2PL) CONCURRENCY TEST ---" << std::endl;
    luminadb::LockManager lm;

    luminadb::txn_id_t txn1 = 1;
    luminadb::rid_t resource_a = 10;
    luminadb::rid_t resource_b = 20;

    std::cout << "[Test Scenario] Txn 1 running basic Growing Phase requests..." << std::endl;
    bool lock_a_ok = lm.LockShared(txn1, resource_a);
    assert(lock_a_ok);
    assert(lm.GetTxnState(txn1) == luminadb::TxnState::GROWING);

    std::cout << "[Test Scenario] Txn 1 unlocking Resource A -> Entering Shrinking Phase." << std::endl;
    bool unlock_a_ok = lm.Unlock(txn1, resource_a);
    assert(unlock_a_ok);
    assert(lm.GetTxnState(txn1) == luminadb::TxnState::SHRINKING);

    std::cout << "[Test Scenario] Txn 1 requesting new lock on Resource B during Shrinking Phase..." << std::endl;
    // This should fail and trigger an abort according to Strict 2PL rules
    bool lock_b_ok = lm.LockExclusive(txn1, resource_b);
    assert(!lock_b_ok); 
    assert(lm.GetTxnState(txn1) == luminadb::TxnState::ABORTED);

    std::cout << "[Pass] LockManager 2PL state tracking validated successfully." << std::endl;
    std::cout << "--- CONCURRENCY TEST COMPLETE ---\n" << std::endl;
}

int main() {
    // Run our standard concurrency safety test
    VerifyLockManager2PL();

    // Verify all historical lower-level layer modules remain intact
    VerifySlottedPage();
    VerifyDiskManager();
    VerifyBufferPoolFlow();
    VerifyBPlusTreeIndex();

    std::cout << "\n>>> ALL ENGINES MODULES OPERATING WITHIN NORMAL EXPECTED METRICS! <<<\n";
    return 0;
}