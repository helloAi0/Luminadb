#include "frontend/sql_frontend.h"
#include "execution/seq_scan_executor.h"
#include "execution/projection_executor.h"
#include "buffer/buffer_pool_manager.hpp"
#include <sstream>
#include <algorithm>
#include <iostream>

namespace luminadb {

SelectStatement SQLFrontend::Parse(const std::string &sql) {
    SelectStatement stmt;
    std::string clean_sql = sql;
    
    // Strip trailing semicolon
    if (!clean_sql.empty() && clean_sql.back() == ';') {
        clean_sql.pop_back();
    }

    std::stringstream ss(clean_sql);
    std::string token;
    std::vector<std::string> tokens;
    while (ss >> token) {
        tokens.push_back(token);
    }

    // 1. Minimum check for structural layout
    if (tokens.size() < 4) return stmt;
    
    // 2. Validate SELECT keyword
    std::string select_kw = tokens[0];
    std::transform(select_kw.begin(), select_kw.end(), select_kw.begin(), ::toupper);
    if (select_kw != "SELECT") return stmt;

    // 3. Find "FROM" keyword dynamically and gather projection fields
    int from_idx = -1;
    for (size_t i = 1; i < tokens.size(); ++i) {
        std::string tmp = tokens[i];
        std::transform(tmp.begin(), tmp.end(), tmp.begin(), ::toupper);
        if (tmp == "FROM") {
            from_idx = static_cast<int>(i);
            break;
        }
        
        // Add column field, removing trailing commas
        std::string field = tokens[i];
        if (!field.empty() && field.back() == ',') {
            field.pop_back();
        }
        stmt.fields.push_back(field);
    }

    if (from_idx == -1 || from_idx + 1 >= static_cast<int>(tokens.size())) {
        return stmt;
    }

    // 4. Extract target table identifier safely
    stmt.table_name = tokens[from_idx + 1];
    stmt.is_valid = true;

    return stmt;
}

std::unique_ptr<AbstractExecutor> SQLFrontend::PlanPhysicalTree(const SelectStatement &stmt) {
    if (!stmt.is_valid) {
        throw std::runtime_error("[Frontend Error] Attempted to map an invalid SQL AST.");
    }

    // BINDER STEP: Semantic evaluation against catalog tables
    auto table_metadata = catalog_->GetTable(stmt.table_name);
    if (table_metadata == nullptr) {
        throw std::runtime_error("[Binder Error] Semantic check failed. Table '" + stmt.table_name + "' does not exist.");
    }

    std::cout << "[Planner] SQL string validated successfully against Catalog definition." << std::endl;

    // PHYSICAL PLANNER STEP: Generate physical nodes
    // 1. Build leaf scan operator bound to the identified table
    auto scan_leaf = std::make_unique<SeqScanExecutor>(catalog_, stmt.table_name, bpm_);

    // 2. Wrap parent projection sequence on top of our leaf stream
    auto physical_root = std::make_unique<ProjectionExecutor>(std::move(scan_leaf));

    std::cout << "[Planner] Generated executable Volcano pipeline graph for query compilation." << std::endl;
    return physical_root;
}

} // namespace luminadb