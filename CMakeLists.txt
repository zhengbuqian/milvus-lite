# Copyright (C) 2019-2024 Zilliz. All rights reserved.
#
# Licensed under the Apache License, Version 2.0 (the "License"); you may not
# use this file except in compliance with the License. You may obtain a copy of
# the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
# WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
# License for the specific language governing permissions and limitations under
# the License

cmake_minimum_required(VERSION 3.20)
project(milvus-lite)

option(ENABLE_UNIT_TESTS "Enable unit tests" ON)
message(STATUS "Enable testing: ${ENABLE_UNIT_TESTS}")

# =============================================================================
# Milvus dependency configuration
# =============================================================================
# MILVUS_DIR must be set to a fully built milvus repository

if(NOT DEFINED MILVUS_DIR)
    set(MILVUS_DIR "$ENV{MILVUS_DIR}")
endif()

if(NOT MILVUS_DIR OR MILVUS_DIR STREQUAL "")
    # Try to auto-detect milvus directory
    if(EXISTS "$ENV{HOME}/milvus/internal/core")
        set(MILVUS_DIR "$ENV{HOME}/milvus")
        message(STATUS "Auto-detected MILVUS_DIR: ${MILVUS_DIR}")
    else()
        message(FATAL_ERROR
            "MILVUS_DIR is not set. Please set it to a fully built milvus repository.\n"
            "Example: cmake -DMILVUS_DIR=/path/to/milvus ..\n"
            "Or: export MILVUS_DIR=/path/to/milvus && cmake ..")
    endif()
endif()

if(NOT EXISTS "${MILVUS_DIR}/internal/core")
    message(FATAL_ERROR
        "MILVUS_DIR does not appear to be a valid milvus repository.\n"
        "Expected to find: ${MILVUS_DIR}/internal/core")
endif()

set(MILVUS_CORE_DIR "${MILVUS_DIR}/internal/core")
set(MILVUS_OUTPUT_DIR "${MILVUS_CORE_DIR}/output")
set(MILVUS_BUILD_DIR "${MILVUS_DIR}/cmake_build")

# Check that milvus is built
if(NOT EXISTS "${MILVUS_OUTPUT_DIR}/lib/libmilvus_core.so")
    message(FATAL_ERROR
        "Milvus does not appear to be built. Expected to find:\n"
        "${MILVUS_OUTPUT_DIR}/lib/libmilvus_core.so\n"
        "Please build milvus first using: cd ${MILVUS_DIR} && ./compile.sh compile-no-ut")
endif()

if(NOT EXISTS "${MILVUS_OUTPUT_DIR}/lib/libmilvus-planparser.so")
    message(FATAL_ERROR
        "Plan parser not found. Expected to find:\n"
        "${MILVUS_OUTPUT_DIR}/lib/libmilvus-planparser.so\n"
        "Please build milvus first using: cd ${MILVUS_DIR} && make plan-parser-so")
endif()

message(STATUS "Using milvus from: ${MILVUS_DIR}")

# =============================================================================
# C++ Standard and Compiler settings
# =============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS "-g -Wall -fPIC ${CMAKE_CXX_FLAGS}")
else()
    set(CMAKE_CXX_FLAGS "-O3 -Wall -fPIC ${CMAKE_CXX_FLAGS}")
endif()

if(LINUX)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif()

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0)
endif()

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(CMAKE_LITE_BUILD_TYPE STREQUAL "SHARED")
    set(LITE_BUILD_TYPE "SHARED")
else()
    set(LITE_BUILD_TYPE "STATIC")
endif()

# =============================================================================
# Include directories from milvus
# =============================================================================
include_directories(${MILVUS_CORE_DIR}/src)
include_directories(${MILVUS_CORE_DIR}/src/thirdparty)
include_directories(${MILVUS_CORE_DIR}/thirdparty)
include_directories(${MILVUS_OUTPUT_DIR}/include)
include_directories(${MILVUS_CORE_DIR}/src/pb)  # For pre-generated .pb.h files

