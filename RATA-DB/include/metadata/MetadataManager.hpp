#pragma once

#include "disk/DiskManager.hpp"
#include "metadata/MetadataTypes.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace rata::metadata {

class MetadataManager {
public:
    explicit MetadataManager(std::string dataDirectory = "data");

    void setDataDirectory(const std::string& dataDirectory);
    const std::string& getDataDirectory() const;

    void registerCollection(const CollectionMetadata& metadata);
    void removeCollection(const std::string& collectionName);
    bool hasCollectionMetadata(const std::string& collectionName) const;
    CollectionMetadata getCollectionMetadata(const std::string& collectionName) const;
    std::vector<CollectionMetadata> listCollectionMetadata() const;

    void registerSchema(const SchemaMetadata& metadata);
    bool hasSchemaMetadata(const std::string& collectionName) const;
    SchemaMetadata getSchemaMetadata(const std::string& collectionName) const;
    void removeSchema(const std::string& collectionName);
    std::vector<SchemaMetadata> listSchemaMetadata() const;

    void registerIndex(const IndexMetadata& metadata);
    std::vector<IndexMetadata> getIndexMetadata(const std::string& collectionName) const;
    bool hasIndexMetadata(const std::string& collectionName, const std::string& indexedField) const;
    void removeIndex(const std::string& collectionName, const std::string& indexedField);
    void removeIndexesForCollection(const std::string& collectionName);

    void saveMetadata();
    void loadMetadata();

private:
    void saveCollections();
    void saveSchemas();
    void saveIndexes();

    void loadCollections();
    void loadSchemas();
    void loadIndexes();

    std::string collectionsPath() const;
    std::string schemasPath() const;
    std::string indexesPath() const;

    std::string metadataDirectoryPath() const;

    static std::vector<std::string> split(const std::string& value, char delimiter);
    static std::string escapeToken(const std::string& value);
    static std::string unescapeToken(const std::string& value);

    std::string dataDirectory_;
    std::unordered_map<std::string, CollectionMetadata> collections_;
    std::unordered_map<std::string, SchemaMetadata> schemas_;
    std::unordered_map<std::string, std::vector<IndexMetadata>> indexes_;
    disk::DiskManager diskManager_;
};

} // namespace rata::metadata
