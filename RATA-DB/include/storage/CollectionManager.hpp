#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace rata::disk {
class DiskManager;
}

namespace rata::storage {

struct CollectionInfo {
    std::string name;
    std::string filePath;
    std::uint32_t pageCount = 0;
};

class CollectionManager {
public:
    explicit CollectionManager(std::string dataDirectory = "data");

    void setDataDirectory(const std::string& path);
    const std::string& getDataDirectory() const;

    bool hasCollection(const std::string& name) const;
    bool collectionExists(const std::string& name, disk::DiskManager& disk) const;
    void createCollection(const std::string& name, disk::DiskManager& disk);
    void dropCollection(const std::string& name, disk::DiskManager& disk);
    void loadCollection(const std::string& name, disk::DiskManager& disk);
    void registerCollection(const CollectionInfo& info);
    void clearCollections();
    const CollectionInfo& getCollection(const std::string& name) const;
    std::vector<std::string> listCollections() const;
    void updatePageCount(const std::string& name, std::uint32_t pageCount);

private:
    std::string collectionPath(const std::string& name) const;

    std::unordered_map<std::string, CollectionInfo> collections_;
    std::string dataDirectory_;
};

} // namespace rata::storage
