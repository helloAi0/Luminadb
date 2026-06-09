#ifndef LUMINADB_CATALOG_H
#define LUMINADB_CATALOG_H

#include "catalog/table_metadata.h"
#include <unordered_map>
#include <memory>
#include <string>
#include <stdexcept>

namespace luminadb {

class Catalog {
public:
    Catalog() : next_table_oid_(0) {}

    // Registers a brand new table entry into the database system dictionary
    TableMetadata* CreateTable(const std::string &table_name, Schema schema, page_id_t first_page_id) {
        if (names_to_oids_.find(table_name) != names_to_oids_.end()) {
            throw std::runtime_error("Duplicate table instantiation rejected: " + table_name);
        }

        table_oid_t new_oid = next_table_oid_++;
        auto meta = std::make_unique<TableMetadata>(schema, table_name, first_page_id, new_oid);
        
        TableMetadata* ptr = meta.get();
        tables_[new_oid] = std::move(meta);
        names_to_oids_[table_name] = new_oid;

        return ptr;
    }

    // Lookup table by Name
    TableMetadata* GetTable(const std::string &table_name) {
        auto it = names_to_oids_.find(table_name);
        if (it == names_to_oids_.end()) {
            return nullptr;
        }
        return tables_[it->second].get();
    }

    // Lookup table by OID
    TableMetadata* GetTable(table_oid_t table_oid) {
        auto it = tables_.find(table_oid);
        if (it == tables_.end()) {
            return nullptr;
        }
        return it->second.get();
    }

private:
    std::unordered_map<table_oid_t, std::unique_ptr<TableMetadata>> tables_;
    std::unordered_map<std::string, table_oid_t> names_to_oids_;
    table_oid_t next_table_oid_;
};

} // namespace luminadb

#endif // LUMINADB_CATALOG_H