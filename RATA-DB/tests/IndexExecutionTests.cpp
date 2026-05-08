#include "api/Database.hpp"
#include "disk/DiskManager.hpp"
#include "metadata/MetadataManager.hpp"
#include "query/Query.hpp"

#include <algorithm>
#include <filesystem>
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

void resetDirectory(const std::string& path) {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
    if (ec) {
        throw std::runtime_error("Failed to clean directory: " + path);
    }

    std::filesystem::create_directories(path, ec);
    if (ec) {
        throw std::runtime_error("Failed to create directory: " + path);
    }
}

document::Document makeUser(const std::string& name, int age, bool active) {
    document::Document document;
    document.setField("name", document::Value(name));
    document.setField("age", document::Value(age));
    document.setField("active", document::Value(active));
    return document;
}

std::vector<document::Document> findByName(api::Database& db, const std::string& collection,
                                           const std::string& name) {
    query::Query query;
    query.where("name", query::Operator::EQUALS, document::Value(name));
    return db.find(collection, query);
}

query::ExplainResult explainByName(api::Database& db, const std::string& collection,
                                   const std::string& name) {
    query::Query query;
    query.where("name", query::Operator::EQUALS, document::Value(name));
    return db.explain(collection, query);
}

} // namespace

int runIndexExecutionTests() {
    TestContext context;
    const std::string dataDir = "../data/phase15_index";
    const std::string collection = "index_users";
    const std::string indexFile = dataDir + "/" + collection + "_name.ridx";

    try {
        resetDirectory(dataDir);

        api::Database db(dataDir);
        db.open(dataDir);
        db.createCollection(collection);

        auto aliceOne = db.insert(collection, makeUser("alice", 21, true));
        auto aliceTwo = db.insert(collection, makeUser("alice", 25, false));
        db.insert(collection, makeUser("bob", 30, true));

        auto beforeIndexResults = findByName(db, collection, "alice");
        auto beforeIndexExplain = explainByName(db, collection, "alice");
        expectTrue(context, beforeIndexResults.size() == 2,
                   "Sequential equality query returns expected documents before index");
        expectTrue(context, !beforeIndexExplain.usedIndex,
                   "Explain reports sequential execution before index creation");
        expectTrue(context, beforeIndexExplain.scannedRecords == 3,
                   "Sequential scan metrics are exact before index creation");

        db.createIndex(collection, "name");
        auto afterIndexResults = findByName(db, collection, "alice");
        auto afterIndexExplain = explainByName(db, collection, "alice");
        expectTrue(context, afterIndexResults.size() == 2, "Indexed equality query returns expected documents");
        expectTrue(context, afterIndexExplain.usedIndex,
                   "Explain reports indexed execution for equality query");
        expectTrue(context, afterIndexExplain.scannedRecords == 2,
                   "Indexed execution scans only candidate records");

        query::Query fallbackQuery;
        fallbackQuery.where("age", query::Operator::GREATER_THAN, document::Value(20));
        auto fallbackExplain = db.explain(collection, fallbackQuery);
        expectTrue(context, !fallbackExplain.usedIndex, "Non-indexed condition falls back to sequential scan");
        expectTrue(context, fallbackExplain.scannedRecords == 3,
                   "Sequential fallback scans all records");

        db.insert(collection, makeUser("alice", 40, true));
        auto afterInsertResults = findByName(db, collection, "alice");
        auto afterInsertExplain = explainByName(db, collection, "alice");
        expectTrue(context, afterInsertResults.size() == 3, "Insert synchronizes index entries");
        expectTrue(context, afterInsertExplain.scannedRecords == 3,
                   "Indexed candidates include newly inserted documents");

        auto updatedLocation = db.update(collection, aliceOne, makeUser("carol", 22, true));
        auto aliceAfterUpdate = findByName(db, collection, "alice");
        auto carolAfterUpdate = findByName(db, collection, "carol");
        auto carolExplain = explainByName(db, collection, "carol");
        expectTrue(context, aliceAfterUpdate.size() == 2, "Update removes old value from index");
        expectTrue(context, carolAfterUpdate.size() == 1, "Update inserts new value into index");
        expectTrue(context, carolExplain.usedIndex && carolExplain.scannedRecords == 1,
                   "Updated value is reachable via indexed lookup");

        db.remove(collection, aliceTwo);
        auto aliceAfterDelete = findByName(db, collection, "alice");
        auto aliceAfterDeleteExplain = explainByName(db, collection, "alice");
        expectTrue(context, aliceAfterDelete.size() == 1, "Delete removes stale index entry");
        expectTrue(context, aliceAfterDeleteExplain.scannedRecords == 1,
                   "Index lookup excludes deleted candidates");

        db.close();

        api::Database reopened(dataDir);
        reopened.open(dataDir);
        auto persistedResults = findByName(reopened, collection, "alice");
        auto persistedExplain = explainByName(reopened, collection, "alice");
        expectTrue(context, persistedResults.size() == 1, "Index persistence survives restart");
        expectTrue(context, persistedExplain.usedIndex, "Indexed execution survives restart");
        expectTrue(context, persistedExplain.scannedRecords == 1,
                   "Persisted index keeps accurate candidate counts");
        expectTrue(context, reopened.get(collection, updatedLocation).getField("name").asString() == "carol",
                   "Updated record remains readable after restart");
        reopened.close();

        disk::DiskManager diskManager;
        diskManager.writeBinaryFile(indexFile, {});

        api::Database rebuilt(dataDir);
        rebuilt.open(dataDir);
        auto rebuiltResults = findByName(rebuilt, collection, "alice");
        auto rebuiltExplain = explainByName(rebuilt, collection, "alice");
        expectTrue(context, rebuiltResults.size() == 1, "Index rebuild restores correct lookup results");
        expectTrue(context, rebuiltExplain.usedIndex, "Rebuilt index still drives indexed execution");
        expectTrue(context, rebuiltExplain.scannedRecords == 1,
                   "Rebuilt index restores candidate scan accuracy");

        rebuilt.dropCollection(collection);
        rebuilt.close();

        metadata::MetadataManager metadataManager(dataDir);
        metadataManager.loadMetadata();
        expectTrue(context, !metadataManager.hasCollectionMetadata(collection),
                   "Drop collection removes collection metadata");
        expectTrue(context, !metadataManager.hasIndexMetadata(collection, "name"),
                   "Drop collection removes index metadata");
        expectTrue(context, !std::filesystem::exists(indexFile),
                   "Drop collection removes physical index file");

        expectThrow(context, [&]() { metadataManager.getCollectionMetadata(collection); },
                    "Removed collection metadata is not retrievable");
    } catch (const std::exception& ex) {
        ++context.failed;
        std::cout << "[FAIL] Index execution fatal error: " << ex.what() << std::endl;
    }

    std::cout << "IndexExecutionTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;
    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
