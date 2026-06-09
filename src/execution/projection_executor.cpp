#include "execution/projection_executor.h"
#include <iostream>

namespace luminadb {

void ProjectionExecutor::Init() {
    std::cout << "[Executor] Initializing Projection (SELECT transformation) Executor Node." << std::endl;
    child_executor_->Init();
}

bool ProjectionExecutor::Next(Tuple *tuple) {
    if (child_executor_->Next(tuple)) {
        std::cout << "[Executor] Projecting Tuple RID: " << tuple->rid_ << " (Transforming schema attributes)" << std::endl;
        
        tuple->data_ = {'P', 'R', 'O', 'J'}; 
        return true; 
    }
    return false; 
}

void ProjectionExecutor::Close() {
    std::cout << "[Executor] Closing Projection Execution Node." << std::endl;
    child_executor_->Close();
}

} // namespace luminadb