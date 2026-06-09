cmake_minimum_required(VERSION 3.17)
project(luminadb VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -march=native")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

set(ENGINE_SOURCES
    src/storage/slotted_page.cpp
    src/storage/disk_manager.cpp
    src/buffer/lru_replacer.cpp
    src/buffer/buffer_pool_manager.cpp
    src/index/b_plus_tree_page.cpp
    src/index/b_plus_tree.cpp
    src/concurrency/lock_manager.cpp
    src/concurrency/transaction_manager.cpp
    src/concurrency/deadlock_detector.cpp
    src/recovery/log_manager.cpp
    src/recovery/recovery_engine.cpp
    src/execution/seq_scan_executor.cpp
    src/execution/filter_executor.cpp
    src/execution/projection_executor.cpp
    src/execution/execution_engine.cpp
    src/execution/nested_loop_join_executor.cpp
    src/execution/aggregation_executor.cpp
    src/frontend/sql_frontend.cpp
)

# Target 1: The Test Engine Binary
add_executable(engine_test 
    ${ENGINE_SOURCES}
    tests/engine_test.cpp
)

enable_testing()
add_test(NAME EngineVerificationSuite COMMAND engine_test)

# Target 2: The Production CLI Application Binary
# Passing ENGINE_SOURCES cleanly pairs it with main.cpp without duplicates
add_executable(luminadb src/main.cpp ${ENGINE_SOURCES})