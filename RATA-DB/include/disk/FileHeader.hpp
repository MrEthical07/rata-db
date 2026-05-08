#pragma once

#include "utils/Utils.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace rata::disk {

struct FileHeader {
    std::uint32_t magicNumber = utils::MAGIC_NUMBER;
    std::uint32_t storageVersion = utils::STORAGE_VERSION;
    std::uint32_t pageSize = static_cast<std::uint32_t>(utils::PAGE_SIZE);
    std::uint32_t reserved = 0;

    static constexpr std::size_t kSize = sizeof(std::uint32_t) * 4;

    static FileHeader createDefault();
    std::array<std::uint8_t, kSize> serialize() const;
    static FileHeader deserialize(const std::array<std::uint8_t, kSize>& data);
    bool isValid() const;
};

} // namespace rata::disk
