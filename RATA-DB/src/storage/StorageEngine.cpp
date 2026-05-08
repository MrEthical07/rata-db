#include "storage/StorageEngine.hpp"

#include "storage/Page.hpp"

#include <chrono>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace rata::storage {

StorageEngine::StorageEngine(std::string dataDirectory)
    : collectionManager_(dataDirectory),
      versionManager_(dataDirectory),
      metadataManager_(dataDirectory),
      indexManager_(std::move(dataDirectory)) {}

void StorageEngine::initialize() {
    collectionManager_.clearCollections();
    schemaManager_.clear();

    metadataManager_.loadMetadata();
    restoreCollectionRegistry();
    restoreSchemaRegistry();
    restoreIndexRegistry();
    metadataManager_.saveMetadata();
}

void StorageEngine::setDataDirectory(const std::string& path) {
    collectionManager_.setDataDirectory(path);
    versionManager_.setDataDirectory(path);
    metadataManager_.setDataDirectory(path);
    indexManager_.setDataDirectory(path);
    schemaManager_.clear();
}

const std::string& StorageEngine::getDataDirectory() const {
    return collectionManager_.getDataDirectory();
}

void StorageEngine::createCollection(const std::string& name) {
    collectionManager_.createCollection(name, diskManager_);
    syncCollectionMetadata(name);
}

void StorageEngine::dropCollection(const std::string& name) {
    const auto indexes = metadataManager_.getIndexMetadata(name);
    for (const auto& index : indexes) {
        indexManager_.dropIndex(name, index.indexedField);
    }

    collectionManager_.dropCollection(name, diskManager_);
    versionManager_.clearHistory(name);
    schemaManager_.removeSchema(name);
    metadataManager_.removeCollection(name);
    metadataManager_.saveMetadata();
}

bool StorageEngine::collectionExists(const std::string& name) {
    return collectionManager_.collectionExists(name, diskManager_);
}

std::vector<std::string> StorageEngine::listCollections() const {
    return collectionManager_.listCollections();
}

void StorageEngine::loadCollection(const std::string& name) {
    collectionManager_.loadCollection(name, diskManager_);
}

RecordLocation StorageEngine::insertDocument(const std::string& collection,
                                             const document::Document& document) {
    document::Document candidate = document;
    auto metadata = candidate.getMetadata();

    if (metadata.documentId.empty()) {
        metadata.documentId = generateDocumentId();
    }

    const std::uint64_t now = currentTimestamp();
    metadata.version = 1;
    metadata.isDeleted = false;
    if (metadata.createdAt == 0) {
        metadata.createdAt = now;
    }
    if (metadata.updatedAt == 0) {
        metadata.updatedAt = now;
    }
    candidate.setMetadata(metadata);

    schemaManager_.validateDocument(collection, candidate);
    const RecordLocation location = writeDocumentRecord(collection, candidate);
    insertIndexedEntriesForDocument(collection, candidate, location);
    versionManager_.storeVersion(collection, candidate);
    syncCollectionMetadata(collection);
    return location;
}

document::Document StorageEngine::getDocument(const std::string& collection,
                                              const RecordLocation& location) {
    ensureCollectionLoaded(collection);
    const auto& info = collectionManager_.getCollection(collection);

    diskManager_.openFile(info.filePath);
    try {
        const std::uint32_t pageCount = diskManager_.getPageCount();
        if (location.pageId >= pageCount) {
            throw std::out_of_range("Page id out of range.");
        }

        Page::PageBuffer pageBuffer{};
        diskManager_.readPage(location.pageId, pageBuffer);

        Page page;
        page.deserializePage(pageBuffer);
        auto record = page.getRecord(location.slotId);

        serialization::BinaryBuffer recordBuffer;
        recordBuffer.writeBytes(record);
        recordBuffer.resetCursor();
        auto document = deserializer_.deserializeDocument(recordBuffer);
        diskManager_.closeFile();
        return document;
    } catch (const std::exception&) {
        diskManager_.closeFile();
        throw;
    }
}

RecordLocation StorageEngine::updateDocument(const std::string& collection,
                                             const RecordLocation& location,
                                             const document::Document& document) {
    const document::Document current = getDocument(collection, location);
    document::Document candidate = document;

    const auto& currentMetadata = current.getMetadata();
    if (currentMetadata.documentId.empty()) {
        throw std::runtime_error("Existing document is missing document id.");
    }

    auto candidateMetadata = candidate.getMetadata();
    const std::uint64_t now = currentTimestamp();
    candidateMetadata.documentId = currentMetadata.documentId;
    candidateMetadata.version = currentMetadata.version + 1;
    candidateMetadata.isDeleted = false;
    candidateMetadata.createdAt = currentMetadata.createdAt == 0 ? now : currentMetadata.createdAt;
    candidateMetadata.updatedAt = now;
    candidate.setMetadata(candidateMetadata);

    schemaManager_.validateDocument(collection, candidate);
    versionManager_.storeVersion(collection, current);

    // Corrective ordering for failure safety: write new first, then remove old.
    const RecordLocation updatedLocation = writeDocumentRecord(collection, candidate);
    insertIndexedEntriesForDocument(collection, candidate, updatedLocation);
    deleteDocumentRecord(collection, location);
    removeIndexedEntriesForDocument(collection, current, location);

    versionManager_.storeVersion(collection, candidate);
    syncCollectionMetadata(collection);
    return updatedLocation;
}

