#pragma once
#include "buffer/buffer_pool_manager.hpp"

namespace luminadb {

class ExecutionContext {
public:
    explicit ExecutionContext(BufferPoolManager *bpm) : bpm_(bpm) {}
    BufferPoolManager *GetBufferPoolManager() { return bpm_; }

private:
    BufferPoolManager *bpm_;
};

} // namespace luminadb