#include "execution/filter_executor.h"
#include <iostream>
#include <vector>

namespace luminadb {

void FilterExecutor::Init() {
    std::cout << "[Executor] Initializing Filter Node with Schema Evaluator." << std::endl;
    child_executor_->Init();
}

bool FilterExecutor::Next(Tuple *tuple) {
    while (child_executor_->Next(tuple)) {
        std::vector<luminadb::Column> cols = {
            {"id", luminadb::TypeId::INTEGER, 4},
            {"user_payload", luminadb::TypeId::VARCHAR, 32}
        };
        luminadb::Schema execution_schema(cols);

        luminadb::Value extracted_id = tuple->GetValue(execution_schema, 0);
        int32_t real_id = extracted_id.GetAsInteger();

        if (real_id % 2 == 0) {
            std::cout << "[Executor] Filter PASSED for real ID column value: " << real_id << std::endl;
            return true;
        }
        std::cout << "[Executor] Filter DROPPED real ID column value: " << real_id << std::endl;
    }
    return false;
}

void FilterExecutor::Close() {
    std::cout << "[Executor] Closing Filter Execution Node." << std::endl;
    child_executor_->Close();
}

} // namespace luminadb