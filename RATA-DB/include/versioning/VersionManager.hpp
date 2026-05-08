#pragma once

#include "disk/DiskManager.hpp"
#include "document/Document.hpp"
#include "serialization/Deserializer.hpp"
#include "serialization/Serializer.hpp"
#include "versioning/VersionEntry.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace rata::versioning {

class VersionManager {
public:
    explicit VersionManager(std::string dataDirectory = "data");

    void setDataDirectory(const std::string& dataDirectory);
    const std::string& getDataDirectory() const;

    void storeVersion(const std::string& collection, const document::Document& document);
    std::vector<VersionEntry> getVersions(const std::string& collection, const std::string& documentId);
    VersionEntry getVersion(const std::string& collection, const std::string& documentId,
                            std::uint32_t version);
    void clearHistory(const std::string& collection);

private:
    struct CollectionHistory {
        bool loaded = false;
        std::vector<VersionEntry> entries;
    };

    void ensureLoaded(const std::string& collection);
    void loadHistory(const std::string& collection);
    void persistHistory(const std::string& collection);
    std::string historyPath(const std::string& collection) const;
    bool hasVersion(const std::vector<VersionEntry>& entries, const std::string& documentId,
                    std::uint32_t version) const;
    std::uint64_t currentTimestamp() const;

    std::string dataDirectory_;
    std::unordered_map<std::string, CollectionHistory> histories_;
    disk::DiskManager diskManager_;
    serialization::Serializer serializer_;
    serialization::Deserializer deserializer_;
};

} // namespace rata::versioning
