#pragma once

#include "document/Document.hpp"
#include "serialization/BinaryBuffer.hpp"

namespace rata::serialization {

class Deserializer {
public:
    document::Document deserializeDocument(const BinaryBuffer& buffer) const;

private:
    document::DocumentMetadata deserializeMetadata(BinaryBuffer& buffer) const;
    document::Value deserializeValue(BinaryBuffer& buffer) const;
};

} // namespace rata::serialization
