#ifndef LUMINADB_SCHEMA_H
#define LUMINADB_SCHEMA_H

#include <string>
#include <vector>

namespace luminadb {

enum class TypeId { INTEGER, VARCHAR };

struct Column {
    std::string name;
    TypeId type;
    uint32_t length; // Useful for VARCHAR limits
};

class Schema {
public:
    Schema() = default;
    Schema(std::vector<Column> columns) : columns_(std::move(columns)) {}

    const std::vector<Column> &GetColumns() const { return columns_; }
    
private:
    std::vector<Column> columns_;
};

} // namespace luminadb

#endif // LUMINADB_SCHEMA_H