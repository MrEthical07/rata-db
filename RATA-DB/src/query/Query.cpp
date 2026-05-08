#include "query/Query.hpp"

namespace rata::query {

Query& Query::where(const std::string& field, Operator op, const document::Value& value) {
	conditions_.push_back(Condition{field, op, value});
	return *this;
}

const std::vector<Condition>& Query::getConditions() const {
	return conditions_;
}

bool Query::empty() const {
	return conditions_.empty();
}

} // namespace rata::query
