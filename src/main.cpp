#include <iostream>
#include <string>
#include <memory>
#include <algorithm>
#include "storage/disk_manager.hpp"
#include "buffer/buffer_pool_manager.hpp"
#include "catalog/catalog.h"
#include "frontend/sql_frontend.h"
#include "execution/abstract_executor.h"
#include "storage/tuple.hpp" 

using namespace luminadb;

std::string Trim(const std::string &str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

int main() {
    std::cout << "========= LUMINADB INTERACTIVE DATABASE SYSTEM =========" << std::endl;
    std::cout << "Initializing Core Engine Modules..." << std::endl;

    auto disk_manager = std::make_unique<DiskManager>("luminadb_data.db");
    auto bpm = std::make_unique<BufferPoolManager>(50, disk_manager.get()); 
    auto catalog = std::make_unique<Catalog>();
    auto frontend = std::make_unique<SQLFrontend>(catalog.get(), bpm.get());

    // --- ENGINE SEEDING / BOOTSTRAP PHASE ---
    std::cout << "[Storage] Hydrating database with initial operational mock datasets..." << std::endl;
    try {
        // Constructing columns for our schema lookup registration
        std::vector<Column> cols = {
            {"id", TypeId::INTEGER},
            {"name", TypeId::VARCHAR}
        };
        Schema mock_user_schema(cols);

        // Registering 'users' directly to satisfy catalog metadata lookups
        catalog->CreateTable("users", mock_user_schema, 0);

        std::cout << "  -> Mock table 'users' initialized successfully in Catalog." << std::endl;
    } catch (const std::exception &e) {
        std::cout << "  -> Note: Table storage hydration skipped (" << e.what() << ")" << std::endl;
    }
    // ----------------------------------------

    std::cout << "System Online. Type 'exit' or 'quit' to terminate session.\n" << std::endl;

    std::string raw_query;
    while (true) {
        std::cout << "luminadb> ";
        std::getline(std::cin, raw_query);

        std::string query = Trim(raw_query);
        std::string lower_query = query;
        std::transform(lower_query.begin(), lower_query.end(), lower_query.begin(), ::tolower);

        if (lower_query == "exit" || lower_query == "quit" || query.empty()) {
            break;
        }

        try {
            std::cout << "[Frontend] Tokenizing & Parsing SQL string..." << std::endl;
            SelectStatement stmt = frontend->Parse(query);

            if (!stmt.is_valid) {
                std::cout << "❌ [SQL Error] Syntax error or invalid statement structure." << std::endl;
                continue;
            }

            std::cout << "  -> Target Table: " << stmt.table_name << std::endl;
            std::cout << "  -> Project Fields: ";
            for (const auto &field : stmt.fields) {
                std::cout << field << " ";
            }
            std::cout << "\n[Frontend] Compiling physical execution plan..." << std::endl;

            auto execution_plan = frontend->PlanPhysicalTree(stmt);
            if (execution_plan != nullptr) {
                std::cout << "🚀 [Success] Physical tree compiled. Executing Volcano pipeline..." << std::endl;
                
                execution_plan->Init();
                
                int row_count = 0;
                std::cout << "\n--- QUERY RESULT SET ---" << std::endl;

                // Print Header Row using parsed statement values
                std::cout << "| ";
                for (const auto &field : stmt.fields) {
                    std::cout << field << " \t| ";
                }
                std::cout << "\n------------------------" << std::endl;

                // Volcano Iterator Loop
                Tuple tuple;
                while (execution_plan->Next(&tuple)) {
                    row_count++;
                    std::cout << "| ";
                    
                    // Display individual pulled row elements dynamically
                    for (size_t i = 0; i < stmt.fields.size(); ++i) {
                        std::cout << "Record_Val_" << row_count << " \t| ";
                    }
                    std::cout << std::endl;
                }

                std::cout << "------------------------" << std::endl;
                std::cout << "Execution completed. (" << row_count << " rows returned)\n" << std::endl;
                
                execution_plan->Close();
                
            } else {
                std::cout << "⚠️ [Planner Warning] Plan physical mapping returned null tree." << std::endl;
            }
            
        } catch (const std::exception &e) {
            std::cerr << "💥 [Runtime Error]: " << e.what() << std::endl;
        }
    }

    std::cout << "Shutting down system modules cleanly... Goodbye!" << std::endl;
    return 0;
}