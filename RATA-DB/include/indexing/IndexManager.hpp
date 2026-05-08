#pragma once

#include "disk/DiskManager.hpp"
#include "document/Value.hpp"
#include "storage/RecordLocation.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace rata::indexing {

class IndexManager {
public:
    explicit IndexManager(std::string dataDirectory = "data");

    void setDataDirectory(const std::string& dataDirectory);
    const std::string& getDataDirectory() const;

    void createIndex(const std::string& collection, const std::string& indexedField,
                     const std::string& indexFile);
    void dropIndex(const std::string& collection, const std::string& indexedField);

    void insertEntry(const std::string& collection, const std::string& indexedField,
                     const document::Value& value, const storage::RecordLocation& location);
    void removeEntry(const std::string& collection, const std::string& indexedField,
                     const document::Value& value, const storage::RecordLocation& location);
    void updateEntry(const std::string& collection, const std::string& indexedField,
                     const document::Value& oldValue, const storage::RecordLocation& oldLocation,
                     const document::Value& newValue, const storage::RecordLocation& newLocation);

    std::vector<storage::RecordLocation> lookup(const std::string& collection,
                                                const std::string& indexedField,
                                                const document::Value& value) const;

    void persistIndex(const std::string& collection, const std::string& indexedField);
    void loadIndex(const std::string& collection, const std::string& indexedField,
                   const std::string& indexFile);

    bool hasIndex(const std::string& collection, const std::string& indexedField) const;

private:
    struct IndexData {
        std::string collectionName;
        std::string indexedField;
        std::string indexFile;
        std::unordered_map<std::string, std::vector<storage::RecordLocation>> entries;
    };

    static std::string indexId(const std::string& collection, const std::string& indexedField);
    static std::string encodeValue(const document::Value& value);
    static bool sameLocation(const storage::RecordLocation& left,
                             const storage::RecordLocation& right);
    static void addLocation(std::vector<storage::RecordLocation>& locations,
                            const storage::RecordLocation& location);
    static void removeLocation(std::vector<storage::RecordLocation>& locations,
                               const storage::RecordLocation& location);

    IndexData& requireIndex(const std::string& collection, const std::string& indexedField);
    const IndexData& requireIndex(const std::string& collection, const std::string& indexedField) const;

    std::string dataDirectory_;
    std::unordered_map<std::string, IndexData> indexes_;
    disk::DiskManager diskManager_;
};

} // namespace rata::indexing
