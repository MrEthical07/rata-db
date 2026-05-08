#include "document/Document.hpp"

#include <sstream>
#include <stdexcept>

namespace rata::document {

void Document::setField(const std::string& name, const Value& value) {
	fields_[name] = value;
}

const Value& Document::getField(const std::string& name) const {
	auto it = fields_.find(name);
	if (it == fields_.end()) {
		throw std::out_of_range("Field not found: " + name);
	}
	return it->second;
}

Value& Document::getField(const std::string& name) {
	auto it = fields_.find(name);
	if (it == fields_.end()) {
		throw std::out_of_range("Field not found: " + name);
	}
	return it->second;
}

bool Document::hasField(const std::string& name) const {
	return fields_.find(name) != fields_.end();
}

bool Document::removeField(const std::string& name) {
	auto it = fields_.find(name);
	if (it == fields_.end()) {
		return false;
	}
	fields_.erase(it);
	return true;
}

std::size_t Document::fieldCount() const {
	return fields_.size();
}

const DocumentMetadata& Document::getMetadata() const {
	return metadata_;
}

void Document::setMetadata(const DocumentMetadata& metadata) {
	metadata_ = metadata;
}

const Document::FieldMap& Document::getFields() const {
	return fields_;
}

std::string Document::toString() const {
	std::ostringstream stream;
	stream << "{";
	bool first = true;
	for (const auto& entry : fields_) {
		if (!first) {
			stream << ", ";
		}
		first = false;
		stream << '"' << entry.first << "\": " << entry.second.toString();
	}
	stream << "}";
	return stream.str();
}

} // namespace rata::document
