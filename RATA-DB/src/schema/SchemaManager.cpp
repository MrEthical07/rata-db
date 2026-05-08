#include "schema/SchemaManager.hpp"

#include <stdexcept>

namespace rata::schema {

void SchemaManager::setSchema(const std::string& collection, const Schema& schema) {
    if (collection.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }
    schemas_[collection] = schema;
}

const Schema& SchemaManager::getSchema(const std::string& collection) const {
    auto it = schemas_.find(collection);
    if (it == schemas_.end()) {
        throw std::runtime_error("Schema not found for collection: " + collection);
    }
    return it->second;
}

bool SchemaManager::hasSchema(const std::string& collection) const {
    return schemas_.find(collection) != schemas_.end();
}

void SchemaManager::removeSchema(const std::string& collection) {
    schemas_.erase(collection);
}

void SchemaManager::clear() {
    schemas_.clear();
}

void SchemaManager::validateDocument(const std::string& collection,
                                     const document::Document& document) const {
    if (!hasSchema(collection)) {
        return;
    }

    const Schema& schema = getSchema(collection);
    const SchemaMode mode = schema.getMode();
    if (mode == SchemaMode::FLEXIBLE) {
        return;
    }

    for (const auto& entry : schema.getFields()) {
        const SchemaField& field = entry.second;
        if (field.required && !document.hasField(field.name)) {
            throw std::runtime_error("Missing required field: " + field.name);
        }

        if (document.hasField(field.name) && !matchesType(document.getField(field.name), field.type)) {
            throw std::runtime_error("Type mismatch for field: " + field.name);
        }
    }

    if (mode == SchemaMode::STRICT) {
        for (const auto& entry : document.getFields()) {
            if (!schema.hasField(entry.first)) {
                throw std::runtime_error("Unknown field not allowed in STRICT mode: " + entry.first);
            }
        }
    }
}

bool SchemaManager::matchesType(const document::Value& value, document::ValueType expectedType) const {
    return value.getType() == expectedType;
}

} // namespace rata::schema
