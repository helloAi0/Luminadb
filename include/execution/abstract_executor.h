#ifndef LUMINADB_ABSTRACT_EXECUTOR_H
#define LUMINADB_ABSTRACT_EXECUTOR_H

#include "catalog/schema.h"
#include "storage/value.h"
#include "storage/tuple.hpp" // FIX: Include your database's true, existing tuple definition
#include <vector>
#include <cstdint>

namespace luminadb {

// FIX: Completely removed the duplicate "struct Tuple { ... }" block from here!

class AbstractExecutor {
public:
    virtual ~AbstractExecutor() = default;
    virtual void Init() = 0;
    virtual bool Next(Tuple *tuple) = 0;
    virtual void Close() = 0;
};

} // namespace luminadb

#endif // LUMINADB_ABSTRACT_EXECUTOR_H