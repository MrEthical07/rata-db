#include "disk/FileHeader.hpp"

#include <stdexcept>

namespace rata::disk {

namespace {

void writeUint32(std::array<std::uint8_t, FileHeader::kSize>& data, std::size_t offset,
                 std::uint32_t value) {
    if (offset + sizeof(std::uint32_t) > data.size()) {
        throw std::out_of_range("FileHeader write out of bounds.");
    }
    for (std::size_t i = 0; i < sizeof(std::uint32_t); ++i) {
        data[offset + i] = static_cast<std::uint8_t>((value >> (i * 8)) & 0xFF);
    }
}

std::uint32_t readUint32(const std::array<std::uint8_t, FileHeader::kSize>& data,
                         std::size_t offset) {
    if (offset + sizeof(std::uint32_t) > data.size()) {
        throw std::out_of_range("FileHeader read out of bounds.");
    }
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < sizeof(std::uint32_t); ++i) {
        value |= static_cast<std::uint32_t>(data[offset + i]) << (i * 8);
    }
    return value;
}

} // namespace

FileHeader FileHeader::createDefault() {
    return FileHeader{};
}

std::array<std::uint8_t, FileHeader::kSize> FileHeader::serialize() const {
    std::array<std::uint8_t, FileHeader::kSize> data{};
    std::size_t offset = 0;
    writeUint32(data, offset, magicNumber);
    offset += sizeof(std::uint32_t);
    writeUint32(data, offset, storageVersion);
    offset += sizeof(std::uint32_t);
    writeUint32(data, offset, pageSize);
    offset += sizeof(std::uint32_t);
    writeUint32(data, offset, reserved);
    return data;
}

FileHeader FileHeader::deserialize(const std::array<std::uint8_t, FileHeader::kSize>& data) {
    FileHeader header;
    std::size_t offset = 0;
    header.magicNumber = readUint32(data, offset);
    offset += sizeof(std::uint32_t);
    header.storageVersion = readUint32(data, offset);
    offset += sizeof(std::uint32_t);
    header.pageSize = readUint32(data, offset);
    offset += sizeof(std::uint32_t);
    header.reserved = readUint32(data, offset);
    return header;
}

bool FileHeader::isValid() const {
    return magicNumber == utils::MAGIC_NUMBER && storageVersion == utils::STORAGE_VERSION
           && pageSize == utils::PAGE_SIZE;
}

} // namespace rata::disk