void StorageEngine::deleteDocument(const std::string& collection, const RecordLocation& location) {
    const document::Document current = getDocument(collection, location);
    versionManager_.storeVersion(collection, current);
    deleteDocumentRecord(collection, location);
    removeIndexedEntriesForDocument(collection, current, location);
}

std::vector<document::Document> StorageEngine::scanDocuments(const std::string& collection) {
    return scanDocumentsWithStats(collection).documents;
}

StorageEngine::ScanResult StorageEngine::scanDocumentsWithStats(const std::string& collection) {
    const EntryScanResult entryScan = scanDocumentEntriesWithStats(collection);

    ScanResult result;
    result.scannedPages = entryScan.scannedPages;
    result.scannedRecords = entryScan.scannedRecords;
    result.documents.reserve(entryScan.entries.size());
    for (const auto& entry : entryScan.entries) {
        result.documents.push_back(entry.document);
    }
    return result;
}

std::vector<StorageEngine::DocumentEntry> StorageEngine::scanDocumentEntries(const std::string& collection) {
    return scanDocumentEntriesWithStats(collection).entries;
}

StorageEngine::EntryScanResult StorageEngine::scanDocumentEntriesWithStats(const std::string& collection) {
    ensureCollectionLoaded(collection);
    const auto& info = collectionManager_.getCollection(collection);

    diskManager_.openFile(info.filePath);
    try {
        const std::uint32_t pageCount = diskManager_.getPageCount();

        EntryScanResult result;
        for (std::uint32_t pageId = 0; pageId < pageCount; ++pageId) {
            ++result.scannedPages;

            Page::PageBuffer pageBuffer{};
            diskManager_.readPage(pageId, pageBuffer);

            Page page;
            page.deserializePage(pageBuffer);

            const std::uint16_t slotCount = page.getSlotCount();
            for (std::uint16_t slotId = 0; slotId < slotCount; ++slotId) {
                const Slot& slot = page.getSlot(slotId);
                if (!slot.isOccupied) {
                    continue;
                }

                ++result.scannedRecords;
                auto record = page.getRecord(slotId);
                serialization::BinaryBuffer recordBuffer;
                recordBuffer.writeBytes(record);
                recordBuffer.resetCursor();

                DocumentEntry entry;
                entry.location = RecordLocation{pageId, slotId};
                entry.document = deserializer_.deserializeDocument(recordBuffer);
                result.entries.push_back(std::move(entry));
            }
        }

        diskManager_.closeFile();
        return result;
    } catch (const std::exception&) {
        diskManager_.closeFile();
        throw;
    }
}

