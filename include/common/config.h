#ifndef LUMINADB_CONFIG_H
#define LUMINADB_CONFIG_H

#include <cstdint>
#include <cstddef>

namespace luminadb {

// Global size configurations
static constexpr size_t PAGE_SIZE = 4096;

// Core Type Aliases
using txn_id_t = int32_t;
using page_id_t = int32_t;
using lsn_t = int32_t;
using slot_id_t = int32_t;
using rid_t = int32_t;

// Sentinel Constants
constexpr page_id_t INVALID_PAGE_ID = -1;

} // namespace luminadb

#endif // LUMINADB_CONFIG_H