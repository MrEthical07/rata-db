#include "api/Database.hpp"
#include "schema/Schema.hpp"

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

template <typename Func>
void expectNoThrow(TestContext& context, Func&& func, const std::string& message) {
    try {
        func();
        ++context.passed;
    } catch (const std::exception& ex) {
        ++context.failed;
        std::cout << "[FAIL] " << message << " (" << ex.what() << ")" << std::endl;
    }
}

} // namespace

int runSchemaTests() {
    TestContext context;
    const std::string dataDir = "../data";
    const std::string collection = "schema_users";

    api::Database db(dataDir);
    db.open(dataDir);

    try {
        db.dropCollection(collection);
    } catch (const std::exception&) {
    }

    db.createCollection(collection);

    schema::Schema strictSchema(schema::SchemaMode::STRICT);
    strictSchema.addField("name", document::ValueType::STRING, true);
    strictSchema.addField("age", document::ValueType::INT, true);
    db.setSchema(collection, strictSchema);

    document::Document strictValid;
    strictValid.setField("name", document::Value("alice"));
    strictValid.setField("age", document::Value(25));
    expectNoThrow(context, [&]() { db.insert(collection, strictValid); }, "STRICT accepts valid document");

    document::Document strictMissingRequired;
    strictMissingRequired.setField("name", document::Value("bob"));
    expectThrow(context, [&]() { db.insert(collection, strictMissingRequired); },
                "STRICT rejects missing required field");

    document::Document strictInvalidType;
    strictInvalidType.setField("name", document::Value("bob"));
    strictInvalidType.setField("age", document::Value("25"));
    expectThrow(context, [&]() { db.insert(collection, strictInvalidType); },
                "STRICT rejects invalid field type");

    document::Document strictUnknownField;
    strictUnknownField.setField("name", document::Value("carol"));
    strictUnknownField.setField("age", document::Value(33));
    strictUnknownField.setField("extra", document::Value(true));
    expectThrow(context, [&]() { db.insert(collection, strictUnknownField); },
                "STRICT rejects unknown fields");

    schema::Schema flexibleSchema(schema::SchemaMode::FLEXIBLE);
    flexibleSchema.addField("requiredName", document::ValueType::STRING, true);
    db.setSchema(collection, flexibleSchema);

    document::Document flexibleAnyShape;
    flexibleAnyShape.setField("random", document::Value(42));
    flexibleAnyShape.setField("another", document::Value(false));
    expectNoThrow(context, [&]() { db.insert(collection, flexibleAnyShape); },
                 "FLEXIBLE accepts arbitrary fields");

    schema::Schema hybridSchema(schema::SchemaMode::HYBRID);
    hybridSchema.addField("name", document::ValueType::STRING, true);
    hybridSchema.addField("age", document::ValueType::INT, false);
    db.setSchema(collection, hybridSchema);

    document::Document hybridValidWithExtra;
    hybridValidWithExtra.setField("name", document::Value("dave"));
    hybridValidWithExtra.setField("age", document::Value(18));
    hybridValidWithExtra.setField("city", document::Value("Delhi"));
    expectNoThrow(context, [&]() { db.insert(collection, hybridValidWithExtra); },
                 "HYBRID accepts extra fields");

    document::Document hybridMissingRequired;
    hybridMissingRequired.setField("age", document::Value(30));
    expectThrow(context, [&]() { db.insert(collection, hybridMissingRequired); },
                "HYBRID rejects missing required field");

    document::Document hybridKnownTypeMismatch;
    hybridKnownTypeMismatch.setField("name", document::Value("eve"));
    hybridKnownTypeMismatch.setField("age", document::Value("30"));
    expectThrow(context, [&]() { db.insert(collection, hybridKnownTypeMismatch); },
                "HYBRID rejects known-field type mismatch");

    db.dropCollection(collection);
    db.close();

    std::cout << "SchemaTests: " << context.passed << " passed, " << context.failed << " failed."
              << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
