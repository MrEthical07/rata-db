#pragma once

#include "query/ExplainResult.hpp"
#include "query/Query.hpp"
#include "storage/StorageEngine.hpp"

#include <string>
#include <vector>

namespace rata::query {

class QueryEngine {
public:
    explicit QueryEngine(storage::StorageEngine& storageEngine);

    std::vector<document::Document> findDocuments(const std::string& collection, const Query& query);
    ExplainResult explainQuery(const std::string& collection, const Query& query);
    bool matchesCondition(const document::Document& document, const Condition& condition) const;
    bool matchesQuery(const document::Document& document, const Query& query) const;

private:
    const Condition* findIndexedCondition(const std::string& collection, const Query& query) const;
    bool shouldUseIndex(const std::string& collection, const Query& query) const;
    bool compareValues(const document::Value& left, const document::Value& right, Operator op) const;
    bool compareNumeric(double left, double right, Operator op) const;

    storage::StorageEngine& storageEngine_;
};

} // namespace rata::query
