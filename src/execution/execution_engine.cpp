#include "execution/execution_engine.h"
#include <iostream>

namespace luminadb {

void ExecutionEngine::Execute(std::unique_ptr<AbstractExecutor> root_executor, std::vector<Tuple> *result_set) {
    root_executor->Init();

    Tuple tuple;
    int32_t count = 0;

    while (root_executor->Next(&tuple)) {
        result_set->push_back(tuple);
        count++;
        
        std::cout << "[Engine Output] Tuple #" << count 
                  << " | RID: " << tuple.rid_ 
                  << " | Payload: ";
        for (char c : tuple.data_) std::cout << c;
        std::cout << std::endl;
    }

    root_executor->Close();
    std::cout << "[Engine Output] Query execution completed. Total rows produced: " << count << std::endl;
}

} // namespace luminadb