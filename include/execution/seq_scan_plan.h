#pragma once
#include "catalog/schema.h"

namespace luminadb {

// Using a standard integer fallback type if page_id_t isn't globally namespaced
using page_id_t = int32_t; 

class SeqScanPlanNode {
public:
    SeqScanPlanNode(const Schema *schema, page_id_t start_page_id)
        : schema_(schema), start_page_id_(start_page_id) {}

    const Schema *GetSchema() const { return schema_; }
    page_id_t GetStartPageId() const { return start_page_id_; }

private:
    const Schema *schema_;
    page_id_t start_page_id_;
};

} // namespace luminadb