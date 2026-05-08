#pragma once

#include "document/Value.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>

namespace rata::schema {

enum class SchemaMode : std::uint8_t {
    FLEXIBLE = 0,
    STRICT = 1,
    HYBRID = 2
};

struct SchemaField {
    std::string name;
    document::ValueType type = document::ValueType::STRING;
    bool required = false;
};

class Schema {
public:
    explicit Schema(SchemaMode mode = SchemaMode::FLEXIBLE);

    void setMode(SchemaMode mode);
    SchemaMode getMode() const;

    void addField(const std::string& name, document::ValueType type, bool required);
    bool hasField(const std::string& name) const;
    const SchemaField& getField(const std::string& name) const;
    const std::unordered_map<std::string, SchemaField>& getFields() const;

private:
    SchemaMode mode_;
    std::unordered_map<std::string, SchemaField> fields_;
};

} // namespace rata::schema