# Read include directories from CMakeCache.txt
if(EXISTS "${MILVUS_BUILD_DIR}/CMakeCache.txt")
    file(STRINGS "${MILVUS_BUILD_DIR}/CMakeCache.txt" CACHE_LINES)
    foreach(LINE ${CACHE_LINES})
        if(LINE MATCHES "^KNOWHERE_INCLUDE_DIR:INTERNAL=(.+)$")
            set(KNOWHERE_INCLUDE_DIR "${CMAKE_MATCH_1}")
        elseif(LINE MATCHES "^SIMDJSON_INCLUDE_DIR:INTERNAL=(.+)$")
            set(SIMDJSON_INCLUDE_DIR "${CMAKE_MATCH_1}")
        elseif(LINE MATCHES "^TANTIVY_INCLUDE_DIR:INTERNAL=(.+)$")
            set(TANTIVY_INCLUDE_DIR "${CMAKE_MATCH_1}")
        elseif(LINE MATCHES "^MILVUS_COMMON_INCLUDE_DIR:INTERNAL=(.+)$")
            set(MILVUS_COMMON_INCLUDE_DIR "${CMAKE_MATCH_1}")
        elseif(LINE MATCHES "^MILVUS_STORAGE_INCLUDE_DIR:INTERNAL=(.+)$")
            set(MILVUS_STORAGE_INCLUDE_DIR "${CMAKE_MATCH_1}")
        endif()
    endforeach()

    if(KNOWHERE_INCLUDE_DIR)
        include_directories(${KNOWHERE_INCLUDE_DIR})
        message(STATUS "KNOWHERE_INCLUDE_DIR: ${KNOWHERE_INCLUDE_DIR}")
    endif()
    if(SIMDJSON_INCLUDE_DIR)
        include_directories(${SIMDJSON_INCLUDE_DIR})
        message(STATUS "SIMDJSON_INCLUDE_DIR: ${SIMDJSON_INCLUDE_DIR}")
    endif()
    if(TANTIVY_INCLUDE_DIR)
        string(REPLACE ";" " " TANTIVY_INCLUDE_DIRS "${TANTIVY_INCLUDE_DIR}")
        separate_arguments(TANTIVY_INCLUDE_LIST UNIX_COMMAND "${TANTIVY_INCLUDE_DIRS}")
        foreach(DIR ${TANTIVY_INCLUDE_LIST})
            include_directories(${DIR})
        endforeach()
        message(STATUS "TANTIVY_INCLUDE_DIR: ${TANTIVY_INCLUDE_DIR}")
    endif()
    if(MILVUS_COMMON_INCLUDE_DIR)
        include_directories(${MILVUS_COMMON_INCLUDE_DIR})
        message(STATUS "MILVUS_COMMON_INCLUDE_DIR: ${MILVUS_COMMON_INCLUDE_DIR}")
    endif()
    if(MILVUS_STORAGE_INCLUDE_DIR)
        include_directories(${MILVUS_STORAGE_INCLUDE_DIR})
        message(STATUS "MILVUS_STORAGE_INCLUDE_DIR: ${MILVUS_STORAGE_INCLUDE_DIR}")
    endif()
endif()

# Load conan configuration from milvus build if available
if(EXISTS "${MILVUS_BUILD_DIR}/conan/conanbuildinfo.cmake")
    include("${MILVUS_BUILD_DIR}/conan/conanbuildinfo.cmake")
    conan_basic_setup(TARGETS NO_OUTPUT_DIRS)
    include_directories(${CONAN_INCLUDE_DIRS})
endif()

# =============================================================================
# Link directories
# =============================================================================
link_directories(${MILVUS_OUTPUT_DIR}/lib)
link_directories(${MILVUS_BUILD_DIR}/lib)
if(CONAN_LIB_DIRS)
    link_directories(${CONAN_LIB_DIRS})
endif()

# =============================================================================
# Find required packages (from conan or system)
# =============================================================================
list(APPEND CMAKE_MODULE_PATH ${CMAKE_BINARY_DIR}/ ${MILVUS_BUILD_DIR}/ ${MILVUS_BUILD_DIR}/conan/)

# Find protoc executable from conan
file(GLOB PROTOC_PATHS "$ENV{HOME}/.conan/data/protobuf/3.21.4/_/_/package/*/bin/protoc")
if(PROTOC_PATHS)
    list(GET PROTOC_PATHS 0 Protobuf_PROTOC_EXECUTABLE)
    set(Protobuf_PROTOC_EXECUTABLE ${Protobuf_PROTOC_EXECUTABLE} CACHE STRING "Protobuf compiler")
    message(STATUS "Found protoc: ${Protobuf_PROTOC_EXECUTABLE}")
endif()

