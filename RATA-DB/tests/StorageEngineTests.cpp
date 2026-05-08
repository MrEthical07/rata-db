#include "document/Document.hpp"
#include "storage/RecordLocation.hpp"
#include "storage/StorageEngine.hpp"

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

bool documentsEqualByFields(const document::Document& left, const document::Document& right) {
    if (left.fieldCount() != right.fieldCount()) {
        return false;
    }

    const auto& leftFields = left.getFields();
    for (const auto& entry : leftFields) {
        if (!right.hasField(entry.first)) {
            return false;
        }
        if (!(right.getField(entry.first) == entry.second)) {
            return false;
        }
    }

    return true;
}

} // namespace

int runStorageEngineTests() {
    TestContext context;
    const std::string dataDir = "../data";

    storage::StorageEngine engine(dataDir);

    const std::string collectionName = "engine_users";
    const std::string persistCollection = "engine_persist";

    engine.createCollection(collectionName);
    expectTrue(context, engine.collectionExists(collectionName), "Collection exists after create");

    document::Document doc;
    doc.setField("name", document::Value("rata"));
    doc.setField("count", document::Value(10));

    document::DocumentMetadata metadata;
    metadata.documentId = "doc-1";
    metadata.version = 1;
    metadata.createdAt = 100;
    metadata.updatedAt = 200;
    doc.setMetadata(metadata);

    storage::RecordLocation location = engine.insertDocument(collectionName, doc);
    document::Document fetched = engine.getDocument(collectionName, location);
    expectTrue(context, documentsEqualByFields(doc, fetched), "Fetched document fields match inserted");
    expectTrue(context, fetched.getMetadata().documentId == "doc-1", "Inserted metadata preserves document id");
    expectTrue(context, fetched.getMetadata().version == 1, "Inserted metadata has version 1");

    document::Document updated;
    updated.setField("name", document::Value("rata-updated"));
    updated.setField("active", document::Value(true));
    updated.setMetadata(metadata);

    storage::RecordLocation updatedLocation = engine.updateDocument(collectionName, location, updated);
    bool oldLocationInvalid = false;
    bool oldLocationPointsToUpdated = false;
    try {
        document::Document oldLocationDocument = engine.getDocument(collectionName, location);
        oldLocationPointsToUpdated = documentsEqualByFields(updated, oldLocationDocument);
    } catch (const std::exception&) {
        oldLocationInvalid = true;
    }
    expectTrue(context, oldLocationInvalid || oldLocationPointsToUpdated,
               "Old location is invalid or now points to updated record");
    document::Document updatedFetched = engine.getDocument(collectionName, updatedLocation);
    expectTrue(context, documentsEqualByFields(updated, updatedFetched), "Updated document fields fetch correctly");
    expectTrue(context, updatedFetched.getMetadata().documentId == fetched.getMetadata().documentId,
               "Updated document keeps document id");
    expectTrue(context, updatedFetched.getMetadata().version == 2, "Update increments version");

    engine.deleteDocument(collectionName, updatedLocation);
    expectThrow(context, [&]() { engine.getDocument(collectionName, updatedLocation); },
                "Deleted record access throws");

    expectThrow(context, [&]() { engine.getDocument(collectionName, storage::RecordLocation{99, 0}); },
                "Invalid page access throws");

    engine.createCollection(persistCollection);
    document::Document persistDoc;
    persistDoc.setField("name", document::Value("persist"));
    persistDoc.setMetadata(metadata);
    storage::RecordLocation persistLocation = engine.insertDocument(persistCollection, persistDoc);

    storage::StorageEngine reloaded(dataDir);
    document::Document reloadedDoc = reloaded.getDocument(persistCollection, persistLocation);
    expectTrue(context, documentsEqualByFields(persistDoc, reloadedDoc), "Persistence across reload fields work");
    expectTrue(context, reloadedDoc.getMetadata().documentId == "doc-1",
               "Persistence across reload keeps metadata id");

    engine.dropCollection(collectionName);
    engine.dropCollection(persistCollection);
    expectTrue(context, !engine.collectionExists(collectionName), "Collection removed after drop");

    std::cout << "StorageEngineTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
