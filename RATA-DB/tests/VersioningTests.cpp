#include "api/Database.hpp"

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

bool containsVersion(const std::vector<versioning::VersionEntry>& versions, std::uint32_t version) {
    for (const auto& entry : versions) {
        if (entry.version == version) {
            return true;
        }
    }
    return false;
}

} // namespace

int runVersioningTests() {
    TestContext context;
    const std::string dataDir = "../data";
    const std::string collection = "version_users";

    api::Database db(dataDir);
    db.open(dataDir);

    try {
        db.dropCollection(collection);
    } catch (const std::exception&) {
    }

    db.createCollection(collection);

    document::Document initial;
    initial.setField("name", document::Value("alice-v1"));
    initial.setField("age", document::Value(22));

    storage::RecordLocation initialLocation = db.insert(collection, initial);
    document::Document insertedDocument = db.get(collection, initialLocation);
    const auto insertedMetadata = insertedDocument.getMetadata();

    expectTrue(context, !insertedMetadata.documentId.empty(), "Insert assigns document id");
    expectTrue(context, insertedMetadata.version == 1, "Insert starts at version 1");

    auto versionsAfterInsert = db.getVersions(collection, insertedMetadata.documentId);
    expectTrue(context, versionsAfterInsert.size() == 1, "Initial history entry created");
    expectTrue(context, containsVersion(versionsAfterInsert, 1), "Version 1 exists after insert");

    document::Document updated;
    updated.setField("name", document::Value("alice-v2"));
    updated.setField("age", document::Value(23));

    storage::RecordLocation updatedLocation = db.update(collection, initialLocation, updated);
    document::Document updatedDocument = db.get(collection, updatedLocation);
    const auto updatedMetadata = updatedDocument.getMetadata();
    expectTrue(context, updatedMetadata.version == 2, "Update increments document version");

    auto versionsAfterUpdate = db.getVersions(collection, insertedMetadata.documentId);
    expectTrue(context, containsVersion(versionsAfterUpdate, 1), "Version 1 remains in history");
    expectTrue(context, containsVersion(versionsAfterUpdate, 2), "Version 2 is tracked in history");

    versioning::VersionEntry v1 = db.getVersion(collection, insertedMetadata.documentId, 1);
    expectTrue(context, v1.document.getField("name").asString() == "alice-v1",
               "Historical version retrieval returns original document");

    db.remove(collection, updatedLocation);
    auto versionsAfterDelete = db.getVersions(collection, insertedMetadata.documentId);
    expectTrue(context, containsVersion(versionsAfterDelete, 1),
               "Deleted document remains retrievable in history");

    document::Document persistInitial;
    persistInitial.setField("name", document::Value("persist-v1"));
    storage::RecordLocation persistLocation = db.insert(collection, persistInitial);
    document::Document persistInserted = db.get(collection, persistLocation);
    std::string persistDocumentId = persistInserted.getMetadata().documentId;

    document::Document persistUpdated;
    persistUpdated.setField("name", document::Value("persist-v2"));
    db.update(collection, persistLocation, persistUpdated);

    db.close();

    api::Database reloaded(dataDir);
    reloaded.open(dataDir);

    auto reloadedVersions = reloaded.getVersions(collection, persistDocumentId);
    expectTrue(context, containsVersion(reloadedVersions, 1), "Version 1 persists after restart");
    expectTrue(context, containsVersion(reloadedVersions, 2), "Version 2 persists after restart");

    versioning::VersionEntry reloadedV1 = reloaded.getVersion(collection, persistDocumentId, 1);
    expectTrue(context, reloadedV1.document.getField("name").asString() == "persist-v1",
               "Previous version content persists after restart");

    expectThrow(context, [&]() { reloaded.getVersion(collection, persistDocumentId, 99); },
                "Requesting unknown version throws");

    reloaded.dropCollection(collection);
    reloaded.close();

    std::cout << "VersioningTests: " << context.passed << " passed, " << context.failed << " failed."
              << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
