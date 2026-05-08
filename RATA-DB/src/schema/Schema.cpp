#include "schema/Schema.hpp"

#include <stdexcept>

namespace rata::schema {

Schema::Schema(SchemaMode mode) : mode_(mode) {}

void Schema::setMode(SchemaMode mode) {
    mode_ = mode;
}

SchemaMode Schema::getMode() const {
    return mode_;
}

void Schema::addField(const std::string& name, document::ValueType type, bool required) {
    if (name.empty()) {
        throw std::invalid_argument("Schema field name cannot be empty.");
    }

    fields_[name] = SchemaField{name, type, required};
}

bool Schema::hasField(const std::string& name) const {
    return fields_.find(name) != fields_.end();
}

const SchemaField& Schema::getField(const std::string& name) const {
    auto it = fields_.find(name);
    if (it == fields_.end()) {
        throw std::out_of_range("Schema field not found: " + name);
    }
    return it->second;
}

const std::unordered_map<std::string, SchemaField>& Schema::getFields() const {
    return fields_;
}

} // namespace rata::schema
