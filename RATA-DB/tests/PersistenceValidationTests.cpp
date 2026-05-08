#include "api/Database.hpp"
#include "disk/DiskManager.hpp"
#include "disk/FileHeader.hpp"
#include "schema/Schema.hpp"
#include "storage/PageHeader.hpp"

#include <algorithm>
#include <cstdint>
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

bool hasCollection(const std::vector<std::string>& collections, const std::string& name) {
    return std::find(collections.begin(), collections.end(), name) != collections.end();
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
        if (!(entry.second == right.getField(entry.first))) {
            return false;
        }
    }
    return true;
}

std::vector<std::uint8_t> toBytes(const std::string& text) {
    return std::vector<std::uint8_t>(text.begin(), text.end());
}

std::string collectionFilePath(const std::string& dataDir, const std::string& collection) {
    return dataDir + "/" + collection + ".rcol";
}

void testPersistenceAcrossRestart(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    const std::string users = "persist_users";
    const std::string orders = "persist_orders";

    api::Database db(dataDir);
    db.open(dataDir);
    db.createCollection(users);
    db.createCollection(orders);

    schema::Schema strictSchema(schema::SchemaMode::STRICT);
    strictSchema.addField("name", document::ValueType::STRING, true);
    strictSchema.addField("age", document::ValueType::INT, false);
    db.setSchema(users, strictSchema);
    db.createIndex(users, "name");

    document::Document userV1;
    userV1.setField("name", document::Value("alice"));
    userV1.setField("age", document::Value(29));
    storage::RecordLocation userLocV1 = db.insert(users, userV1);
    document::Document insertedUser = db.get(users, userLocV1);
    const std::string userDocumentId = insertedUser.getMetadata().documentId;

    document::Document userV2;
    userV2.setField("name", document::Value("alice"));
    userV2.setField("age", document::Value(30));
    storage::RecordLocation userLocV2 = db.update(users, userLocV1, userV2);

    document::Document order;
    order.setField("item", document::Value("book"));
    order.setField("qty", document::Value(2));
    storage::RecordLocation orderLoc = db.insert(orders, order);
    db.close();

    api::Database reopened(dataDir);
    reopened.open(dataDir);

    auto collections = reopened.listCollections();
    expectTrue(context, hasCollection(collections, users), "Users collection restored after restart");
    expectTrue(context, hasCollection(collections, orders), "Orders collection restored after restart");

    auto restoredUser = reopened.get(users, userLocV2);
    auto restoredOrder = reopened.get(orders, orderLoc);
    expectTrue(context, documentsEqualByFields(userV2, restoredUser),
               "Updated user document persists across restart");
    expectTrue(context, documentsEqualByFields(order, restoredOrder),
               "Order document persists across restart");

    document::Document invalidUser;
    invalidUser.setField("age", document::Value(10));
    expectThrow(context, [&]() { reopened.insert(users, invalidUser); },
                "Schema enforcement persists across restart");

    auto indexes = reopened.getIndexMetadata(users);
    expectTrue(context, indexes.size() == 1, "Index metadata persists across restart");
    expectTrue(context, indexes[0].indexedField == "name",
               "Indexed field metadata restored correctly");

    auto versions = reopened.getVersions(users, userDocumentId);
    expectTrue(context, versions.size() == 2, "Version history persists across restart");
    auto v1 = reopened.getVersion(users, userDocumentId, 1);
    auto v2 = reopened.getVersion(users, userDocumentId, 2);
    expectTrue(context, v1.document.getField("age").asInt() == 29, "Version 1 content restored");
    expectTrue(context, v2.document.getField("age").asInt() == 30, "Version 2 content restored");
    reopened.close();
}

void testInvalidMetadataFile(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    disk::DiskManager diskManager;
    const std::string collectionsMeta = dataDir + "/metadata/collections.meta";
    diskManager.writeBinaryFile(collectionsMeta, toBytes("# bad metadata\nbroken\tline\n"));

    api::Database db(dataDir);
    expectThrow(context, [&]() { db.open(dataDir); }, "Invalid metadata file fails safely");
}

void testCorruptedPageHeader(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    const std::string collection = "corrupt_header";
    api::Database db(dataDir);
    db.open(dataDir);
    db.createCollection(collection);

    document::Document doc;
    doc.setField("name", document::Value("alice"));
    auto location = db.insert(collection, doc);
    db.close();

    disk::DiskManager diskManager;
    const std::string path = collectionFilePath(dataDir, collection);
    auto bytes = diskManager.readBinaryFile(path);

    const std::size_t pageStart = disk::FileHeader::kSize;
    const std::size_t freeSpaceOffsetField = pageStart + sizeof(std::uint32_t) + sizeof(std::uint16_t);
    bytes[freeSpaceOffsetField] = 0;
    bytes[freeSpaceOffsetField + 1] = 0;
    diskManager.writeBinaryFile(path, bytes);

    api::Database reopened(dataDir);
    reopened.open(dataDir);
    expectThrow(context, [&]() { reopened.get(collection, location); },
                "Corrupted page header triggers safe failure");
    reopened.close();
}

