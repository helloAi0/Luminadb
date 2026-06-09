#ifndef LUMINADB_EXECUTION_ENGINE_H
#define LUMINADB_EXECUTION_ENGINE_H

#include "execution/abstract_executor.h"
#include "storage/tuple.hpp" // FIX: Required so std::vector knows the direct memory size allocation for Tuple
#include <memory>
#include <vector>

namespace luminadb {

class ExecutionEngine {
public:
    ExecutionEngine() = default;
    ~ExecutionEngine() = default;

    void Execute(std::unique_ptr<AbstractExecutor> root_executor, std::vector<Tuple> *result_set);
};

} // namespace luminadb

#endif // LUMINADB_EXECUTION_ENGINE_H