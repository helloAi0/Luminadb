# LuminaDB

## 🖥️ System Preview: The Database Console Studio

LuminaDB includes an interactive database studio that provides real-time telemetry from the lower-level execution operators. When a query is entered via the web client, it is parsed, validated against the system catalog, compiled into a physical plan, and executed over raw bytes.

### Interactive Telemetry & Query Workbook
The console displays an end-to-end execution path: parsing raw SQL strings, verifying metadata boundaries against the catalog records, spawning projection executors, and shifting physical records out of the storage layer.

![LuminaDB Interactive Database Console Studio](docs/screenshots/console_active.png)
---

## Query Execution Pipeline

[ SQL Workbook Studio ]       →  User submits raw SQL via the browser
↓
[ FastAPI Gateway ]           →  Routes the request over HTTP/JSON
↓
[ SQL Frontend Planner ]      →  Tokenizes, parses, validates against catalog
↓
[ Volcano Execution Engine ]  →  Emits tuples via pull-based iterator pipeline
↓
[ Lock Manager (Strict 2PL) ] →  Serializes transactions, detects deadlocks
↓
[ Buffer Pool Manager ]       →  LRU in-memory page cache with RAII pin management
↓
[ Disk Manager ]              →  Reads and writes raw OS blocks on disk

---

## Architecture Deep-Dive

### 1. Storage Subsystem — `src/storage`

**Slotted-Page Direct Addressing**

Variable-length tuple fragmentation is eliminated using a custom slotted-page
layout. The page header tracks `page_id_t`, `lsn_t`, slot counts, and dynamic
byte-offset pointers. Metadata grows forward from the front; raw payload packs
backward from the rear.

**Memory Overflow Guards**

Strict boundary assertions prevent corruption during heavy inserts or variable
updates. Free-pointer arithmetic checks both underflow and header-slot overlap
before any write is committed:

```cpp
uint32_t current_free_ptr = GetFreeSpacePointer();
if (record.size() > current_free_ptr ||
    (current_free_ptr - record.size()) 
    (HEADER_SIZE + (GetSlotCount() + 1) * SLOT_SIZE)) {
    return std::nullopt; // prevents underflow or header corruption
}
```

---

### 2. Buffer Pool Manager — `src/buffer`

**RAII Frame Guards**

Pages enter memory wrapped in `PageGuard` RAII objects. Pin counts decrement
automatically on scope exit, ensuring no page leaks under any code path.

**LRU Replacement Scheduler**

When the frame cache reaches capacity, a dedicated LRU eviction path selects
victims by access recency. Clean unpinned pages are dropped in-place; dirty
pages are serialized to disk before release.

---

### 3. Concurrency Layer — `src/concurrency`

**Strict Two-Phase Locking (2PL)**

Serializability is guaranteed by blocking all new lock requests once a
transaction enters its shrinking phase. Shared, exclusive, and intention modes
are supported.

**Timeout-Based Deadlock Resolution**

Lock requests use a condition-variable with a 500 ms timeout. A request that
exceeds the threshold is presumed deadlocked — the transaction is force-aborted
and rolled back without heavyweight cycle-detection graph traversal:

```cpp
while (!CheckCompatibility(lock_head, LockMode::SHARED)) {
    if (lock_head.cv.wait_for(lock, std::chrono::milliseconds(500))
        == std::cv_status::timeout) {
        txn_states_[txn_id] = TxnState::ABORTED; // deadlock suspected
        return false;
    }
}
```

---

## Feature Overview

| Component          | Description                                           | Status |
|--------------------|-------------------------------------------------------|--------|
| Slotted Pages      | Variable-length tuple storage with no fragmentation   | ✅     |
| Buffer Pool        | LRU in-memory page cache with RAII pin management     | ✅     |
| Volcano Engine     | Pull-based iterator pipeline for physical operators   | ✅     |
| Lock Manager       | Strict 2PL with shared / exclusive / intention modes  | ✅     |
| Deadlock Detection | Timeout-based abort — no graph traversal overhead     | ✅     |
| SQL Frontend       | Tokenization, parsing, and catalog validation         | ✅     |
| FastAPI Gateway    | HTTP/JSON bridge between the browser and C++ engine   | ✅     |
| Interactive Studio | Live SQL workbook with real-time execution telemetry  | ✅     |

---

## Build & Run

### 1. Clone the repository

```bash
git clone https://github.com/helloAi0/Luminadb.git
cd luminadb
```

### 2. Compile the C++ engine

Requires a C++17-compliant compiler and CMake 3.10+.

```bash
# Generate build files
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Compile the native binary
cmake --build build --config Release
```

### 3. Start the API gateway

Open a new terminal inside the project root:

```bash
# Install dependencies
pip install fastapi uvicorn pydantic

# Start the gateway
python server.py
```

### 4. Open the SQL Studio

Once Uvicorn reports it's live, open your browser and navigate to:
http://127.0.0.1:8000/

Write SQL queries, execute pipelines, and watch live storage-engine logs
stream in the console.

---

Built with ♥ in C++17 · [github.com/helloAi0/Luminadb](https://github.com/helloAi0/Luminadb)# Luminadb
