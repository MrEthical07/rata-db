#pragma once

#include <cstddef>
#include <cstdint>

namespace rata::storage {

struct PageHeader {
    std::uint32_t pageId = 0;
    std::uint16_t slotCount = 0;
    std::uint16_t freeSpaceOffset = 0;
    std::uint16_t freeSpaceSize = 0;

    static constexpr std::size_t kSize = sizeof(std::uint32_t) + 3 * sizeof(std::uint16_t);
};

} // namespace rata::storage
