#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rata::utils {

constexpr std::size_t PAGE_SIZE = 4096;
constexpr std::uint32_t MAGIC_NUMBER = 0x52415441;
constexpr std::uint32_t STORAGE_VERSION = 1;

using PageBuffer = std::array<std::uint8_t, PAGE_SIZE>;

} // namespace rata::utils
