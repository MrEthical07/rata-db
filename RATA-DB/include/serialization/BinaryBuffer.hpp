#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rata::serialization {

class BinaryBuffer {
public:
    BinaryBuffer() = default;

    void writeUint8(std::uint8_t value);
    void writeUint32(std::uint32_t value);
    void writeUint64(std::uint64_t value);
    void writeInt(int value);
    void writeDouble(double value);
    void writeBool(bool value);
    void writeString(const std::string& value);
    void writeBytes(const std::vector<std::uint8_t>& bytes);
    void writeBytes(const std::uint8_t* data, std::size_t length);

    std::uint8_t readUint8();
    std::uint32_t readUint32();
    std::uint64_t readUint64();
    int readInt();
    double readDouble();
    bool readBool();
    std::string readString();

    void resetCursor();
    std::size_t getCursor() const;
    void setCursor(std::size_t cursor);

    const std::vector<std::uint8_t>& getData() const;
    std::size_t size() const;
    void clear();

private:
    void ensureAvailable(std::size_t bytes) const;

    std::vector<std::uint8_t> buffer_;
    std::size_t cursor_ = 0;
};

} // namespace rata::serialization
