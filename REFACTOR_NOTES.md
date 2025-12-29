# Milvus-Lite Build System Refactoring Notes

## Overview

This document describes the refactoring of milvus-lite to use a pre-built milvus repository as a dependency instead of maintaining its own submodule and build system.

## Key Changes

### 1. Build System Changes

**Before**: Milvus-lite included milvus as a submodule in `thirdparty/milvus` and used its own build system to compile everything.

**After**: Milvus-lite assumes a pre-built milvus exists at `MILVUS_DIR` (default: `~/milvus`) and uses its compiled artifacts directly.

#### CMakeLists.txt Changes

- Removed antlr4-runtime dependency
- Added `MILVUS_DIR` option to specify the pre-built milvus location
- Link to milvus's compiled libraries:
  - `libplan_parser_so.a` - Plan parser from Go code
  - Proto libraries from milvus-proto
- Include directories from milvus internal/core and output

### 2. Parser Replacement

**Before**: Used antlr4-based parser (`src/parser/Plan.g4` and generated code in `src/parser/antlr/`)

**After**: Uses `plan-parser-so` from milvus, which is a Go shared library with C wrapper.

#### Files Removed
- `src/parser/Plan.g4`
- `src/parser/antlr/*`
- `src/parser/utils.h`

#### Files Modified
- `src/parser/parser.cc` - Now wraps `libplan_parser_so.a`
- `src/parser/parser.h` - Simplified interface

### 3. Proto Files

Milvus-lite now uses proto files from `milvus-proto` submodule (updated to match milvus master):
- Common protos from `milvus/proto/v2/`
- Schema, milvus, segcore, plan protos

### 4. Removed Files

- `thirdparty/milvus` submodule
- `thirdparty/milvus.patch`
- `thirdparty/knowhere.patch`
- `thirdparty/knowhere-android.patch`
- `cmake/Findantlr4-runtime.cmake`

---

## Critical Issues Encountered and Solutions

### Issue 1: Insert Only Adding 1 Row (Instead of Expected Count)

**Symptom**: When inserting multiple rows, only the first row was being inserted successfully. Server logs showed:
```
unexpected new field in growing segment 0, field id 0
```

**Root Cause**:
The segcore collection was created with a filtered schema that excludes system fields (RowID field_id=0, Timestamp field_id=1). However, the `Insert()` function was passing the complete `InsertRecord` proto to segcore, which included these system fields. When segcore encountered field_id=0, it triggered an assertion failure because the field wasn't in its schema.

**Solution** (`src/segcore_wrapper.cpp`):
Filter out system fields from the InsertRecord before passing to segcore:

```cpp
// Remove system fields from InsertRecord before passing to segcore
// (segcore collection schema doesn't include system fields)
::milvus::proto::segcore::InsertRecord filtered_record;
filtered_record.set_num_rows(r.num_rows());
for (const auto& field_data : r.fields_data()) {
    if (field_data.field_id() >= kStartOfUserFieldId) {
        filtered_record.add_fields_data()->CopyFrom(field_data);
    }
}
auto filtered_proto = filtered_record.SerializeAsString();
```

**Key Constants**:
- `kRowIdField = 0`
- `kTimeStampField = 1`
- `kStartOfUserFieldId = 100`

### Issue 2: Python Package Import Error

**Symptom**: `NameError: name 'DistributionNotFound' is not defined`

**Root Cause**: The code imported `PackageNotFoundError` from `importlib.metadata` but used `DistributionNotFound` in the exception handler.

**Solution** (`python/src/milvus_lite/__init__.py`):
```python
with suppress(PackageNotFoundError):  # was: DistributionNotFound
    __version__ = version("milvus_lite")
```

---

## Known Limitations

### Dynamic Field Output in Search

When searching with dynamic fields in `output_fields`, the search may fail with "Unexpected error in RPC handling". This appears to be related to the `$meta` field handling.

**Workaround**: For collections with dynamic fields:
- Don't request dynamic field names directly in `output_fields`
- Use only schema-defined field names in `output_fields`

**Status**: The core happy path (create, insert, index, search without dynamic output) works correctly in both standalone and embedded modes.

---

## Verification Tests

The following test scenarios pass:

1. **Simple embedded test** (`test_embedded_simple.py`):
   - Create collection with dimension
   - Insert 3 rows
   - Search with output_fields=["id"]
   - Query all rows
   - PASSED

2. **Non-dynamic embedded test** (`test_embedded_nodyn.py`):
   - Create collection with explicit schema (no dynamic fields)
   - Insert 10 rows with VARCHAR field
   - Search with output_fields=["id", "category"]
   - PASSED

3. **Standalone mode tests**:
   - Basic CRUD operations
   - Text match search
   - BM25 full-text search
   - All PASSED

---

## Build Instructions

```bash
# Ensure milvus is built at ~/milvus
cd ~/milvus
./compile.sh compile-no-ut

# Build milvus-lite
cd ~/milvus-lite
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DMILVUS_DIR=$HOME/milvus
make -j$(nproc)
```

The built binary will be at `build/lib/milvus`.

---

## Runtime Environment

Required environment variables for running:
```bash
export LD_LIBRARY_PATH=/path/to/milvus/cmake_build/lib:/path/to/milvus/internal/core/output/lib
export BIN_PATH=/path/to/milvus-lite/build/lib  # For embedded mode
```
