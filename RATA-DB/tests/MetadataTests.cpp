#include "api/Database.hpp"
#include "metadata/MetadataManager.hpp"
#include "query/Query.hpp"
#include "schema/Schema.hpp"

#include <algorithm>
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

bool containsCollection(const std::vector<std::string>& names, const std::string& target) {
    return std::find(names.begin(), names.end(), target) != names.end();
}

} // namespace

int runMetadataTests() {
    TestContext context;
    const std::string dataDir = "../data";
    const std::string collection = "meta_users";

    api::Database db(dataDir);
    db.open(dataDir);

    try {
        db.dropCollection(collection);
    } catch (const std::exception&) {
    }

    db.createCollection(collection);

    schema::Schema schema(schema::SchemaMode::STRICT);
    schema.addField("name", document::ValueType::STRING, true);
    schema.addField("age", document::ValueType::INT, false);
    db.setSchema(collection, schema);
    db.createIndex(collection, "name");

    document::Document doc;
    doc.setField("name", document::Value("alice"));
    doc.setField("age", document::Value(22));
    db.insert(collection, doc);
    db.close();

    metadata::MetadataManager metadataManager(dataDir);
    metadataManager.loadMetadata();

    expectTrue(context, metadataManager.hasCollectionMetadata(collection),
               "Collection metadata persists");
    expectTrue(context, metadataManager.hasSchemaMetadata(collection),
               "Schema metadata persists");
    expectTrue(context, metadataManager.hasIndexMetadata(collection, "name"),
               "Index metadata persists");

    auto collectionMeta = metadataManager.getCollectionMetadata(collection);
    expectTrue(context, !collectionMeta.collectionFile.empty(), "Collection file path persisted");
    expectTrue(context, collectionMeta.creationTimestamp > 0, "Collection creation timestamp persisted");

    api::Database reopened(dataDir);
    reopened.open(dataDir);

    auto collections = reopened.listCollections();
    expectTrue(context, containsCollection(collections, collection), "Collection registry restored on startup");

    document::Document invalid;
    invalid.setField("age", document::Value(30));
    expectThrow(context, [&]() { reopened.insert(collection, invalid); },
                "Schema restored on startup and validates inserts");

    auto persistedIndexes = reopened.getIndexMetadata(collection);
    expectTrue(context, persistedIndexes.size() == 1, "Index registry restored on startup");

    query::Query query;
    query.where("name", query::Operator::EQUALS, document::Value("alice"));
    auto explain = reopened.explain(collection, query);
    expectTrue(context, explain.usedIndex, "Explain observes restored index metadata");

    reopened.dropCollection(collection);
    reopened.close();

    std::cout << "MetadataTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
