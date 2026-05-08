#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace rata::document {

enum class ValueType : std::uint8_t {
    INT = 1,
    DOUBLE = 2,
    BOOL = 3,
    STRING = 4
};

class Value {
public:
    using ValueVariant = std::variant<int, double, bool, std::string>;

    Value();
    Value(int value);
    Value(double value);
    Value(bool value);
    Value(const std::string& value);
    Value(std::string&& value);
    Value(const char* value);

    ValueType getType() const;

    bool isInt() const;
    bool isDouble() const;
    bool isBool() const;
    bool isString() const;

    int asInt() const;
    double asDouble() const;
    bool asBool() const;
    const std::string& asString() const;

    std::string toString() const;

    bool operator==(const Value& other) const;
    bool operator!=(const Value& other) const;

private:
    ValueVariant value_;
};

} // namespace rata::document
