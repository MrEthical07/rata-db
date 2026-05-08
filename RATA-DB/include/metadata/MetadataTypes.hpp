#pragma once

#include "document/Value.hpp"
#include "schema/Schema.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace rata::metadata {

struct CollectionMetadata {
    std::string collectionName;
    std::string collectionFile;
    std::uint32_t pageCount = 0;
    std::uint64_t creationTimestamp = 0;
};

struct SchemaMetadataField {
    std::string fieldName;
    document::ValueType fieldType = document::ValueType::STRING;
    bool required = false;
};

struct SchemaMetadata {
    std::string collectionName;
    schema::SchemaMode schemaMode = schema::SchemaMode::FLEXIBLE;
    std::vector<SchemaMetadataField> schemaFields;
};

struct IndexMetadata {
    std::string collectionName;
    std::string indexedField;
    std::string indexFile;
};

} // namespace rata::metadata
