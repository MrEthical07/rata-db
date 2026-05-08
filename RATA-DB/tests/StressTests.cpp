#include "api/Database.hpp"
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

document::Document makeStressDocument(int id) {
    document::Document document;
    document.setField("id", document::Value(id));
    document.setField("name", document::Value("user-" + std::to_string(id)));
    document.setField("active", document::Value((id % 2) == 0));
    document.setField("score", document::Value(static_cast<double>(id) * 1.25));
    return document;
}

bool hasCollection(const std::vector<std::string>& collections, const std::string& name) {
    return std::find(collections.begin(), collections.end(), name) != collections.end();
}

bool hasVersion(const std::vector<versioning::VersionEntry>& versions, std::uint32_t version) {
    for (const auto& entry : versions) {
        if (entry.version == version) {
            return true;
        }
    }
    return false;
}

} // namespace

int runStressTests() {
    TestContext context;
    const std::string dataDir = "../data/phase13_stress";
    const std::string bulkCollection = "stress_bulk";
    const std::string updateCollection = "stress_updates";
    const std::string deleteCollection = "stress_deletes";
    const std::string historyCollection = "stress_history";
    const std::string restartCollection = "stress_restart";
    const std::string multiA = "stress_multi_a";
    const std::string multiB = "stress_multi_b";
    const std::string multiC = "stress_multi_c";

    try {
        resetDirectory(dataDir);

        api::Database db(dataDir);
        db.open(dataDir);

        // Many document inserts.
        db.createCollection(bulkCollection);
        constexpr int insertCount = 600;
        storage::RecordLocation firstBulkLocation{};
        storage::RecordLocation lastBulkLocation{};
        for (int i = 0; i < insertCount; ++i) {
            auto location = db.insert(bulkCollection, makeStressDocument(i));
            if (i == 0) {
                firstBulkLocation = location;
            }
            if (i == insertCount - 1) {
                lastBulkLocation = location;
            }
        }

        query::Query allQuery;
        auto allDocuments = db.find(bulkCollection, allQuery);
        expectTrue(context, allDocuments.size() == static_cast<std::size_t>(insertCount),
                   "Many inserts persist and remain queryable");

        auto firstBulk = db.get(bulkCollection, firstBulkLocation);
        auto lastBulk = db.get(bulkCollection, lastBulkLocation);
        expectTrue(context, firstBulk.getField("id").asInt() == 0,
                   "First inserted stress document remains readable");
        expectTrue(context, lastBulk.getField("id").asInt() == insertCount - 1,
                   "Last inserted stress document remains readable");

        // Repeated updates.
        db.createCollection(updateCollection);
        document::Document baseUpdate;
        baseUpdate.setField("key", document::Value("stable"));
        baseUpdate.setField("counter", document::Value(0));
        storage::RecordLocation updateLocation = db.insert(updateCollection, baseUpdate);

        constexpr int updateRounds = 50;
        for (int i = 1; i <= updateRounds; ++i) {
            document::Document updated;
            updated.setField("key", document::Value("stable"));
            updated.setField("counter", document::Value(i));
            updateLocation = db.update(updateCollection, updateLocation, updated);
        }

        auto updatedDocument = db.get(updateCollection, updateLocation);
        expectTrue(context, updatedDocument.getField("counter").asInt() == updateRounds,
                   "Repeated updates preserve final state");
        auto updateVersions =
            db.getVersions(updateCollection, updatedDocument.getMetadata().documentId);
        expectTrue(context, updateVersions.size() == static_cast<std::size_t>(updateRounds + 1),
                   "Repeated updates produce a complete version history");

        // Repeated deletes.
        db.createCollection(deleteCollection);
        constexpr int deleteCount = 120;
        std::vector<storage::RecordLocation> deleteLocations;
        deleteLocations.reserve(deleteCount);
        for (int i = 0; i < deleteCount; ++i) {
            deleteLocations.push_back(db.insert(deleteCollection, makeStressDocument(1000 + i)));
        }

        for (int i = 0; i < deleteCount; ++i) {
            if ((i % 2) == 0) {
                db.remove(deleteCollection, deleteLocations[i]);
            }
        }

        for (int i = 0; i < deleteCount; ++i) {
            if ((i % 2) == 0) {
                expectThrow(context, [&]() { db.get(deleteCollection, deleteLocations[i]); },
                            "Deleted stress records are not readable");
            } else {
                auto survivor = db.get(deleteCollection, deleteLocations[i]);
                expectTrue(context, survivor.getField("id").asInt() == 1000 + i,
                           "Non-deleted stress records remain readable");
            }
        }

        // Multiple collection operations.
        db.createCollection(multiA);
        db.createCollection(multiB);
        db.createCollection(multiC);
        db.insert(multiA, makeStressDocument(1));
        db.insert(multiB, makeStressDocument(2));
        db.insert(multiC, makeStressDocument(3));

        auto listBeforeDrop = db.listCollections();
        expectTrue(context, hasCollection(listBeforeDrop, multiA), "Collection A listed");
        expectTrue(context, hasCollection(listBeforeDrop, multiB), "Collection B listed");
        expectTrue(context, hasCollection(listBeforeDrop, multiC), "Collection C listed");

        db.dropCollection(multiB);
        auto listAfterDrop = db.listCollections();
        expectTrue(context, hasCollection(listAfterDrop, multiA), "Collection A survives drop");
        expectTrue(context, !hasCollection(listAfterDrop, multiB), "Dropped collection removed");
        expectTrue(context, hasCollection(listAfterDrop, multiC), "Collection C survives drop");

        // Long version histories.
        db.createCollection(historyCollection);
        document::Document historyDoc;
        historyDoc.setField("item", document::Value("history-anchor"));
        historyDoc.setField("revision", document::Value(0));
        storage::RecordLocation historyLocation = db.insert(historyCollection, historyDoc);

        constexpr int historyDepth = 120;
        for (int i = 1; i <= historyDepth; ++i) {
            document::Document revision;
            revision.setField("item", document::Value("history-anchor"));
            revision.setField("revision", document::Value(i));
            historyLocation = db.update(historyCollection, historyLocation, revision);
        }

        auto latestHistory = db.get(historyCollection, historyLocation);
        const auto historyDocumentId = latestHistory.getMetadata().documentId;
        auto historyVersions = db.getVersions(historyCollection, historyDocumentId);
        expectTrue(context, historyVersions.size() == static_cast<std::size_t>(historyDepth + 1),
                   "Long version history remains intact");
        expectTrue(context, hasVersion(historyVersions, 1), "Version 1 exists in long history");
        expectTrue(context, hasVersion(historyVersions, historyDepth + 1),
                   "Latest version exists in long history");

        // Repeated restart/reload cycles.
        db.createCollection(restartCollection);
        document::Document restartDoc;
        restartDoc.setField("counter", document::Value(0));
        storage::RecordLocation restartLocation = db.insert(restartCollection, restartDoc);
        db.close();

        constexpr int restartCycles = 5;
        for (int cycle = 1; cycle <= restartCycles; ++cycle) {
            db.open(dataDir);
            auto reloaded = db.get(restartCollection, restartLocation);
            const int previousCounter = reloaded.getField("counter").asInt();

            document::Document nextState;
            nextState.setField("counter", document::Value(previousCounter + 1));
            restartLocation = db.update(restartCollection, restartLocation, nextState);

            db.close();
        }

        db.open(dataDir);
        auto finalRestartDocument = db.get(restartCollection, restartLocation);
        expectTrue(context, finalRestartDocument.getField("counter").asInt() == restartCycles,
                   "Repeated reopen cycles keep persistent document state");

        auto restartHistory =
            db.getVersions(restartCollection, finalRestartDocument.getMetadata().documentId);
        expectTrue(context, restartHistory.size() == static_cast<std::size_t>(restartCycles + 1),
                   "Version history remains stable across repeated restarts");
        db.close();
    } catch (const std::exception& ex) {
        ++context.failed;
        std::cout << "[FAIL] Stress test fatal error: " << ex.what() << std::endl;
    }

    std::cout << "StressTests: " << context.passed << " passed, " << context.failed << " failed."
              << std::endl;
    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
