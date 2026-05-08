#pragma once

#include "document/Document.hpp"
#include "schema/Schema.hpp"

#include <string>
#include <unordered_map>

namespace rata::schema {

class SchemaManager {
public:
    void setSchema(const std::string& collection, const Schema& schema);
    const Schema& getSchema(const std::string& collection) const;
    bool hasSchema(const std::string& collection) const;
    void removeSchema(const std::string& collection);
    void clear();
    void validateDocument(const std::string& collection, const document::Document& document) const;

private:
    bool matchesType(const document::Value& value, document::ValueType expectedType) const;

    std::unordered_map<std::string, Schema> schemas_;
};

} // namespace rata::schema
