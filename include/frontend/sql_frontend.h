#ifndef LUMINADB_SQL_FRONTEND_H
#define LUMINADB_SQL_FRONTEND_H

#include "execution/abstract_executor.h"
#include "catalog/catalog.h"
#include <string>
#include <memory>
#include <vector>

// Forward declaration to inform the compiler the class exists elsewhere
namespace luminadb {
    class BufferPoolManager;
}

namespace luminadb {

// Abstract Syntax Tree node representing a basic select statement
struct SelectStatement {
    std::string table_name;
    std::vector<std::string> fields;
    bool is_valid{false};
};

class SQLFrontend {
public:
    explicit SQLFrontend(Catalog *catalog, BufferPoolManager *bpm) 
        : catalog_(catalog), bpm_(bpm) {}

    // Parse: Tokenizes raw SQL strings into basic query components
    SelectStatement Parse(const std::string &sql);

    // Bind & Plan: Validates tokens against catalog schema and builds physical executors
    std::unique_ptr<AbstractExecutor> PlanPhysicalTree(const SelectStatement &stmt);

private:
    Catalog *catalog_;
    luminadb::BufferPoolManager *bpm_; // Fully scoped reference type
};

} // namespace luminadb

#endif // LUMINADB_SQL_FRONTEND_H