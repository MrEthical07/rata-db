#pragma once

#include <cstdint>

namespace rata::storage {

struct RecordLocation {
    std::uint32_t pageId = 0;
    std::uint16_t slotId = 0;
};

} // namespace rata::storage
