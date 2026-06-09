#include "execution/aggregation_executor.h"
#include <iostream>
#include <utility> // FIX: Critical for std::move tracking on unique_ptr and vectors

namespace luminadb {

AggregationExecutor::AggregationExecutor(
    std::unique_ptr<AbstractExecutor> child, 
    uint32_t group_by_col_idx, 
    uint32_t agg_col_idx)
    : child_(std::move(child)), group_by_col_idx_(group_by_col_idx), agg_col_idx_(agg_col_idx) {}

void AggregationExecutor::Init() {
    std::cout << "[Executor] Initializing Aggregation Node. Ingesting entire child pipeline..." << std::endl;
    child_->Init();
    agg_map_.clear();

    Tuple child_tuple;
    std::vector<luminadb::Column> cols = {
        {"group_id", luminadb::TypeId::INTEGER, 4},
        {"numeric_value", luminadb::TypeId::INTEGER, 4}
    };
    luminadb::Schema agg_schema(cols);

    while (child_->Next(&child_tuple)) {
        int32_t group_key = child_tuple.GetValue(agg_schema, group_by_col_idx_).GetAsInteger();
        int32_t agg_value = child_tuple.GetValue(agg_schema, agg_col_idx_).GetAsInteger();

        agg_map_[group_key] += agg_value;
        std::cout << "[Executor] Accumulated value " << agg_value << " into Group Key: " << group_key << std::endl;
    }

    map_iterator_ = agg_map_.begin();
    std::cout << "[Executor] Ingestion pass finalized. Unique groups found: " << agg_map_.size() << std::endl;
}

bool AggregationExecutor::Next(Tuple *tuple) {
    if (map_iterator_ == agg_map_.end()) {
        return false;
    }

    std::vector<uint8_t> result_buffer;
    
    luminadb::Value group_key_val(map_iterator_->first);
    luminadb::Value total_sum_val(map_iterator_->second);

    group_key_val.Serialize(result_buffer);
    total_sum_val.Serialize(result_buffer);

    tuple->rid_ = 0; 
    tuple->data_ = std::move(result_buffer);

    std::cout << "[Executor] Aggregation yielding result group [" << map_iterator_->first 
              << "] Total Running Sum = " << map_iterator_->second << std::endl;

    map_iterator_++; 
    return true;
}

void AggregationExecutor::Close() {
    std::cout << "[Executor] Closing Aggregation Execution Node." << std::endl;
    child_->Close();
}

} // namespace luminadb