find_package(Protobuf REQUIRED)
find_package(gRPC REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(roaring REQUIRED)
find_package(TBB REQUIRED)
find_package(Arrow REQUIRED)

# Find SQLiteCpp (not in milvus conan, search in user's conan cache)
find_library(SQLITECPP_LIBRARY NAMES SQLiteCpp
    PATHS
    $ENV{HOME}/.conan/data/sqlitecpp/*/package/*/lib
    $ENV{HOME}/.conan/data/sqlitecpp/3.3.1/_/_/package/*/lib
    /usr/local/lib
    /usr/lib
    PATH_SUFFIXES lib
)

find_path(SQLITECPP_INCLUDE_DIR SQLiteCpp/Database.h
    PATHS
    $ENV{HOME}/.conan/data/sqlitecpp/*/package/*/include
    $ENV{HOME}/.conan/data/sqlitecpp/3.3.1/_/_/package/*/include
    /usr/local/include
    /usr/include
)

if(SQLITECPP_LIBRARY AND SQLITECPP_INCLUDE_DIR)
    message(STATUS "Found SQLiteCpp: ${SQLITECPP_LIBRARY}")
    message(STATUS "SQLiteCpp include: ${SQLITECPP_INCLUDE_DIR}")
    include_directories(${SQLITECPP_INCLUDE_DIR})
else()
    message(FATAL_ERROR "SQLiteCpp not found. Please install it via: conan install sqlitecpp/3.3.1@")
endif()

# Find SQLite3 (SQLiteCpp dependency) - must use conan version with column_metadata
# Package 2127783e18b8d9845e0992adb0eae0e52c4ee834 has enable_column_metadata=True
set(SQLITE3_LIBRARY "$ENV{HOME}/.conan/data/sqlite3/3.45.0/_/_/package/2127783e18b8d9845e0992adb0eae0e52c4ee834/lib/libsqlite3.a")
if(NOT EXISTS "${SQLITE3_LIBRARY}")
    find_library(SQLITE3_LIBRARY NAMES sqlite3
        PATHS
        $ENV{HOME}/.conan/data/sqlite3/*/package/*/lib
        NO_DEFAULT_PATH
    )
endif()
message(STATUS "Using SQLite3: ${SQLITE3_LIBRARY}")

set(PROTOBUF_LIBRARIES protobuf::protobuf)
set(ARROW_LIBRARIES arrow::arrow)

include_directories(${Protobuf_INCLUDE_DIRS})
include_directories(${gRPC_INCLUDE_DIRS})
include_directories(${nlohmann_json_INCLUDE_DIRS})
include_directories(${yaml-cpp_INCLUDE_DIRS})
include_directories(${roaring_INCLUDE_DIRS})
include_directories(${TBB_tbb_INCLUDE_DIRS})
include_directories(${arrow_INCLUDE_DIRS})

# =============================================================================
# Proto generation (milvus-lite specific protos only)
# =============================================================================
set(PROTO_DIR "${MILVUS_BUILD_DIR}/thirdparty/milvus-proto/proto")
set(PROTO_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/pb")
file(MAKE_DIRECTORY ${PROTO_BINARY_DIR})

include_directories(${PROTO_BINARY_DIR})

# Generate only the milvus-lite specific protos (for gRPC service)
add_library(milvus_proto STATIC
    "${CMAKE_SOURCE_DIR}/src/proto/milvus.proto"
    "${CMAKE_SOURCE_DIR}/src/proto/msg.proto"
    "${CMAKE_SOURCE_DIR}/src/proto/feder.proto"
    "${CMAKE_SOURCE_DIR}/src/proto/rg.proto"
)

protobuf_generate(
    TARGET milvus_proto
    IMPORT_DIRS "${CMAKE_SOURCE_DIR}/src/proto" "${PROTO_DIR}"
    PROTOC_OUT_DIR "${PROTO_BINARY_DIR}"
)

# Generate gRPC service
add_library(milvus_grpc_service STATIC
    "${CMAKE_SOURCE_DIR}/src/proto/milvus.proto"
)

target_link_libraries(milvus_grpc_service gRPC::grpc++ milvus_proto)

protobuf_generate(
    TARGET milvus_grpc_service
    LANGUAGE grpc
    GENERATE_EXTENSIONS .grpc.pb.h .grpc.pb.cc
    PLUGIN "protoc-gen-grpc=\$<TARGET_FILE:gRPC::grpc_cpp_plugin>"
    IMPORT_DIRS "${CMAKE_SOURCE_DIR}/src/proto" "${PROTO_DIR}"
    PROTOC_OUT_DIR "${PROTO_BINARY_DIR}"
)

# =============================================================================
# Definitions
# =============================================================================
add_definitions(-DMILVUS_LITE)
add_definitions(-DFMT_HEADER_ONLY)
add_definitions(-DHAVE_CPP_STDLIB)

if(APPLE)
    add_definitions("-D_GNU_SOURCE")
    if(DEFINED ENV{HOMEBREW_PREFIX})
        set(OMP_INCLUDE $ENV{HOMEBREW_PREFIX}/opt/libomp/include)
        include_directories($ENV{HOMEBREW_PREFIX}/opt/libomp/include)
        link_directories($ENV{HOMEBREW_PREFIX}/opt/libomp/lib)
    else()
        set(OMP_INCLUDE /opt/homebrew/opt/libomp/include)
        include_directories(/opt/homebrew/opt/libomp/include)
        link_directories(/opt/homebrew/opt/libomp/lib)
    endif()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -lomp")
endif()

# =============================================================================
# Source directories
# =============================================================================
include_directories("${CMAKE_SOURCE_DIR}/src/")
include_directories("${CMAKE_BINARY_DIR}")

# =============================================================================
# milite library
# =============================================================================
add_library(milite ${LITE_BUILD_TYPE}
    ${CMAKE_SOURCE_DIR}/src/parser/parser.cc
    ${CMAKE_SOURCE_DIR}/src/storage/collection_meta.cpp
    ${CMAKE_SOURCE_DIR}/src/storage/collection_data.cpp
    ${CMAKE_SOURCE_DIR}/src/storage/bm25_stats.cpp
    ${CMAKE_SOURCE_DIR}/src/storage/storage.cpp
    ${CMAKE_SOURCE_DIR}/src/timer.cpp
    ${CMAKE_SOURCE_DIR}/src/index.cpp
    ${CMAKE_SOURCE_DIR}/src/milvus_local.cpp
    ${CMAKE_SOURCE_DIR}/src/segcore_wrapper.cpp
    ${CMAKE_SOURCE_DIR}/src/milvus_proxy.cpp
    ${CMAKE_SOURCE_DIR}/src/create_collection_task.cpp
    ${CMAKE_SOURCE_DIR}/src/create_index_task.cpp
    ${CMAKE_SOURCE_DIR}/src/search_task.cpp
    ${CMAKE_SOURCE_DIR}/src/insert_task.cpp
    ${CMAKE_SOURCE_DIR}/src/query_task.cpp
    ${CMAKE_SOURCE_DIR}/src/delete_task.cpp
    ${CMAKE_SOURCE_DIR}/src/upsert_task.cpp
    ${CMAKE_SOURCE_DIR}/src/schema_util.cpp
    ${CMAKE_SOURCE_DIR}/src/re_scorer.cpp
    ${CMAKE_SOURCE_DIR}/src/hybrid_search_task.cpp
    ${CMAKE_SOURCE_DIR}/src/function/function_executor.cpp
    ${CMAKE_SOURCE_DIR}/src/function/bm25_function.cpp
)

# Find folly library
find_library(FOLLY_LIBRARY NAMES folly
    PATHS
    ${MILVUS_OUTPUT_DIR}/lib
    ${MILVUS_BUILD_DIR}/lib
)
if(FOLLY_LIBRARY)
    message(STATUS "Found folly: ${FOLLY_LIBRARY}")
endif()

# Find glog library
find_library(GLOG_LIBRARY NAMES glog
    PATHS
    ${MILVUS_OUTPUT_DIR}/lib
    ${MILVUS_BUILD_DIR}/lib
)
if(GLOG_LIBRARY)
    message(STATUS "Found glog: ${GLOG_LIBRARY}")
endif()

target_link_libraries(milite
    PUBLIC
    milvus_proto
    milvus_core
    milvus-storage
    milvus-common
    ${MILVUS_OUTPUT_DIR}/lib/libmilvus-planparser.so
    ${MILVUS_OUTPUT_DIR}/lib/libmilvus-planparser-cpp.so
    ${FOLLY_LIBRARY}
    ${GLOG_LIBRARY}
    yaml-cpp
    roaring::roaring
    ${SQLITECPP_LIBRARY}
    ${SQLITE3_LIBRARY}
    TBB::tbb
    ${PROTOBUF_LIBRARIES}
    ${ARROW_LIBRARIES}
    pthread
    dl
)

# Workaround for milvus tantivy header missing inline keyword on set_tokenizer_options
# This causes multiple definition errors when included in multiple translation units
target_link_options(milite PUBLIC "LINKER:--allow-multiple-definition")

# =============================================================================
# milvus_service library
# =============================================================================
add_library(milvus_service STATIC
    "${CMAKE_SOURCE_DIR}/src/milvus_service_impl.cpp"
)

target_link_libraries(milvus_service
    PUBLIC
    milvus_grpc_service
)

# =============================================================================
# milvus executable
# =============================================================================
add_executable(milvus src/server.cpp)

target_link_libraries(milvus
    milvus_service
    milite
)

# =============================================================================
# Unit tests
# =============================================================================
if(ENABLE_UNIT_TESTS)
    include(CTest)
    enable_testing()
    add_subdirectory(src/unittest)
endif()

# =============================================================================
# Memory check
# =============================================================================
find_program(MEMORYCHECK_COMMAND NAMES valgrind)
set(MEMORYCHECK_COMMAND_OPTIONS
    "--trace-children=yes --track-origins=yes --leak-check=full --show-leak-kinds=all"
)
