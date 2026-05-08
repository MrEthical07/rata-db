#pragma once

#include "disk/DiskManager.hpp"
#include "document/Document.hpp"
#include "indexing/IndexManager.hpp"
#include "metadata/MetadataManager.hpp"
#include "metadata/MetadataTypes.hpp"
#include "schema/SchemaManager.hpp"
#include "serialization/Deserializer.hpp"
#include "serialization/Serializer.hpp"
#include "storage/CollectionManager.hpp"
#include "storage/RecordLocation.hpp"
#include "versioning/VersionManager.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace rata::storage {

class StorageEngine {
public:
    struct DocumentEntry {
        RecordLocation location;
        document::Document document;
    };

    struct ScanResult {
        std::vector<document::Document> documents;
        std::size_t scannedPages = 0;
        std::size_t scannedRecords = 0;
    };

    struct EntryScanResult {
        std::vector<DocumentEntry> entries;
        std::size_t scannedPages = 0;
        std::size_t scannedRecords = 0;
    };

    explicit StorageEngine(std::string dataDirectory = "data");

    void initialize();

    void setDataDirectory(const std::string& path);
    const std::string& getDataDirectory() const;

    void createCollection(const std::string& name);
    void dropCollection(const std::string& name);
    bool collectionExists(const std::string& name);
    std::vector<std::string> listCollections() const;
    void loadCollection(const std::string& name);

    RecordLocation insertDocument(const std::string& collection, const document::Document& document);
    document::Document getDocument(const std::string& collection, const RecordLocation& location);
    RecordLocation updateDocument(const std::string& collection, const RecordLocation& location,
                                  const document::Document& document);
    void deleteDocument(const std::string& collection, const RecordLocation& location);

    std::vector<document::Document> scanDocuments(const std::string& collection);
    ScanResult scanDocumentsWithStats(const std::string& collection);
    std::vector<DocumentEntry> scanDocumentEntries(const std::string& collection);
    EntryScanResult scanDocumentEntriesWithStats(const std::string& collection);
    std::optional<document::Document> tryGetDocument(const std::string& collection,
                                                     const RecordLocation& location);
    std::vector<RecordLocation> lookupIndexedLocations(const std::string& collection,
                                                       const std::string& indexedField,
                                                       const document::Value& value) const;

    void setSchema(const std::string& collection, const schema::Schema& schema);
    const schema::Schema& getSchema(const std::string& collection) const;
    bool hasSchema(const std::string& collection) const;

    void registerIndex(const std::string& collection, const std::string& indexedField);
    std::vector<metadata::IndexMetadata> getIndexMetadata(const std::string& collection) const;
    bool hasIndex(const std::string& collection, const std::string& indexedField) const;

    std::vector<versioning::VersionEntry> getVersions(const std::string& collection,
                                                       const std::string& documentId);
    versioning::VersionEntry getVersion(const std::string& collection, const std::string& documentId,
                                        std::uint32_t version);

    void flush();

private:
    void ensureCollectionLoaded(const std::string& name);
    RecordLocation writeDocumentRecord(const std::string& collection, const document::Document& document);
    void deleteDocumentRecord(const std::string& collection, const RecordLocation& location);
    void insertIndexedEntriesForDocument(const std::string& collection,
                                         const document::Document& document,
                                         const RecordLocation& location);
    void removeIndexedEntriesForDocument(const std::string& collection,
                                         const document::Document& document,
                                         const RecordLocation& location);
    std::string indexFilePath(const std::string& collection, const std::string& indexedField) const;
    void restoreCollectionRegistry();
    void restoreSchemaRegistry();
    void restoreIndexRegistry();
    void syncCollectionMetadata(const std::string& collection);
    std::string generateDocumentId();
    std::uint64_t currentTimestamp() const;

    CollectionManager collectionManager_;
    disk::DiskManager diskManager_;
    serialization::Serializer serializer_;
    serialization::Deserializer deserializer_;
    schema::SchemaManager schemaManager_;
    versioning::VersionManager versionManager_;
    metadata::MetadataManager metadataManager_;
    indexing::IndexManager indexManager_;
    std::uint64_t generatedDocumentCounter_ = 1;
};

} // namespace rata::storage
