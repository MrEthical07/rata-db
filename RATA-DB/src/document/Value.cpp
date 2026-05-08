#include "document/Value.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace rata::document {

Value::Value() : value_(0) {}

Value::Value(int value) : value_(value) {}

Value::Value(double value) : value_(value) {}

Value::Value(bool value) : value_(value) {}

Value::Value(const std::string& value) : value_(value) {}

Value::Value(std::string&& value) : value_(std::move(value)) {}

Value::Value(const char* value) : value_(std::string(value)) {}

ValueType Value::getType() const {
	if (isInt()) {
		return ValueType::INT;
	}
	if (isDouble()) {
		return ValueType::DOUBLE;
	}
	if (isBool()) {
		return ValueType::BOOL;
	}
	return ValueType::STRING;
}

bool Value::isInt() const {
	return std::holds_alternative<int>(value_);
}

bool Value::isDouble() const {
	return std::holds_alternative<double>(value_);
}

bool Value::isBool() const {
	return std::holds_alternative<bool>(value_);
}

bool Value::isString() const {
	return std::holds_alternative<std::string>(value_);
}

int Value::asInt() const {
	if (!isInt()) {
		throw std::runtime_error("Value is not an int.");
	}
	return std::get<int>(value_);
}

double Value::asDouble() const {
	if (!isDouble()) {
		throw std::runtime_error("Value is not a double.");
	}
	return std::get<double>(value_);
}

bool Value::asBool() const {
	if (!isBool()) {
		throw std::runtime_error("Value is not a bool.");
	}
	return std::get<bool>(value_);
}

const std::string& Value::asString() const {
	if (!isString()) {
		throw std::runtime_error("Value is not a string.");
	}
	return std::get<std::string>(value_);
}

std::string Value::toString() const {
	if (isInt()) {
		return std::to_string(asInt());
	}
	if (isDouble()) {
		std::ostringstream stream;
		stream << asDouble();
		return stream.str();
	}
	if (isBool()) {
		return asBool() ? "true" : "false";
	}
	return asString();
}

bool Value::operator==(const Value& other) const {
	return value_ == other.value_;
}

bool Value::operator!=(const Value& other) const {
	return !(*this == other);
}

} // namespace rata::document