std::optional<document::Document> StorageEngine::tryGetDocument(const std::string& collection,
                                                                const RecordLocation& location) {
    try {
        return getDocument(collection, location);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::vector<RecordLocation> StorageEngine::lookupIndexedLocations(const std::string& collection,
                                                                  const std::string& indexedField,
                                                                  const document::Value& value) const {
    if (!indexManager_.hasIndex(collection, indexedField)) {
        return {};
    }
    return indexManager_.lookup(collection, indexedField, value);
}

void StorageEngine::setSchema(const std::string& collection, const schema::Schema& schema) {
    ensureCollectionLoaded(collection);
    schemaManager_.setSchema(collection, schema);

    metadata::SchemaMetadata schemaMetadata;
    schemaMetadata.collectionName = collection;
    schemaMetadata.schemaMode = schema.getMode();
    for (const auto& entry : schema.getFields()) {
        const auto& field = entry.second;
        schemaMetadata.schemaFields.push_back(
            metadata::SchemaMetadataField{field.name, field.type, field.required});
    }

    metadataManager_.registerSchema(schemaMetadata);
    metadataManager_.saveMetadata();
}

const schema::Schema& StorageEngine::getSchema(const std::string& collection) const {
    return schemaManager_.getSchema(collection);
}

bool StorageEngine::hasSchema(const std::string& collection) const {
    return schemaManager_.hasSchema(collection);
}

void StorageEngine::registerIndex(const std::string& collection, const std::string& indexedField) {
    ensureCollectionLoaded(collection);
    if (indexedField.empty()) {
        throw std::invalid_argument("Indexed field cannot be empty.");
    }

    if (metadataManager_.hasIndexMetadata(collection, indexedField)) {
        for (const auto& index : metadataManager_.getIndexMetadata(collection)) {
            if (index.indexedField == indexedField && !indexManager_.hasIndex(collection, indexedField)) {
                indexManager_.loadIndex(collection, indexedField, index.indexFile);
            }
        }
        return;
    }

    const std::string indexFile = indexFilePath(collection, indexedField);
    metadataManager_.registerIndex(metadata::IndexMetadata{collection, indexedField, indexFile});
    metadataManager_.saveMetadata();
    indexManager_.createIndex(collection, indexedField, indexFile);

    const auto entries = scanDocumentEntries(collection);
    for (const auto& entry : entries) {
        if (entry.document.hasField(indexedField)) {
            indexManager_.insertEntry(collection, indexedField, entry.document.getField(indexedField),
                                      entry.location);
        }
    }
}

std::vector<metadata::IndexMetadata> StorageEngine::getIndexMetadata(const std::string& collection) const {
    return metadataManager_.getIndexMetadata(collection);
}

bool StorageEngine::hasIndex(const std::string& collection, const std::string& indexedField) const {
    return metadataManager_.hasIndexMetadata(collection, indexedField);
}

std::vector<versioning::VersionEntry> StorageEngine::getVersions(const std::string& collection,
                                                                 const std::string& documentId) {
    ensureCollectionLoaded(collection);
    return versionManager_.getVersions(collection, documentId);
}

versioning::VersionEntry StorageEngine::getVersion(const std::string& collection,
                                                   const std::string& documentId,
                                                   std::uint32_t version) {
    ensureCollectionLoaded(collection);
    return versionManager_.getVersion(collection, documentId, version);
}

void StorageEngine::flush() {
    diskManager_.closeFile();
    metadataManager_.saveMetadata();
}

void StorageEngine::ensureCollectionLoaded(const std::string& name) {
    if (!collectionManager_.hasCollection(name)) {
        collectionManager_.loadCollection(name, diskManager_);
    }
}

RecordLocation StorageEngine::writeDocumentRecord(const std::string& collection,
                                                  const document::Document& document) {
    ensureCollectionLoaded(collection);
    const auto& info = collectionManager_.getCollection(collection);

    diskManager_.openFile(info.filePath);
    try {
        const serialization::BinaryBuffer buffer = serializer_.serializeDocument(document);
        const auto& data = buffer.getData();
        std::vector<std::uint8_t> record(data.begin(), data.end());

        const std::uint32_t pageCount = diskManager_.getPageCount();
        for (std::uint32_t pageId = 0; pageId < pageCount; ++pageId) {
            Page::PageBuffer pageBuffer{};
            diskManager_.readPage(pageId, pageBuffer);
            Page page;
            page.deserializePage(pageBuffer);

            if (page.hasSpaceFor(record.size())) {
                const auto slotId = page.insertRecord(record);
                diskManager_.writePage(pageId, page.serializePage());
                diskManager_.closeFile();
                return RecordLocation{pageId, slotId};
            }
        }

        const std::uint32_t pageId = diskManager_.allocatePage();
        Page page;
        page.initialize(pageId);
        const auto slotId = page.insertRecord(record);
        diskManager_.writePage(pageId, page.serializePage());

        collectionManager_.updatePageCount(collection, diskManager_.getPageCount());
        diskManager_.closeFile();
        return RecordLocation{pageId, slotId};
    } catch (const std::exception&) {
        diskManager_.closeFile();
        throw;
    }
}

void StorageEngine::deleteDocumentRecord(const std::string& collection, const RecordLocation& location) {
    ensureCollectionLoaded(collection);
    const auto& info = collectionManager_.getCollection(collection);

    diskManager_.openFile(info.filePath);
    try {
        const std::uint32_t pageCount = diskManager_.getPageCount();
        if (location.pageId >= pageCount) {
            throw std::out_of_range("Page id out of range.");
        }

        Page::PageBuffer pageBuffer{};
        diskManager_.readPage(location.pageId, pageBuffer);

        Page page;
        page.deserializePage(pageBuffer);
        const Slot& slot = page.getSlot(location.slotId);
        if (!slot.isOccupied) {
            throw std::runtime_error("Slot is not occupied.");
        }

        page.deleteRecord(location.slotId);
        diskManager_.writePage(location.pageId, page.serializePage());
        diskManager_.closeFile();
    } catch (const std::exception&) {
        diskManager_.closeFile();
        throw;
    }
}

void StorageEngine::insertIndexedEntriesForDocument(const std::string& collection,
                                                    const document::Document& document,
                                                    const RecordLocation& location) {
    for (const auto& index : metadataManager_.getIndexMetadata(collection)) {
        if (!document.hasField(index.indexedField)) {
            continue;
        }

        if (!indexManager_.hasIndex(collection, index.indexedField)) {
            indexManager_.loadIndex(collection, index.indexedField, index.indexFile);
        }

        indexManager_.insertEntry(collection, index.indexedField, document.getField(index.indexedField),
                                  location);
    }
}

void StorageEngine::removeIndexedEntriesForDocument(const std::string& collection,
                                                    const document::Document& document,
                                                    const RecordLocation& location) {
    for (const auto& index : metadataManager_.getIndexMetadata(collection)) {
        if (!document.hasField(index.indexedField)) {
            continue;
        }

        if (!indexManager_.hasIndex(collection, index.indexedField)) {
            indexManager_.loadIndex(collection, index.indexedField, index.indexFile);
        }

        indexManager_.removeEntry(collection, index.indexedField, document.getField(index.indexedField),
                                  location);
    }
}

std::string StorageEngine::indexFilePath(const std::string& collection,
                                         const std::string& indexedField) const {
    return getDataDirectory() + "/" + collection + "_" + indexedField + ".ridx";
}

void StorageEngine::restoreCollectionRegistry() {
    auto collections = metadataManager_.listCollectionMetadata();
    for (auto& metadata : collections) {
        if (!diskManager_.fileExists(metadata.collectionFile)) {
            throw std::runtime_error("Collection file missing for metadata entry: "
                                     + metadata.collectionName);
        }

        diskManager_.openFile(metadata.collectionFile);
        std::uint32_t pageCount = 0;
        try {
            pageCount = diskManager_.getPageCount();
            diskManager_.closeFile();
        } catch (const std::exception&) {
            diskManager_.closeFile();
            throw;
        }

        CollectionInfo info;
        info.name = metadata.collectionName;
        info.filePath = metadata.collectionFile;
        info.pageCount = pageCount;
        collectionManager_.registerCollection(info);

        if (metadata.pageCount != pageCount) {
            metadata.pageCount = pageCount;
            metadataManager_.registerCollection(metadata);
        }
    }
}

void StorageEngine::restoreSchemaRegistry() {
    for (const auto& schemaMetadata : metadataManager_.listSchemaMetadata()) {
        schema::Schema schema(schemaMetadata.schemaMode);
        for (const auto& field : schemaMetadata.schemaFields) {
            schema.addField(field.fieldName, field.fieldType, field.required);
        }
        schemaManager_.setSchema(schemaMetadata.collectionName, schema);
    }
}

void StorageEngine::restoreIndexRegistry() {
    std::unordered_map<std::string, std::vector<DocumentEntry>> entriesCache;

    for (const auto& collection : metadataManager_.listCollectionMetadata()) {
        for (const auto& index : metadataManager_.getIndexMetadata(collection.collectionName)) {
            bool needsRebuild = true;
            if (diskManager_.fileExists(index.indexFile)) {
                needsRebuild = diskManager_.readBinaryFile(index.indexFile).empty();
            }

            indexManager_.loadIndex(index.collectionName, index.indexedField, index.indexFile);

            if (!needsRebuild) {
                continue;
            }

            if (entriesCache.find(index.collectionName) == entriesCache.end()) {
                entriesCache[index.collectionName] = scanDocumentEntries(index.collectionName);
            }

            for (const auto& entry : entriesCache[index.collectionName]) {
                if (!entry.document.hasField(index.indexedField)) {
                    continue;
                }

                indexManager_.insertEntry(index.collectionName, index.indexedField,
                                          entry.document.getField(index.indexedField),
                                          entry.location);
            }
        }
    }
}

void StorageEngine::syncCollectionMetadata(const std::string& collection) {
    const auto& info = collectionManager_.getCollection(collection);

    std::uint64_t createdAt = currentTimestamp();
    if (metadataManager_.hasCollectionMetadata(collection)) {
        createdAt = metadataManager_.getCollectionMetadata(collection).creationTimestamp;
    }

    metadataManager_.registerCollection(
        metadata::CollectionMetadata{collection, info.filePath, info.pageCount, createdAt});
    metadataManager_.saveMetadata();
}

std::string StorageEngine::generateDocumentId() {
    return "doc-" + std::to_string(currentTimestamp()) + "-" + std::to_string(generatedDocumentCounter_++);
}

std::uint64_t StorageEngine::currentTimestamp() const {
    const auto now = std::chrono::system_clock::now();
    const auto epoch = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
    return static_cast<std::uint64_t>(epoch.count());
}

} // namespace rata::storage
