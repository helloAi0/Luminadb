#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include "execution/abstract_executor.h"
#include "catalog/catalog.h"
#include "buffer/buffer_pool_manager.hpp"
#include "storage/page.hpp"
#include "common/config.h" // Changed .h to .hpp, and rid_t is now inside!

namespace luminadb {

class Tuple; // Forward declaration for Volcano Iterator interface

class SeqScanExecutor : public AbstractExecutor {
public:
    SeqScanExecutor(Catalog *catalog, const std::string &table_name, BufferPoolManager *bpm);
    
    void Init() override;
    void Close() override;

    // Overrides the base Volcano Iterator interface
    bool Next(Tuple *tuple) override; 

    // Custom overload used directly by engine_test.cpp
    bool Next(std::vector<uint8_t> *tuple, rid_t *rid);

    const Schema *GetOutputSchema() const;

private:
    Catalog *catalog_;
    std::string table_name_;
    BufferPoolManager *bpm_;
    
    page_id_t current_page_id_;
    uint32_t current_slot_id_;
    page_id_t start_page_id_;
    const Schema *schema_;
};

} // namespace luminadb