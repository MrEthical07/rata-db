#pragma once

#include <cstdint>
#include <string>

namespace rata::document {

struct DocumentMetadata {
    std::string documentId;
    std::uint64_t version = 0;
    bool isDeleted = false;
    std::uint64_t createdAt = 0;
    std::uint64_t updatedAt = 0;
};

} // namespace rata::document
