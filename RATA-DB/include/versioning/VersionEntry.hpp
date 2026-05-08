#pragma once

#include "document/Document.hpp"

#include <cstdint>
#include <string>

namespace rata::versioning {

struct VersionEntry {
    std::string documentId;
    std::uint32_t version = 0;
    std::uint64_t timestamp = 0;
    document::Document document;
};

} // namespace rata::versioning
