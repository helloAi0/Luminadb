#ifndef LUMINADB_TUPLE_HPP
#define LUMINADB_TUPLE_HPP

#include <vector>
#include <cstdint>
#include <cstring> // Required for std::memcpy
#include "catalog/schema.h" // Required for luminadb::Schema
#include "storage/value.h"  // Required for luminadb::Value

namespace luminadb {

struct Tuple {
    int32_t rid_;
    std::vector<uint8_t> data_;

    // Add your existing constructors or other methods here...

    // ---> ADD THIS MISSING FUNCTION <---
    // Evaluates the tuple data payload to read a specific field value based on schema offsets
    luminadb::Value GetValue(const luminadb::Schema &schema, uint32_t col_idx) const {
        const auto &columns = schema.GetColumns();
        uint32_t offset = 0;

        for (uint32_t i = 0; i < col_idx; ++i) {
            if (columns[i].type == luminadb::TypeId::INTEGER) {
                offset += 4;
            } else {
                uint32_t str_len;
                std::memcpy(&str_len, data_.data() + offset, 4);
                offset += 4 + str_len;
            }
        }

        return luminadb::Value::Deserialize(data_.data() + offset, columns[col_idx].type);
    }
};

} // namespace luminadb

#endif // LUMINADB_TUPLE_HPP