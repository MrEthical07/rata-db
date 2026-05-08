#include "document/Document.hpp"
#include "document/DocumentMetadata.hpp"
#include "document/Value.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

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

int runDocumentTests() {
    TestContext context;

    rata::document::Value intValue(42);
    rata::document::Value doubleValue(3.5);
    rata::document::Value boolValue(true);
    rata::document::Value stringValue(std::string("hello"));
    rata::document::Value cStringValue("world");

    expectTrue(context, intValue.isInt(), "Value should be int");
    expectTrue(context, doubleValue.isDouble(), "Value should be double");
    expectTrue(context, boolValue.isBool(), "Value should be bool");
    expectTrue(context, stringValue.isString(), "Value should be string");
    expectTrue(context, cStringValue.isString(), "Value should accept const char*");

    expectTrue(context, intValue.asInt() == 42, "Value::asInt returns correct value");
    expectTrue(context, doubleValue.asDouble() == 3.5, "Value::asDouble returns correct value");
    expectTrue(context, boolValue.asBool(), "Value::asBool returns correct value");
    expectTrue(context, stringValue.asString() == "hello", "Value::asString returns correct value");

    expectThrow(context, [&]() { intValue.asString(); }, "Invalid type access should throw");
    expectThrow(context, [&]() { stringValue.asInt(); }, "Invalid type access should throw");

    expectTrue(context, rata::document::Value(5) == rata::document::Value(5), "Value equality works for int");
    expectTrue(context, rata::document::Value("a") != rata::document::Value("b"), "Value inequality works for string");

    rata::document::Document doc;
    doc.setField("id", rata::document::Value(1));
    doc.setField("name", rata::document::Value("rata"));

    expectTrue(context, doc.hasField("id"), "Document hasField detects existing field");
    expectTrue(context, doc.getField("id").asInt() == 1, "Document getField returns correct value");
    expectTrue(context, doc.fieldCount() == 2, "Document fieldCount reflects fields");

    expectTrue(context, doc.removeField("name"), "Document removeField removes field");
    expectTrue(context, !doc.hasField("name"), "Document removeField updates state");

    expectThrow(context, [&]() { doc.getField("missing"); }, "Missing field access should throw");

    rata::document::DocumentMetadata metadata;
    metadata.documentId = "doc-1";
    metadata.version = 7;
    metadata.isDeleted = false;
    metadata.createdAt = 100;
    metadata.updatedAt = 200;

    doc.setMetadata(metadata);
    const rata::document::DocumentMetadata& storedMetadata = doc.getMetadata();

    expectTrue(context, storedMetadata.documentId == "doc-1", "Metadata documentId is stored");
    expectTrue(context, storedMetadata.version == 7, "Metadata version is stored");
    expectTrue(context, storedMetadata.createdAt == 100, "Metadata createdAt is stored");
    expectTrue(context, storedMetadata.updatedAt == 200, "Metadata updatedAt is stored");

    std::cout << "DocumentTests: " << context.passed << " passed, " << context.failed << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
