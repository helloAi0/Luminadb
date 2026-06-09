#ifndef LUMINADB_FILTER_EXECUTOR_H
#define LUMINADB_FILTER_EXECUTOR_H

#include "execution/abstract_executor.h"
#include "execution/abstract_expression.h"
#include <memory>
#include <utility> // FIX: Prevents MSVC from confusing std::move with the 3-argument algorithm variant

namespace luminadb {

class FilterExecutor : public AbstractExecutor {
public:
    FilterExecutor(std::unique_ptr<AbstractExecutor> child_executor, std::unique_ptr<AbstractExpression> predicate)
        : child_executor_(std::move(child_executor)), predicate_(std::move(predicate)) {}

    void Init() override;
    bool Next(Tuple *tuple) override;
    void Close() override;

private:
    std::unique_ptr<AbstractExecutor> child_executor_;
    std::unique_ptr<AbstractExpression> predicate_; 
};

} // namespace luminadb

#endif // LUMINADB_FILTER_EXECUTOR_H