void testInvalidSlotReference(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    const std::string collection = "corrupt_slot";
    api::Database db(dataDir);
    db.open(dataDir);
    db.createCollection(collection);

    document::Document doc;
    doc.setField("name", document::Value("alice"));
    auto location = db.insert(collection, doc);
    db.close();

    disk::DiskManager diskManager;
    const std::string path = collectionFilePath(dataDir, collection);
    auto bytes = diskManager.readBinaryFile(path);

    const std::size_t pageStart = disk::FileHeader::kSize;
    const std::size_t slotOffset = pageStart + storage::PageHeader::kSize;
    bytes[slotOffset] = 0;
    bytes[slotOffset + 1] = 0;
    bytes[slotOffset + (sizeof(std::uint16_t) * 2)] = 1;
    diskManager.writeBinaryFile(path, bytes);

    api::Database reopened(dataDir);
    reopened.open(dataDir);
    expectThrow(context, [&]() { reopened.get(collection, location); },
                "Invalid slot references trigger safe failure");
    reopened.close();
}

void testTruncatedHistoryFile(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    const std::string collection = "corrupt_history";
    api::Database db(dataDir);
    db.open(dataDir);
    db.createCollection(collection);

    document::Document v1;
    v1.setField("name", document::Value("v1"));
    auto loc = db.insert(collection, v1);
    auto inserted = db.get(collection, loc);
    const std::string documentId = inserted.getMetadata().documentId;

    document::Document v2;
    v2.setField("name", document::Value("v2"));
    db.update(collection, loc, v2);
    db.close();

    disk::DiskManager diskManager;
    const std::string historyPath = dataDir + "/" + collection + "_history.rhist";
    auto bytes = diskManager.readBinaryFile(historyPath);
    if (bytes.size() > 8) {
        bytes.resize(bytes.size() / 2);
    } else {
        bytes.resize(1);
    }
    diskManager.writeBinaryFile(historyPath, bytes);

    api::Database reopened(dataDir);
    reopened.open(dataDir);
    expectThrow(context, [&]() { reopened.getVersions(collection, documentId); },
                "Truncated history files trigger safe failure");
    reopened.close();
}

void testInvalidSchemaMetadata(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    disk::DiskManager diskManager;
    const std::string schemaMeta = dataDir + "/metadata/schemas.meta";
    const std::string content =
        "# RATA schema metadata v1\nusers\t1\tname:4\n";
    diskManager.writeBinaryFile(schemaMeta, toBytes(content));

    api::Database db(dataDir);
    expectThrow(context, [&]() { db.open(dataDir); }, "Invalid schema metadata fails safely");
}

void testFailedUpdateKeepsActiveRecord(TestContext& context, const std::string& dataDir) {
    resetDirectory(dataDir);

    const std::string collection = "failed_update";
    api::Database db(dataDir);
    db.open(dataDir);
    db.createCollection(collection);

    document::Document original;
    original.setField("name", document::Value("stable"));
    original.setField("age", document::Value(30));
    auto location = db.insert(collection, original);

    document::Document oversized;
    oversized.setField("name", document::Value(std::string(6000, 'x')));
    oversized.setField("age", document::Value(31));

    expectThrow(context, [&]() { db.update(collection, location, oversized); },
                "Oversized update fails without deleting active record");

    auto stillActive = db.get(collection, location);
    expectTrue(context, stillActive.getField("name").asString() == "stable",
               "Original active record survives failed update");

    db.close();

    api::Database reopened(dataDir);
    reopened.open(dataDir);
    auto persisted = reopened.get(collection, location);
    expectTrue(context, persisted.getField("name").asString() == "stable",
               "Original record survives restart after failed update");
    reopened.close();
}

} // namespace

int runPersistenceValidationTests() {
    TestContext context;
    const std::string baseDataDir = "../data/phase14_persistence";

    try {
        testPersistenceAcrossRestart(context, baseDataDir + "/restart");
        testInvalidMetadataFile(context, baseDataDir + "/invalid_metadata");
        testCorruptedPageHeader(context, baseDataDir + "/corrupted_page_header");
        testInvalidSlotReference(context, baseDataDir + "/invalid_slot_reference");
        testTruncatedHistoryFile(context, baseDataDir + "/truncated_history");
        testInvalidSchemaMetadata(context, baseDataDir + "/invalid_schema_metadata");
        testFailedUpdateKeepsActiveRecord(context, baseDataDir + "/failed_update");
    } catch (const std::exception& ex) {
        ++context.failed;
        std::cout << "[FAIL] Persistence validation fatal error: " << ex.what() << std::endl;
    }

    std::cout << "PersistenceValidationTests: " << context.passed << " passed, "
              << context.failed << " failed." << std::endl;
    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
