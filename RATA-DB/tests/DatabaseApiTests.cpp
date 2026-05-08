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

bool documentsEqual(const document::Document& left, const document::Document& right) {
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

int runDatabaseApiTests() {
    TestContext context;
    const std::string dataDir = "../data";

    api::Database db(dataDir);
    db.open(dataDir);

    const std::string collectionA = "api_users";
    const std::string collectionB = "api_orders";

    db.createCollection(collectionA);
    db.createCollection(collectionB);

    document::Document user;
    user.setField("name", document::Value("alice"));
    user.setField("age", document::Value(30));

    document::Document order;
    order.setField("total", document::Value(99));

    storage::RecordLocation userLoc = db.insert(collectionA, user);
    storage::RecordLocation orderLoc = db.insert(collectionB, order);

    document::Document fetchedUser = db.get(collectionA, userLoc);
    document::Document fetchedOrder = db.get(collectionB, orderLoc);

    expectTrue(context, documentsEqual(user, fetchedUser), "User document matches");
    expectTrue(context, documentsEqual(order, fetchedOrder), "Order document matches");

    document::Document updatedUser;
    updatedUser.setField("name", document::Value("alice"));
    updatedUser.setField("age", document::Value(31));

    storage::RecordLocation updatedLoc = db.update(collectionA, userLoc, updatedUser);
    bool oldLocationInvalid = false;
    bool oldLocationPointsToUpdated = false;
    try {
        document::Document oldLocationDocument = db.get(collectionA, userLoc);
        oldLocationPointsToUpdated = documentsEqual(updatedUser, oldLocationDocument);
    } catch (const std::exception&) {
        oldLocationInvalid = true;
    }
    expectTrue(context, oldLocationInvalid || oldLocationPointsToUpdated,
               "Old location is invalid or now points to updated record");

    document::Document updatedFetched = db.get(collectionA, updatedLoc);
    expectTrue(context, documentsEqual(updatedUser, updatedFetched), "Updated user matches");

    db.remove(collectionA, updatedLoc);
    expectThrow(context, [&]() { db.get(collectionA, updatedLoc); }, "Deleted record access throws");

    db.close();

    api::Database reopened(dataDir);
    reopened.open(dataDir);

    document::Document reloadedOrder = reopened.get(collectionB, orderLoc);
    expectTrue(context, documentsEqual(order, reloadedOrder), "API persistence across reopen works");

    reopened.dropCollection(collectionA);
    reopened.dropCollection(collectionB);

    std::cout << "DatabaseApiTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
