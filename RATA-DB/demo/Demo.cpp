#include "api/Database.hpp"
#include "query/Query.hpp"
#include "schema/Schema.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void resetDirectory(const std::string& path) {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
    if (ec) {
        throw std::runtime_error("Failed to clean demo directory: " + path);
    }

    std::filesystem::create_directories(path, ec);
    if (ec) {
        throw std::runtime_error("Failed to create demo directory: " + path);
    }
}

std::string valueToString(const rata::document::Value& value) {
    if (value.isInt()) {
        return std::to_string(value.asInt());
    }
    if (value.isDouble()) {
        return std::to_string(value.asDouble());
    }
    if (value.isBool()) {
        return value.asBool() ? "true" : "false";
    }
    return value.asString();
}

std::string documentSummary(const rata::document::Document& document) {
    std::vector<std::string> names;
    names.reserve(document.getFields().size());
    for (const auto& entry : document.getFields()) {
        names.push_back(entry.first);
    }
    std::sort(names.begin(), names.end());

    std::string summary = "{";
    bool first = true;
    for (const auto& name : names) {
        if (!first) {
            summary += ", ";
        }
        first = false;
        summary += name + ": " + valueToString(document.getField(name));
    }
    summary += "}";
    return summary;
}

void printDocuments(const std::vector<rata::document::Document>& documents) {
    std::vector<std::string> summaries;
    summaries.reserve(documents.size());
    for (const auto& document : documents) {
        summaries.push_back(documentSummary(document));
    }
    std::sort(summaries.begin(), summaries.end());

    for (const auto& summary : summaries) {
        std::cout << "  - " << summary << '\n';
    }
}

} // namespace

int main() {
    const std::string dataDir = "../data/demo_run";
    const std::string usersCollection = "users";
    const std::string logsCollection = "logs";

    try {
        resetDirectory(dataDir);

        rata::api::Database db(dataDir);
        db.open(dataDir);

        std::cout << "RATA DB Final Integration Demo\n";
        std::cout << "Data Directory: " << dataDir << "\n\n";

        std::cout << "Step 1 - Collection creation\n";
        db.createCollection(usersCollection);
        db.createCollection(logsCollection);
        std::cout << "  - Created collections: users, logs\n\n";

        std::cout << "Step 2 - Schema setup\n";
        rata::schema::Schema userSchema(rata::schema::SchemaMode::STRICT);
        userSchema.addField("name", rata::document::ValueType::STRING, true);
        userSchema.addField("age", rata::document::ValueType::INT, true);
        userSchema.addField("active", rata::document::ValueType::BOOL, true);
        db.setSchema(usersCollection, userSchema);
        std::cout << "  - Applied STRICT schema to users\n\n";

        std::cout << "Step 3 - Document insertion\n";
        rata::document::Document alice;
        alice.setField("name", rata::document::Value("Alice"));
        alice.setField("age", rata::document::Value(30));
        alice.setField("active", rata::document::Value(true));

        rata::document::Document bob;
        bob.setField("name", rata::document::Value("Bob"));
        bob.setField("age", rata::document::Value(24));
        bob.setField("active", rata::document::Value(true));

        rata::document::Document cara;
        cara.setField("name", rata::document::Value("Cara"));
        cara.setField("age", rata::document::Value(27));
        cara.setField("active", rata::document::Value(false));

        auto aliceLocation = db.insert(usersCollection, alice);
        const auto bobLocation = db.insert(usersCollection, bob);
        const auto caraLocation = db.insert(usersCollection, cara);
        std::cout << "  - Inserted 3 user documents\n\n";

        std::cout << "Step 4 - Queries\n";
        rata::query::Query activeUsersQuery;
        activeUsersQuery.where("active", rata::query::Operator::EQUALS, rata::document::Value(true));
        auto activeUsers = db.find(usersCollection, activeUsersQuery);
        std::cout << "  - Active users: " << activeUsers.size() << '\n';
        printDocuments(activeUsers);
        std::cout << '\n';

        std::cout << "Step 5 - Explain diagnostics\n";
        rata::query::Query explainQuery;
        explainQuery.where("name", rata::query::Operator::EQUALS, rata::document::Value("Alice"));

        auto explainBeforeIndex = db.explain(usersCollection, explainQuery);
        std::cout << "  - Before index: usedIndex=" << (explainBeforeIndex.usedIndex ? "true" : "false")
                  << ", scannedPages=" << explainBeforeIndex.scannedPages
                  << ", scannedRecords=" << explainBeforeIndex.scannedRecords << '\n';

        db.createIndex(usersCollection, "name");
        auto explainAfterIndex = db.explain(usersCollection, explainQuery);
        std::cout << "  - After index: usedIndex=" << (explainAfterIndex.usedIndex ? "true" : "false")
                  << ", scannedPages=" << explainAfterIndex.scannedPages
                  << ", scannedRecords=" << explainAfterIndex.scannedRecords << "\n\n";

        std::cout << "Step 6 - Updates + version history\n";
        rata::document::Document aliceUpdated;
        aliceUpdated.setField("name", rata::document::Value("Alice"));
        aliceUpdated.setField("age", rata::document::Value(31));
        aliceUpdated.setField("active", rata::document::Value(true));
        aliceLocation = db.update(usersCollection, aliceLocation, aliceUpdated);

        auto latestAlice = db.get(usersCollection, aliceLocation);
        const std::string aliceDocumentId = latestAlice.getMetadata().documentId;
        auto aliceVersions = db.getVersions(usersCollection, aliceDocumentId);
        std::cout << "  - Latest Alice: " << documentSummary(latestAlice) << '\n';
        std::cout << "  - History entries: " << aliceVersions.size() << '\n';
        for (const auto& version : aliceVersions) {
            std::cout << "    * v" << version.version << " => "
                      << documentSummary(version.document) << '\n';
        }
        std::cout << '\n';

        std::cout << "Step 7 - Restart persistence\n";
        db.close();
        db.open(dataDir);
        auto reloadedAlice = db.get(usersCollection, aliceLocation);
        auto reloadedBob = db.get(usersCollection, bobLocation);
        auto reloadedCara = db.get(usersCollection, caraLocation);
        std::cout << "  - Reloaded Alice: " << documentSummary(reloadedAlice) << '\n';
        std::cout << "  - Reloaded Bob: " << documentSummary(reloadedBob) << '\n';
        std::cout << "  - Reloaded Cara: " << documentSummary(reloadedCara) << "\n\n";

        std::cout << "Step 8 - Metadata restoration\n";
        auto collections = db.listCollections();
        std::cout << "  - Restored collections (" << collections.size() << "): ";
        for (std::size_t i = 0; i < collections.size(); ++i) {
            if (i > 0) {
                std::cout << ", ";
            }
            std::cout << collections[i];
        }
        std::cout << '\n';

        auto indexMetadata = db.getIndexMetadata(usersCollection);
        std::cout << "  - Restored index count for users: " << indexMetadata.size() << '\n';

        rata::document::Document invalidUser;
        invalidUser.setField("name", rata::document::Value("MissingAge"));
        invalidUser.setField("active", rata::document::Value(true));
        try {
            db.insert(usersCollection, invalidUser);
            std::cout << "  - Schema check: FAILED (insert unexpectedly succeeded)\n";
        } catch (const std::exception&) {
            std::cout << "  - Schema check: OK (invalid insert rejected)\n";
        }

        db.close();
        std::cout << "\nDemo completed successfully.\n";
    } catch (const std::exception& ex) {
        std::cerr << "Demo failed: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
