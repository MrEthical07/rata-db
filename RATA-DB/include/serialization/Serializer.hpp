#pragma once

#include "document/Document.hpp"
#include "serialization/BinaryBuffer.hpp"

namespace rata::serialization {

class Serializer {
public:
    BinaryBuffer serializeDocument(const document::Document& document) const;

private:
    void serializeMetadata(const document::DocumentMetadata& metadata, BinaryBuffer& buffer) const;
    void serializeValue(const document::Value& value, BinaryBuffer& buffer) const;
};

} // namespace rata::serialization
