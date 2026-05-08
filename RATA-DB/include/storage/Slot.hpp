#pragma once

#include <cstddef>
#include <cstdint>

namespace rata::storage {

struct Slot {
    std::uint16_t offset = 0;
    std::uint16_t length = 0;
    bool isOccupied = false;

    static constexpr std::size_t kSize = sizeof(std::uint16_t) * 2 + sizeof(std::uint8_t);
};

} // namespace rata::storage
