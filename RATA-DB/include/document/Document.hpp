#pragma once

#include "document/DocumentMetadata.hpp"
#include "document/Value.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>

namespace rata::document {

class Document {
public:
    using FieldMap = std::unordered_map<std::string, Value>;

    Document() = default;

    void setField(const std::string& name, const Value& value);
    const Value& getField(const std::string& name) const;
    Value& getField(const std::string& name);
    bool hasField(const std::string& name) const;
    bool removeField(const std::string& name);
    std::size_t fieldCount() const;

    const DocumentMetadata& getMetadata() const;
    void setMetadata(const DocumentMetadata& metadata);

    const FieldMap& getFields() const;

    std::string toString() const;

private:
    FieldMap fields_;
    DocumentMetadata metadata_;
};

} // namespace rata::document
