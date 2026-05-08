#include "api/Database.hpp"
#include "query/QueryEngine.hpp"

#include <stdexcept>
#include <utility>

namespace rata::api {

Database::Database(std::string dataDirectory) : storageEngine_(std::move(dataDirectory)) {}

void Database::open(const std::string& dataDirectory) {
	storageEngine_.setDataDirectory(dataDirectory);
	storageEngine_.initialize();
	isOpen_ = true;
}

void Database::close() {
	storageEngine_.flush();
	isOpen_ = false;
}

bool Database::isOpen() const {
	return isOpen_;
}

void Database::createCollection(const std::string& name) {
	ensureOpen();
	storageEngine_.createCollection(name);
}

void Database::dropCollection(const std::string& name) {
	ensureOpen();
	storageEngine_.dropCollection(name);
}

void Database::createIndex(const std::string& collection, const std::string& indexedField) {
	ensureOpen();
	storageEngine_.registerIndex(collection, indexedField);
}

std::vector<std::string> Database::listCollections() const {
	ensureOpen();
	return storageEngine_.listCollections();
}

storage::RecordLocation Database::insert(const std::string& collection,
										 const document::Document& document) {
	ensureOpen();
	return storageEngine_.insertDocument(collection, document);
}

document::Document Database::get(const std::string& collection,
								 const storage::RecordLocation& location) {
	ensureOpen();
	return storageEngine_.getDocument(collection, location);
}

storage::RecordLocation Database::update(const std::string& collection,
										 const storage::RecordLocation& location,
										 const document::Document& document) {
	ensureOpen();
	return storageEngine_.updateDocument(collection, location, document);
}

void Database::remove(const std::string& collection, const storage::RecordLocation& location) {
	ensureOpen();
	storageEngine_.deleteDocument(collection, location);
}

std::vector<document::Document> Database::find(const std::string& collection,
											   const query::Query& query) {
	ensureOpen();
	query::QueryEngine engine(storageEngine_);
	return engine.findDocuments(collection, query);
}

query::ExplainResult Database::explain(const std::string& collection, const query::Query& query) {
	ensureOpen();
	query::QueryEngine engine(storageEngine_);
	return engine.explainQuery(collection, query);
}

void Database::setSchema(const std::string& collection, const schema::Schema& schema) {
	ensureOpen();
	storageEngine_.setSchema(collection, schema);
}

std::vector<metadata::IndexMetadata> Database::getIndexMetadata(const std::string& collection) const {
	ensureOpen();
	return storageEngine_.getIndexMetadata(collection);
}

std::vector<versioning::VersionEntry> Database::getVersions(const std::string& collection,
															const std::string& documentId) {
	ensureOpen();
	return storageEngine_.getVersions(collection, documentId);
}

versioning::VersionEntry Database::getVersion(const std::string& collection,
											  const std::string& documentId,
											  std::uint32_t version) {
	ensureOpen();
	return storageEngine_.getVersion(collection, documentId, version);
}

void Database::flush() {
	ensureOpen();
	storageEngine_.flush();
}

void Database::ensureOpen() const {
	if (!isOpen_) {
		throw std::runtime_error("Database is not open.");
	}
}

} // namespace rata::api
