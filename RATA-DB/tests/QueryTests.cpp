#include "api/Database.hpp"
#include "query/Query.hpp"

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

} // namespace

int runQueryTests() {
    TestContext context;
    const std::string dataDir = "../data";

    api::Database db(dataDir);
    db.open(dataDir);

    const std::string collection = "query_users";
    db.createCollection(collection);

    document::Document alice;
    alice.setField("name", document::Value("alice"));
    alice.setField("age", document::Value(25));
    alice.setField("active", document::Value(true));

    document::Document bob;
    bob.setField("name", document::Value("bob"));
    bob.setField("age", document::Value(30));
    bob.setField("active", document::Value(true));

    document::Document charlie;
    charlie.setField("name", document::Value("charlie"));
    charlie.setField("age", document::Value(20));
    charlie.setField("active", document::Value(false));

    storage::RecordLocation aliceLoc = db.insert(collection, alice);
    storage::RecordLocation bobLoc = db.insert(collection, bob);
    storage::RecordLocation charlieLoc = db.insert(collection, charlie);

    query::Query equalsQuery;
    equalsQuery.where("name", query::Operator::EQUALS, document::Value("alice"));
    auto equalsResults = db.find(collection, equalsQuery);
    expectTrue(context, equalsResults.size() == 1, "Equals query returns one result");

    query::Query comparisonQuery;
    comparisonQuery.where("age", query::Operator::GREATER_THAN, document::Value(25));
    auto comparisonResults = db.find(collection, comparisonQuery);
    expectTrue(context, comparisonResults.size() == 1, "Comparison query returns one result");

    query::Query missingFieldQuery;
    missingFieldQuery.where("missing", query::Operator::EQUALS, document::Value(1));
    auto missingResults = db.find(collection, missingFieldQuery);
    expectTrue(context, missingResults.empty(), "Missing field query returns empty result");

    query::Query emptyQuery;
    emptyQuery.where("age", query::Operator::LESS_THAN, document::Value(0));
    auto emptyResults = db.find(collection, emptyQuery);
    expectTrue(context, emptyResults.empty(), "Empty result query returns zero results");

    query::Query multiQuery;
    multiQuery.where("active", query::Operator::EQUALS, document::Value(true));
    auto multiResults = db.find(collection, multiQuery);
    expectTrue(context, multiResults.size() == 2, "Multiple result query returns two results");

    document::Document updatedAlice;
    updatedAlice.setField("name", document::Value("alice"));
    updatedAlice.setField("age", document::Value(26));
    updatedAlice.setField("active", document::Value(true));

    storage::RecordLocation updatedLoc = db.update(collection, aliceLoc, updatedAlice);
    query::Query updateQuery;
    updateQuery.where("age", query::Operator::GREATER_EQUALS, document::Value(26));
    auto updateResults = db.find(collection, updateQuery);
    expectTrue(context, updateResults.size() == 2, "Query after update returns expected results");

    db.remove(collection, bobLoc);
    auto afterDelete = db.find(collection, multiQuery);
    expectTrue(context, afterDelete.size() == 1, "Query after delete returns expected results");

    db.close();

    api::Database reopened(dataDir);
    reopened.open(dataDir);
    auto persistedResults = reopened.find(collection, multiQuery);
    expectTrue(context, persistedResults.size() == 1, "Query after reopen returns expected results");

    expectThrow(context, [&]() { reopened.get(collection, storage::RecordLocation{99, 0}); },
                "Invalid record access throws in query phase");

    reopened.remove(collection, updatedLoc);
    reopened.remove(collection, charlieLoc);
    reopened.dropCollection(collection);

    std::cout << "QueryTests: " << context.passed << " passed, " << context.failed << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
