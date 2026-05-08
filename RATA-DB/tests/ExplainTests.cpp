#include "api/Database.hpp"
#include "query/Query.hpp"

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

} // namespace

int runExplainTests() {
    TestContext context;
    const std::string dataDir = "../data";
    const std::string collection = "explain_users";

    api::Database db(dataDir);
    db.open(dataDir);

    try {
        db.dropCollection(collection);
    } catch (const std::exception&) {
    }

    db.createCollection(collection);

    document::Document alice;
    alice.setField("name", document::Value("alice"));
    alice.setField("age", document::Value(21));
    alice.setField("active", document::Value(true));

    document::Document bob;
    bob.setField("name", document::Value("bob"));
    bob.setField("age", document::Value(31));
    bob.setField("active", document::Value(true));

    document::Document carol;
    carol.setField("name", document::Value("carol"));
    carol.setField("age", document::Value(18));
    carol.setField("active", document::Value(false));

    db.insert(collection, alice);
    db.insert(collection, bob);
    db.insert(collection, carol);

    query::Query sequentialQuery;
    sequentialQuery.where("active", query::Operator::EQUALS, document::Value(true));
    auto sequentialExplain = db.explain(collection, sequentialQuery);
    expectTrue(context, !sequentialExplain.usedIndex, "Sequential explain reports no index usage");
    expectTrue(context, sequentialExplain.scannedPages >= 1, "Sequential explain reports scanned pages");
    expectTrue(context, sequentialExplain.scannedRecords == 3, "Sequential explain scanned records are exact");
    expectTrue(context, sequentialExplain.matchedDocuments == 2,
               "Sequential explain reports matched document count");
    expectTrue(context, sequentialExplain.executionTimeMs >= 0.0, "Sequential explain reports timing");

    db.createIndex(collection, "name");
    query::Query indexedQuery;
    indexedQuery.where("name", query::Operator::EQUALS, document::Value("alice"));
    auto indexedExplain = db.explain(collection, indexedQuery);
    expectTrue(context, indexedExplain.usedIndex, "Indexed explain reports index usage");
    expectTrue(context, indexedExplain.scannedPages >= 1, "Indexed explain reports scanned pages");
    expectTrue(context, indexedExplain.scannedRecords == 1, "Indexed explain scans only candidate records");
    expectTrue(context, indexedExplain.matchedDocuments == 1, "Indexed explain reports matched documents");
    expectTrue(context, indexedExplain.executionTimeMs >= 0.0, "Indexed explain reports timing");

    query::Query nonIndexedOperatorQuery;
    nonIndexedOperatorQuery.where("name", query::Operator::GREATER_THAN, document::Value("aardvark"));
    auto nonIndexedOperatorExplain = db.explain(collection, nonIndexedOperatorQuery);
    expectTrue(context, !nonIndexedOperatorExplain.usedIndex,
               "Explain uses sequential path for non-equality conditions");
    expectTrue(context, nonIndexedOperatorExplain.scannedRecords == 3,
               "Sequential fallback retains full scanned record count");

    db.dropCollection(collection);
    db.close();

    std::cout << "ExplainTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
