#include "query/QueryEngine.hpp"

#include <chrono>
#include <stdexcept>
#include <unordered_set>

namespace rata::query {

QueryEngine::QueryEngine(storage::StorageEngine& storageEngine) : storageEngine_(storageEngine) {}

std::vector<document::Document> QueryEngine::findDocuments(const std::string& collection,
                                                           const Query& query) {
    const Condition* indexCondition = findIndexedCondition(collection, query);
    if (indexCondition == nullptr) {
        auto scanResult = storageEngine_.scanDocumentsWithStats(collection);
        const auto& documents = scanResult.documents;
        std::vector<document::Document> matches;
        matches.reserve(documents.size());

        for (const auto& doc : documents) {
            if (matchesQuery(doc, query)) {
                matches.push_back(doc);
            }
        }

        return matches;
    }

    const auto candidates =
        storageEngine_.lookupIndexedLocations(collection, indexCondition->field, indexCondition->value);
    std::vector<document::Document> matches;
    matches.reserve(candidates.size());

    std::unordered_set<std::uint64_t> seenLocations;
    for (const auto& location : candidates) {
        const std::uint64_t key = (static_cast<std::uint64_t>(location.pageId) << 16U) | location.slotId;
        if (!seenLocations.insert(key).second) {
            continue;
        }

        auto document = storageEngine_.tryGetDocument(collection, location);
        if (!document.has_value()) {
            continue;
        }

        if (matchesQuery(*document, query)) {
            matches.push_back(*document);
        }
    }

    return matches;
}

ExplainResult QueryEngine::explainQuery(const std::string& collection, const Query& query) {
    const auto start = std::chrono::high_resolution_clock::now();

    ExplainResult result;
    const Condition* indexCondition = findIndexedCondition(collection, query);
    if (indexCondition == nullptr) {
        auto scanResult = storageEngine_.scanDocumentsWithStats(collection);
        std::size_t matchedDocuments = 0;
        for (const auto& doc : scanResult.documents) {
            if (matchesQuery(doc, query)) {
                ++matchedDocuments;
            }
        }

        result.usedIndex = false;
        result.scannedPages = scanResult.scannedPages;
        result.scannedRecords = scanResult.scannedRecords;
        result.matchedDocuments = matchedDocuments;
    } else {
        const auto candidates =
            storageEngine_.lookupIndexedLocations(collection, indexCondition->field, indexCondition->value);
        std::unordered_set<std::uint64_t> seenLocations;
        std::unordered_set<std::uint32_t> scannedPages;
        std::size_t matchedDocuments = 0;

        for (const auto& location : candidates) {
            const std::uint64_t locationKey =
                (static_cast<std::uint64_t>(location.pageId) << 16U) | location.slotId;
            if (!seenLocations.insert(locationKey).second) {
                continue;
            }

            ++result.scannedRecords;
            auto document = storageEngine_.tryGetDocument(collection, location);
            if (!document.has_value()) {
                continue;
            }

            scannedPages.insert(location.pageId);
            if (matchesQuery(*document, query)) {
                ++matchedDocuments;
            }
        }

        result.usedIndex = true;
        result.scannedPages = scannedPages.size();
        result.matchedDocuments = matchedDocuments;
    }

    const auto end = std::chrono::high_resolution_clock::now();
    result.executionTimeMs = std::chrono::duration<double, std::milli>(end - start).count();
    return result;
}

const Condition* QueryEngine::findIndexedCondition(const std::string& collection,
                                                   const Query& query) const {
    for (const auto& condition : query.getConditions()) {
        if (condition.op == Operator::EQUALS && storageEngine_.hasIndex(collection, condition.field)) {
            return &condition;
        }
    }

    return nullptr;
}

bool QueryEngine::shouldUseIndex(const std::string& collection, const Query& query) const {
    return findIndexedCondition(collection, query) != nullptr;
}

bool QueryEngine::matchesCondition(const document::Document& document,
                                   const Condition& condition) const {
    if (!document.hasField(condition.field)) {
        return false;
    }

    const auto& fieldValue = document.getField(condition.field);
    return compareValues(fieldValue, condition.value, condition.op);
}

bool QueryEngine::matchesQuery(const document::Document& document, const Query& query) const {
    const auto& conditions = query.getConditions();
    if (conditions.empty()) {
        return true;
    }

    for (const auto& condition : conditions) {
        if (!matchesCondition(document, condition)) {
            return false;
        }
    }

    return true;
}

bool QueryEngine::compareValues(const document::Value& left, const document::Value& right,
                                Operator op) const {
    if ((left.isInt() || left.isDouble()) && (right.isInt() || right.isDouble())) {
        double lhs = left.isInt() ? static_cast<double>(left.asInt()) : left.asDouble();
        double rhs = right.isInt() ? static_cast<double>(right.asInt()) : right.asDouble();
        return compareNumeric(lhs, rhs, op);
    }

    if (left.isBool() && right.isBool()) {
        bool lhs = left.asBool();
        bool rhs = right.asBool();
        switch (op) {
            case Operator::EQUALS:
                return lhs == rhs;
            case Operator::NOT_EQUALS:
                return lhs != rhs;
            case Operator::GREATER_THAN:
                return lhs > rhs;
            case Operator::LESS_THAN:
                return lhs < rhs;
            case Operator::GREATER_EQUALS:
                return lhs >= rhs;
            case Operator::LESS_EQUALS:
                return lhs <= rhs;
            default:
                break;
        }
    }

    if (left.isString() && right.isString()) {
        const auto& lhs = left.asString();
        const auto& rhs = right.asString();
        switch (op) {
            case Operator::EQUALS:
                return lhs == rhs;
            case Operator::NOT_EQUALS:
                return lhs != rhs;
            case Operator::GREATER_THAN:
                return lhs > rhs;
            case Operator::LESS_THAN:
                return lhs < rhs;
            case Operator::GREATER_EQUALS:
                return lhs >= rhs;
            case Operator::LESS_EQUALS:
                return lhs <= rhs;
            default:
                break;
        }
    }

    return false;
}

bool QueryEngine::compareNumeric(double left, double right, Operator op) const {
    switch (op) {
        case Operator::EQUALS:
            return left == right;
        case Operator::NOT_EQUALS:
            return left != right;
        case Operator::GREATER_THAN:
            return left > right;
        case Operator::LESS_THAN:
            return left < right;
        case Operator::GREATER_EQUALS:
            return left >= right;
        case Operator::LESS_EQUALS:
            return left <= right;
        default:
            break;
    }

    throw std::runtime_error("Unsupported operator.");
}

} // namespace rata::query
