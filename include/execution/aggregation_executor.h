#ifndef LUMINADB_AGGREGATION_EXECUTOR_H
#define LUMINADB_AGGREGATION_EXECUTOR_H

#include "execution/abstract_executor.h"
#include <memory>
#include <unordered_map>
#include <vector>

namespace luminadb {

class AggregationExecutor : public AbstractExecutor {
public:
    AggregationExecutor(std::unique_ptr<AbstractExecutor> child, uint32_t group_by_col_idx, uint32_t agg_col_idx);

    void Init() override;
    bool Next(Tuple *tuple) override;
    void Close() override;

private:
    std::unique_ptr<AbstractExecutor> child_;
    uint32_t group_by_col_idx_;
    uint32_t agg_col_idx_;

    // In-memory lookup map tracking: GroupByID -> Running Sum Aggregate
    std::unordered_map<int32_t, int32_t> agg_map_;
    std::unordered_map<int32_t, int32_t>::iterator map_iterator_;
};

} // namespace luminadb

#endif // LUMINADB_AGGREGATION_EXECUTOR_H