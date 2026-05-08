#include "serialization/Serializer.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace rata::serialization {

BinaryBuffer Serializer::serializeDocument(const document::Document& document) const {
    BinaryBuffer payload;
    serializeMetadata(document.getMetadata(), payload);

    const auto& fields = document.getFields();
    std::vector<std::string> fieldNames;
    fieldNames.reserve(fields.size());
    for (const auto& entry : fields) {
        fieldNames.push_back(entry.first);
    }
    std::sort(fieldNames.begin(), fieldNames.end());

    payload.writeUint32(static_cast<std::uint32_t>(fieldNames.size()));
    for (const auto& name : fieldNames) {
        payload.writeString(name);
        const auto& value = fields.at(name);
        payload.writeUint8(static_cast<std::uint8_t>(value.getType()));
        serializeValue(value, payload);
    }

    BinaryBuffer buffer;
    buffer.writeUint32(static_cast<std::uint32_t>(payload.size()));
    buffer.writeBytes(payload.getData());
    return buffer;
}

void Serializer::serializeMetadata(const document::DocumentMetadata& metadata, BinaryBuffer& buffer) const {
    buffer.writeString(metadata.documentId);
    buffer.writeUint64(metadata.version);
    buffer.writeBool(metadata.isDeleted);
    buffer.writeUint64(metadata.createdAt);
    buffer.writeUint64(metadata.updatedAt);
}

void Serializer::serializeValue(const document::Value& value, BinaryBuffer& buffer) const {
    switch (value.getType()) {
        case document::ValueType::INT:
            buffer.writeInt(value.asInt());
            return;
        case document::ValueType::DOUBLE:
            buffer.writeDouble(value.asDouble());
            return;
        case document::ValueType::BOOL:
            buffer.writeBool(value.asBool());
            return;
        case document::ValueType::STRING:
            buffer.writeString(value.asString());
            return;
        default:
            break;
    }

    throw std::runtime_error("Unsupported Value type.");
}

} // namespace rata::serialization
