#include "serialization/Deserializer.hpp"

#include <cstdint>
#include <stdexcept>

namespace rata::serialization {

document::Document Deserializer::deserializeDocument(const BinaryBuffer& buffer) const {
    BinaryBuffer reader = buffer;
    reader.resetCursor();

    if (reader.size() < sizeof(std::uint32_t)) {
        throw std::runtime_error("Buffer too small for record size.");
    }

    auto recordSize = reader.readUint32();
    auto expectedSize = reader.size() - sizeof(std::uint32_t);
    if (recordSize != expectedSize) {
        throw std::runtime_error("Record size mismatch.");
    }

    document::Document document;
    auto metadata = deserializeMetadata(reader);
    document.setMetadata(metadata);

    auto fieldCount = reader.readUint32();
    for (std::uint32_t i = 0; i < fieldCount; ++i) {
        auto fieldName = reader.readString();
        auto value = deserializeValue(reader);
        document.setField(fieldName, value);
    }

    if (reader.getCursor() != reader.size()) {
        throw std::runtime_error("Unexpected trailing bytes.");
    }

    return document;
}

document::DocumentMetadata Deserializer::deserializeMetadata(BinaryBuffer& buffer) const {
    document::DocumentMetadata metadata;
    metadata.documentId = buffer.readString();
    metadata.version = buffer.readUint64();
    metadata.isDeleted = buffer.readBool();
    metadata.createdAt = buffer.readUint64();
    metadata.updatedAt = buffer.readUint64();
    return metadata;
}

document::Value Deserializer::deserializeValue(BinaryBuffer& buffer) const {
    auto typeId = buffer.readUint8();

    switch (typeId) {
        case static_cast<std::uint8_t>(document::ValueType::INT):
            return document::Value(buffer.readInt());
        case static_cast<std::uint8_t>(document::ValueType::DOUBLE):
            return document::Value(buffer.readDouble());
        case static_cast<std::uint8_t>(document::ValueType::BOOL):
            return document::Value(buffer.readBool());
        case static_cast<std::uint8_t>(document::ValueType::STRING):
            return document::Value(buffer.readString());
        default:
            break;
    }

    throw std::runtime_error("Unknown value type id.");
}

} // namespace rata::serialization
