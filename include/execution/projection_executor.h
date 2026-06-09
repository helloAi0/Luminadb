#ifndef LUMINADB_PROJECTION_EXECUTOR_H
#define LUMINADB_PROJECTION_EXECUTOR_H

#include "execution/abstract_executor.h"
#include <memory>
#include <utility> // FIX: Standard utility inclusion for std::move tracking

namespace luminadb {

class ProjectionExecutor : public AbstractExecutor {
public:
    ProjectionExecutor(std::unique_ptr<AbstractExecutor> child_executor)
        : child_executor_(std::move(child_executor)) {}

    void Init() override;
    bool Next(Tuple *tuple) override;
    void Close() override;

private:
    std::unique_ptr<AbstractExecutor> child_executor_;
};

} // namespace luminadb

#endif // LUMINADB_PROJECTION_EXECUTOR_H