#ifndef LUMINADB_TABLE_METADATA_H
#define LUMINADB_TABLE_METADATA_H

#include "catalog/schema.h"
#include <cstdint>
#include <string>

namespace luminadb {

using table_oid_t = uint32_t;
using page_id_t = int32_t;

struct TableMetadata {
    TableMetadata(Schema schema, std::string name, page_id_t first_page_id, table_oid_t table_oid)
        : schema_(std::move(schema)), name_(std::move(name)), first_page_id_(first_page_id), table_oid_(table_oid) {}

    Schema schema_;
    std::string name_;
    page_id_t first_page_id_;
    table_oid_t table_oid_;
};

} // namespace luminadb

#endif // LUMINADB_TABLE_METADATA_H