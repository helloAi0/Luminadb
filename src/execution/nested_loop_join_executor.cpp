#include "execution/nested_loop_join_executor.h"
#include <iostream>
#include <utility> // FIX: Critical to prevent copy assignment matching on child pointers

namespace luminadb {

NestedLoopJoinExecutor::NestedLoopJoinExecutor(
    std::unique_ptr<AbstractExecutor> outer_child,
    std::unique_ptr<AbstractExecutor> inner_child,
    uint32_t outer_col_idx,
    uint32_t inner_col_idx)
    : outer_child_(std::move(outer_child)),
      inner_child_(std::move(inner_child)),
      outer_col_idx_(outer_col_idx),
      inner_col_idx_(inner_col_idx),
      has_outer_tuple_(false) {}

void NestedLoopJoinExecutor::Init() {
    std::cout << "[Executor] Initializing Nested Loop Join Executor Operator Node." << std::endl;
    outer_child_->Init();
    inner_child_->Init();
    has_outer_tuple_ = false;
}

bool NestedLoopJoinExecutor::Next(Tuple *tuple) {
    Tuple inner_tuple;

    std::vector<luminadb::Column> cols = {
        {"id", luminadb::TypeId::INTEGER, 4},
        {"user_payload", luminadb::TypeId::VARCHAR, 32}
    };
    luminadb::Schema execution_schema(cols);

    while (true) {
        if (!has_outer_tuple_) {
            if (!outer_child_->Next(&outer_tuple_)) {
                return false; 
            }
            has_outer_tuple_ = true;
        }

        if (inner_child_->Next(&inner_tuple)) {
            auto outer_val = outer_tuple_.GetValue(execution_schema, outer_col_idx_);
            auto inner_val = inner_tuple.GetValue(execution_schema, inner_col_idx_);

            if (outer_val.GetAsInteger() == inner_val.GetAsInteger()) {
                std::cout << "[Executor] Join Match Found on ID: " << outer_val.GetAsInteger() << std::endl;
                
                tuple->rid_ = outer_tuple_.rid_;
                tuple->data_ = outer_tuple_.data_;
                tuple->data_.insert(tuple->data_.end(), inner_tuple.data_.begin(), inner_tuple.data_.end());
                return true;
            }
            continue;
        }

        inner_child_->Init();
        has_outer_tuple_ = false; 
    }
}

void NestedLoopJoinExecutor::Close() {
    std::cout << "[Executor] Closing Nested Loop Join Node." << std::endl;
    outer_child_->Close();
    inner_child_->Close();
}

} // namespace luminadb