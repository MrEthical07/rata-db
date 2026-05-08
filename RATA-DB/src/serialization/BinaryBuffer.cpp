#include "serialization/BinaryBuffer.hpp"

#include <cstring>
#include <stdexcept>

namespace rata::serialization {

static_assert(sizeof(int) == 4, "BinaryBuffer expects 32-bit int.");

void BinaryBuffer::writeUint8(std::uint8_t value) {
    buffer_.push_back(value);
}

void BinaryBuffer::writeUint32(std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        buffer_.push_back(static_cast<std::uint8_t>((value >> (i * 8)) & 0xFF));
    }
}

void BinaryBuffer::writeUint64(std::uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        buffer_.push_back(static_cast<std::uint8_t>((value >> (i * 8)) & 0xFF));
    }
}

void BinaryBuffer::writeInt(int value) {
    auto data = static_cast<std::uint32_t>(static_cast<std::int32_t>(value));
    writeUint32(data);
}

void BinaryBuffer::writeDouble(double value) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    writeUint64(bits);
}

void BinaryBuffer::writeBool(bool value) {
    writeUint8(value ? 1U : 0U);
}

void BinaryBuffer::writeString(const std::string& value) {
    writeUint32(static_cast<std::uint32_t>(value.size()));
    for (char ch : value) {
        buffer_.push_back(static_cast<std::uint8_t>(ch));
    }
}

void BinaryBuffer::writeBytes(const std::vector<std::uint8_t>& bytes) {
    writeBytes(bytes.data(), bytes.size());
}

void BinaryBuffer::writeBytes(const std::uint8_t* data, std::size_t length) {
    if (length == 0) {
        return;
    }
    if (data == nullptr) {
        throw std::invalid_argument("Null data pointer.");
    }
    buffer_.reserve(buffer_.size() + length);
    for (std::size_t i = 0; i < length; ++i) {
        buffer_.push_back(data[i]);
    }
}

std::uint8_t BinaryBuffer::readUint8() {
    ensureAvailable(1);
    return buffer_[cursor_++];
}

std::uint32_t BinaryBuffer::readUint32() {
    ensureAvailable(4);
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(buffer_[cursor_ + i]) << (i * 8);
    }
    cursor_ += 4;
    return value;
}

std::uint64_t BinaryBuffer::readUint64() {
    ensureAvailable(8);
    std::uint64_t value = 0;
    for (int i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(buffer_[cursor_ + i]) << (i * 8);
    }
    cursor_ += 8;
    return value;
}

int BinaryBuffer::readInt() {
    auto value = static_cast<std::int32_t>(readUint32());
    return static_cast<int>(value);
}

double BinaryBuffer::readDouble() {
    std::uint64_t bits = readUint64();
    double value = 0.0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

bool BinaryBuffer::readBool() {
    auto value = readUint8();
    if (value > 1U) {
        throw std::runtime_error("Invalid bool value.");
    }
    return value == 1U;
}

std::string BinaryBuffer::readString() {
    auto length = readUint32();
    ensureAvailable(length);
    std::string result;
    result.reserve(length);
    for (std::uint32_t i = 0; i < length; ++i) {
        result.push_back(static_cast<char>(buffer_[cursor_ + i]));
    }
    cursor_ += length;
    return result;
}

void BinaryBuffer::resetCursor() {
    cursor_ = 0;
}

std::size_t BinaryBuffer::getCursor() const {
    return cursor_;
}

void BinaryBuffer::setCursor(std::size_t cursor) {
    if (cursor > buffer_.size()) {
        throw std::out_of_range("Cursor out of range.");
    }
    cursor_ = cursor;
}

const std::vector<std::uint8_t>& BinaryBuffer::getData() const {
    return buffer_;
}

std::size_t BinaryBuffer::size() const {
    return buffer_.size();
}

void BinaryBuffer::clear() {
    buffer_.clear();
    cursor_ = 0;
}

void BinaryBuffer::ensureAvailable(std::size_t bytes) const {
    if (cursor_ + bytes > buffer_.size()) {
        throw std::out_of_range("BinaryBuffer read out of bounds.");
    }
}

} // namespace rata::serialization
