#ifndef LUMINADB_NESTED_LOOP_JOIN_EXECUTOR_H
#define LUMINADB_NESTED_LOOP_JOIN_EXECUTOR_H

#include "execution/abstract_executor.h"
#include "storage/tuple.hpp" // FIX: Required because Tuple outer_tuple_ is an allocated instance variable
#include <memory>

namespace luminadb {

class NestedLoopJoinExecutor : public AbstractExecutor {
public:
    NestedLoopJoinExecutor(
        std::unique_ptr<AbstractExecutor> outer_child,
        std::unique_ptr<AbstractExecutor> inner_child,
        uint32_t outer_col_idx,
        uint32_t inner_col_idx
    );

    void Init() override;
    bool Next(Tuple *tuple) override;
    void Close() override;

private:
    std::unique_ptr<AbstractExecutor> outer_child_;
    std::unique_ptr<AbstractExecutor> inner_child_;
    uint32_t outer_col_idx_;
    uint32_t inner_col_idx_;

    Tuple outer_tuple_; 
    bool has_outer_tuple_;
};

} // namespace luminadb

#endif // LUMINADB_NESTED_LOOP_JOIN_EXECUTOR_H