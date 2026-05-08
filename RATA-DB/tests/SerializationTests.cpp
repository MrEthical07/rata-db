#include "document/Document.hpp"
#include "document/DocumentMetadata.hpp"
#include "document/Value.hpp"
#include "serialization/BinaryBuffer.hpp"
#include "serialization/Deserializer.hpp"
#include "serialization/Serializer.hpp"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace rata::tests {

namespace {

struct TestContext {
    int passed = 0;
    int failed = 0;
};

void expectTrue(TestContext& context, bool condition, const std::string& message) {
    if (condition) {
        ++context.passed;
    } else {
        ++context.failed;
        std::cout << "[FAIL] " << message << std::endl;
    }
}

template <typename Func>
void expectThrow(TestContext& context, Func&& func, const std::string& message) {
    try {
        func();
        ++context.failed;
        std::cout << "[FAIL] " << message << " (no exception)" << std::endl;
    } catch (const std::exception&) {
        ++context.passed;
    }
}

} // namespace

int runSerializationTests() {
    TestContext context;

    serialization::BinaryBuffer buffer;
    buffer.writeUint8(7);
    buffer.writeUint32(1200);
    buffer.writeUint64(9000000000ULL);
    buffer.writeInt(-42);
    buffer.writeDouble(2.25);
    buffer.writeBool(true);
    buffer.writeString("hello");
    buffer.resetCursor();

    expectTrue(context, buffer.readUint8() == 7, "BinaryBuffer readUint8 works");
    expectTrue(context, buffer.readUint32() == 1200U, "BinaryBuffer readUint32 works");
    expectTrue(context, buffer.readUint64() == 9000000000ULL, "BinaryBuffer readUint64 works");
    expectTrue(context, buffer.readInt() == -42, "BinaryBuffer readInt works");
    expectTrue(context, buffer.readDouble() == 2.25, "BinaryBuffer readDouble works");
    expectTrue(context, buffer.readBool(), "BinaryBuffer readBool works");
    expectTrue(context, buffer.readString() == "hello", "BinaryBuffer readString works");

    serialization::BinaryBuffer cursorBuffer;
    cursorBuffer.writeUint8(1);
    cursorBuffer.writeUint8(2);
    cursorBuffer.setCursor(1);
    expectTrue(context, cursorBuffer.readUint8() == 2, "BinaryBuffer setCursor moves correctly");
    expectThrow(context, [&]() { cursorBuffer.setCursor(3); }, "BinaryBuffer setCursor out of range throws");

    serialization::BinaryBuffer empty;
    expectThrow(context, [&]() { empty.readUint32(); }, "BinaryBuffer invalid read throws");

    serialization::BinaryBuffer boolBuffer;
    boolBuffer.writeUint8(2);
    boolBuffer.resetCursor();
    expectThrow(context, [&]() { boolBuffer.readBool(); }, "BinaryBuffer invalid bool throws");

    document::Document document;
    document.setField("count", document::Value(5));
    document.setField("name", document::Value("rata"));
    document.setField("enabled", document::Value(true));

    document::DocumentMetadata metadata;
    metadata.documentId = "doc-42";
    metadata.version = 3;
    metadata.isDeleted = false;
    metadata.createdAt = 111;
    metadata.updatedAt = 222;
    document.setMetadata(metadata);

    serialization::Serializer serializer;
    serialization::Deserializer deserializer;

    auto serialized = serializer.serializeDocument(document);
    auto decoded = deserializer.deserializeDocument(serialized);

    expectTrue(context, decoded.fieldCount() == 3, "Deserialized document field count matches");
    expectTrue(context, decoded.getField("count").asInt() == 5, "Deserialized int value matches");
    expectTrue(context, decoded.getField("name").asString() == "rata", "Deserialized string value matches");
    expectTrue(context, decoded.getField("enabled").asBool(), "Deserialized bool value matches");

    const auto& decodedMetadata = decoded.getMetadata();
    expectTrue(context, decodedMetadata.documentId == "doc-42", "Metadata documentId matches");
    expectTrue(context, decodedMetadata.version == 3, "Metadata version matches");
    expectTrue(context, decodedMetadata.createdAt == 111, "Metadata createdAt matches");
    expectTrue(context, decodedMetadata.updatedAt == 222, "Metadata updatedAt matches");

    auto serializedAgain = serializer.serializeDocument(document);
    expectTrue(context, serialized.getData() == serializedAgain.getData(), "Serialization is deterministic for same document");

    document::Document orderA;
    orderA.setField("b", document::Value(2));
    orderA.setField("a", document::Value(1));

    document::Document orderB;
    orderB.setField("a", document::Value(1));
    orderB.setField("b", document::Value(2));

    auto bufferA = serializer.serializeDocument(orderA);
    auto bufferB = serializer.serializeDocument(orderB);
    expectTrue(context, bufferA.getData() == bufferB.getData(), "Serialization order is deterministic");

    auto corruptedType = serialized.getData();
    serialization::BinaryBuffer parser = serialized;
    parser.resetCursor();
    parser.readUint32();
    parser.readString();
    parser.readUint64();
    parser.readBool();
    parser.readUint64();
    parser.readUint64();
    parser.readUint32();
    parser.readString();
    auto typeOffset = parser.getCursor();
    expectTrue(context, typeOffset < corruptedType.size(), "Type offset is within bounds");
    if (typeOffset < corruptedType.size()) {
        corruptedType[typeOffset] = 99U;
        serialization::BinaryBuffer corruptedBuffer;
        corruptedBuffer.writeBytes(corruptedType);
        expectThrow(context, [&]() { deserializer.deserializeDocument(corruptedBuffer); }, "Invalid type id throws");
    }

    auto truncated = serialized.getData();
    if (!truncated.empty()) {
        truncated.pop_back();
    }
    serialization::BinaryBuffer truncatedBuffer;
    truncatedBuffer.writeBytes(truncated);
    expectThrow(context, [&]() { deserializer.deserializeDocument(truncatedBuffer); }, "Truncated buffer throws");

    auto badSize = serialized.getData();
    if (badSize.size() >= 4) {
        badSize[0] = 0;
        badSize[1] = 0;
        badSize[2] = 0;
        badSize[3] = 0;
    }
    serialization::BinaryBuffer badSizeBuffer;
    badSizeBuffer.writeBytes(badSize);
    expectThrow(context, [&]() { deserializer.deserializeDocument(badSizeBuffer); }, "Invalid record size throws");

    std::cout << "SerializationTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
