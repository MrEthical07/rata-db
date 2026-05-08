cmake_minimum_required(VERSION 3.16)

project(RATA_DB LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(rata_core
    src/api/Database.cpp
    src/document/Document.cpp
    src/document/DocumentMetadata.cpp
    src/document/Value.cpp
    src/serialization/BinaryBuffer.cpp
    src/serialization/Deserializer.cpp
    src/serialization/Serializer.cpp
    src/query/Query.cpp
    src/query/QueryEngine.cpp
    src/storage/CollectionManager.cpp
    src/storage/Page.cpp
    src/storage/PageHeader.cpp
    src/storage/Slot.cpp
    src/storage/StorageEngine.cpp
    src/disk/DiskManager.cpp
    src/disk/FileHeader.cpp
    src/indexing/IndexManager.cpp
    src/schema/Schema.cpp
    src/schema/SchemaManager.cpp
    src/versioning/VersionManager.cpp
    src/metadata/MetadataManager.cpp
    src/utils/Utils.cpp
)

target_include_directories(rata_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(rata_demo
    demo/Demo.cpp
)

target_link_libraries(rata_demo PRIVATE rata_core)

add_executable(rata_tests
    tests/TestMain.cpp
    tests/DocumentTests.cpp
    tests/SerializationTests.cpp
    tests/DiskManagerTests.cpp
    tests/PageTests.cpp
    tests/StorageEngineTests.cpp
    tests/DatabaseApiTests.cpp
    tests/QueryTests.cpp
    tests/SchemaTests.cpp
    tests/VersioningTests.cpp
    tests/MetadataTests.cpp
    tests/ExplainTests.cpp
    tests/IndexExecutionTests.cpp
    tests/StressTests.cpp
    tests/PersistenceValidationTests.cpp
)

target_link_libraries(rata_tests PRIVATE rata_core)
