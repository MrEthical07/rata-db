#pragma once

#include "document/Value.hpp"

#include <string>
#include <vector>

namespace rata::query {

enum class Operator {
    EQUALS,
    NOT_EQUALS,
    GREATER_THAN,
    LESS_THAN,
    GREATER_EQUALS,
    LESS_EQUALS
};

struct Condition {
    std::string field;
    Operator op = Operator::EQUALS;
    document::Value value;
};

class Query {
public:
    Query() = default;

    Query& where(const std::string& field, Operator op, const document::Value& value);
    const std::vector<Condition>& getConditions() const;
    bool empty() const;

private:
    std::vector<Condition> conditions_;
};

} // namespace rata::query
