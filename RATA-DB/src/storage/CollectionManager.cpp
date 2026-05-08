#include "storage/CollectionManager.hpp"

#include "disk/DiskManager.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rata::storage {

CollectionManager::CollectionManager(std::string dataDirectory) : dataDirectory_(std::move(dataDirectory)) {}

void CollectionManager::setDataDirectory(const std::string& path) {
    dataDirectory_ = path;
    collections_.clear();
}

const std::string& CollectionManager::getDataDirectory() const {
    return dataDirectory_;
}

bool CollectionManager::hasCollection(const std::string& name) const {
    return collections_.find(name) != collections_.end();
}

bool CollectionManager::collectionExists(const std::string& name, disk::DiskManager& disk) const {
    if (hasCollection(name)) {
        return true;
    }
    return disk.fileExists(collectionPath(name));
}

void CollectionManager::createCollection(const std::string& name, disk::DiskManager& disk) {
    if (collectionExists(name, disk)) {
        throw std::runtime_error("Collection already exists: " + name);
    }

    const std::string path = collectionPath(name);
    disk.createFile(path);
    std::uint32_t pageCount = disk.getPageCount();
    disk.closeFile();

    CollectionInfo info;
    info.name = name;
    info.filePath = path;
    info.pageCount = pageCount;
    collections_[name] = info;
}

void CollectionManager::dropCollection(const std::string& name, disk::DiskManager& disk) {
    if (!collectionExists(name, disk)) {
        throw std::runtime_error("Collection does not exist: " + name);
    }

    disk.deleteFile(collectionPath(name));
    collections_.erase(name);
}

void CollectionManager::loadCollection(const std::string& name, disk::DiskManager& disk) {
    if (hasCollection(name)) {
        return;
    }

    const std::string path = collectionPath(name);
    if (!disk.fileExists(path)) {
        throw std::runtime_error("Collection file not found: " + name);
    }

    disk.openFile(path);
    std::uint32_t pageCount = disk.getPageCount();
    disk.closeFile();

    CollectionInfo info;
    info.name = name;
    info.filePath = path;
    info.pageCount = pageCount;
    collections_[name] = info;
}

void CollectionManager::registerCollection(const CollectionInfo& info) {
    if (info.name.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }
    if (info.filePath.empty()) {
        throw std::invalid_argument("Collection file path cannot be empty.");
    }
    collections_[info.name] = info;
}

void CollectionManager::clearCollections() {
    collections_.clear();
}

const CollectionInfo& CollectionManager::getCollection(const std::string& name) const {
    auto it = collections_.find(name);
    if (it == collections_.end()) {
        throw std::runtime_error("Collection not loaded: " + name);
    }
    return it->second;
}

std::vector<std::string> CollectionManager::listCollections() const {
    std::vector<std::string> names;
    names.reserve(collections_.size());
    for (const auto& entry : collections_) {
        names.push_back(entry.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

void CollectionManager::updatePageCount(const std::string& name, std::uint32_t pageCount) {
    auto it = collections_.find(name);
    if (it == collections_.end()) {
        throw std::runtime_error("Collection not loaded: " + name);
    }
    it->second.pageCount = pageCount;
}

std::string CollectionManager::collectionPath(const std::string& name) const {
    return dataDirectory_ + "/" + name + ".rcol";
}

} // namespace rata::storage
