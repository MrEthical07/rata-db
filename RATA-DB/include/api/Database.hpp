#pragma once

#include "document/Document.hpp"
#include "metadata/MetadataTypes.hpp"
#include "query/ExplainResult.hpp"
#include "query/Query.hpp"
#include "schema/Schema.hpp"
#include "storage/RecordLocation.hpp"
#include "storage/StorageEngine.hpp"
#include "versioning/VersionEntry.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace rata::api {

class Database {
public:
    Database() = default;
    explicit Database(std::string dataDirectory);

    void open(const std::string& dataDirectory = "data");
    void close();
    bool isOpen() const;

    void createCollection(const std::string& name);
    void dropCollection(const std::string& name);
    void createIndex(const std::string& collection, const std::string& indexedField);
    std::vector<std::string> listCollections() const;

    storage::RecordLocation insert(const std::string& collection, const document::Document& document);
    document::Document get(const std::string& collection, const storage::RecordLocation& location);
    storage::RecordLocation update(const std::string& collection, const storage::RecordLocation& location,
                                   const document::Document& document);
    void remove(const std::string& collection, const storage::RecordLocation& location);
    std::vector<document::Document> find(const std::string& collection, const query::Query& query);
    query::ExplainResult explain(const std::string& collection, const query::Query& query);

    void setSchema(const std::string& collection, const schema::Schema& schema);
    std::vector<metadata::IndexMetadata> getIndexMetadata(const std::string& collection) const;
    std::vector<versioning::VersionEntry> getVersions(const std::string& collection,
                                                       const std::string& documentId);
    versioning::VersionEntry getVersion(const std::string& collection, const std::string& documentId,
                                        std::uint32_t version);

    void flush();

private:
    void ensureOpen() const;

    storage::StorageEngine storageEngine_;
    bool isOpen_ = false;
};

} // namespace rata::api
