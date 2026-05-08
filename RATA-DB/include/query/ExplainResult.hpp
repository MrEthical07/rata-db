#pragma once

#include <cstddef>

namespace rata::query {

struct ExplainResult {
    bool usedIndex = false;
    std::size_t scannedPages = 0;
    std::size_t scannedRecords = 0;
    std::size_t matchedDocuments = 0;
    double executionTimeMs = 0.0;
};

} // namespace rata::query
