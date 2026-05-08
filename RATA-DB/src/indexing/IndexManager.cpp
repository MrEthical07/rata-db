#include "indexing/IndexManager.hpp"

#include "serialization/BinaryBuffer.hpp"

#include <algorithm>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace rata::indexing {

namespace {

constexpr std::uint32_t kIndexMagic = 0x58444952U;   // XDIR
constexpr std::uint32_t kIndexFormatVersion = 1U;

} // namespace

IndexManager::IndexManager(std::string dataDirectory) : dataDirectory_(std::move(dataDirectory)) {}

void IndexManager::setDataDirectory(const std::string& dataDirectory) {
    dataDirectory_ = dataDirectory;
    indexes_.clear();
}

const std::string& IndexManager::getDataDirectory() const {
    return dataDirectory_;
}

void IndexManager::createIndex(const std::string& collection, const std::string& indexedField,
                               const std::string& indexFile) {
    if (collection.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }
    if (indexedField.empty()) {
        throw std::invalid_argument("Indexed field cannot be empty.");
    }
    if (indexFile.empty()) {
        throw std::invalid_argument("Index file path cannot be empty.");
    }

    IndexData data;
    data.collectionName = collection;
    data.indexedField = indexedField;
    data.indexFile = indexFile;
    indexes_[indexId(collection, indexedField)] = std::move(data);
    persistIndex(collection, indexedField);
}

void IndexManager::dropIndex(const std::string& collection, const std::string& indexedField) {
    const std::string id = indexId(collection, indexedField);
    auto it = indexes_.find(id);
    if (it == indexes_.end()) {
        return;
    }

    const std::string indexFile = it->second.indexFile;
    indexes_.erase(it);
    if (!indexFile.empty() && diskManager_.fileExists(indexFile)) {
        diskManager_.deleteFile(indexFile);
    }
}

void IndexManager::insertEntry(const std::string& collection, const std::string& indexedField,
                               const document::Value& value, const storage::RecordLocation& location) {
    auto& index = requireIndex(collection, indexedField);
    auto& locations = index.entries[encodeValue(value)];
    addLocation(locations, location);
    persistIndex(collection, indexedField);
}

void IndexManager::removeEntry(const std::string& collection, const std::string& indexedField,
                               const document::Value& value, const storage::RecordLocation& location) {
    auto& index = requireIndex(collection, indexedField);
    const std::string key = encodeValue(value);

    auto entry = index.entries.find(key);
    if (entry == index.entries.end()) {
        return;
    }

    removeLocation(entry->second, location);
    if (entry->second.empty()) {
        index.entries.erase(entry);
    }

    persistIndex(collection, indexedField);
}

void IndexManager::updateEntry(const std::string& collection, const std::string& indexedField,
                               const document::Value& oldValue,
                               const storage::RecordLocation& oldLocation,
                               const document::Value& newValue,
                               const storage::RecordLocation& newLocation) {
    auto& index = requireIndex(collection, indexedField);

    const std::string oldKey = encodeValue(oldValue);
    const std::string newKey = encodeValue(newValue);

    auto oldEntry = index.entries.find(oldKey);
    if (oldEntry != index.entries.end()) {
        removeLocation(oldEntry->second, oldLocation);
        if (oldEntry->second.empty()) {
            index.entries.erase(oldEntry);
        }
    }

    auto& newLocations = index.entries[newKey];
    addLocation(newLocations, newLocation);
    persistIndex(collection, indexedField);
}

std::vector<storage::RecordLocation> IndexManager::lookup(const std::string& collection,
                                                          const std::string& indexedField,
                                                          const document::Value& value) const {
    const auto& index = requireIndex(collection, indexedField);
    const auto it = index.entries.find(encodeValue(value));
    if (it == index.entries.end()) {
        return {};
    }
    return it->second;
}

void IndexManager::persistIndex(const std::string& collection, const std::string& indexedField) {
    const auto& index = requireIndex(collection, indexedField);

    serialization::BinaryBuffer buffer;
    buffer.writeUint32(kIndexMagic);
    buffer.writeUint32(kIndexFormatVersion);
    buffer.writeUint32(static_cast<std::uint32_t>(index.entries.size()));

    std::vector<std::string> keys;
    keys.reserve(index.entries.size());
    for (const auto& entry : index.entries) {
        keys.push_back(entry.first);
    }
    std::sort(keys.begin(), keys.end());

    for (const auto& key : keys) {
        const auto& locations = index.entries.at(key);
        buffer.writeString(key);
        buffer.writeUint32(static_cast<std::uint32_t>(locations.size()));
        for (const auto& location : locations) {
            buffer.writeUint32(location.pageId);
            buffer.writeUint32(location.slotId);
        }
    }

    diskManager_.writeBinaryFile(index.indexFile, buffer.getData());
}

void IndexManager::loadIndex(const std::string& collection, const std::string& indexedField,
                             const std::string& indexFile) {
    if (collection.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }
    if (indexedField.empty()) {
        throw std::invalid_argument("Indexed field cannot be empty.");
    }
    if (indexFile.empty()) {
        throw std::invalid_argument("Index file path cannot be empty.");
    }

    IndexData data;
    data.collectionName = collection;
    data.indexedField = indexedField;
    data.indexFile = indexFile;

    if (diskManager_.fileExists(indexFile)) {
        const auto bytes = diskManager_.readBinaryFile(indexFile);
        if (!bytes.empty()) {
            serialization::BinaryBuffer buffer;
            buffer.writeBytes(bytes);
            buffer.resetCursor();

            const std::uint32_t magic = buffer.readUint32();
            if (magic != kIndexMagic) {
                throw std::runtime_error("Invalid index file magic for: " + indexFile);
            }

            const std::uint32_t version = buffer.readUint32();
            if (version != kIndexFormatVersion) {
                throw std::runtime_error("Unsupported index file version for: " + indexFile);
            }

            const std::uint32_t keyCount = buffer.readUint32();
            for (std::uint32_t i = 0; i < keyCount; ++i) {
                const std::string key = buffer.readString();
                const std::uint32_t locationCount = buffer.readUint32();

                auto& locations = data.entries[key];
                locations.reserve(locationCount);
                for (std::uint32_t j = 0; j < locationCount; ++j) {
                    storage::RecordLocation location;
                    location.pageId = buffer.readUint32();
                    const std::uint32_t rawSlotId = buffer.readUint32();
                    if (rawSlotId > std::numeric_limits<std::uint16_t>::max()) {
                        throw std::runtime_error("Index slot id out of range for: " + indexFile);
                    }
                    location.slotId = static_cast<std::uint16_t>(rawSlotId);
                    addLocation(locations, location);
                }
            }

            if (buffer.getCursor() != buffer.size()) {
                throw std::runtime_error("Index file has trailing bytes: " + indexFile);
            }
        }
    }

    indexes_[indexId(collection, indexedField)] = std::move(data);
    persistIndex(collection, indexedField);
}

bool IndexManager::hasIndex(const std::string& collection, const std::string& indexedField) const {
    return indexes_.find(indexId(collection, indexedField)) != indexes_.end();
}

std::string IndexManager::indexId(const std::string& collection, const std::string& indexedField) {
    return collection + "\t" + indexedField;
}

std::string IndexManager::encodeValue(const document::Value& value) {
    if (value.isInt() || value.isDouble()) {
        const double numeric = value.isInt() ? static_cast<double>(value.asInt()) : value.asDouble();
        std::ostringstream stream;
        stream << std::setprecision(std::numeric_limits<double>::max_digits10) << numeric;
        return "n:" + stream.str();
    }

    if (value.isBool()) {
        return value.asBool() ? "b:1" : "b:0";
    }

    return "s:" + value.asString();
}

bool IndexManager::sameLocation(const storage::RecordLocation& left,
                                const storage::RecordLocation& right) {
    return left.pageId == right.pageId && left.slotId == right.slotId;
}

void IndexManager::addLocation(std::vector<storage::RecordLocation>& locations,
                               const storage::RecordLocation& location) {
    for (const auto& existing : locations) {
        if (sameLocation(existing, location)) {
            return;
        }
    }
    locations.push_back(location);
}

void IndexManager::removeLocation(std::vector<storage::RecordLocation>& locations,
                                  const storage::RecordLocation& location) {
    locations.erase(std::remove_if(locations.begin(), locations.end(),
                                   [&](const storage::RecordLocation& existing) {
                                       return sameLocation(existing, location);
                                   }),
                    locations.end());
}

IndexManager::IndexData& IndexManager::requireIndex(const std::string& collection,
                                                    const std::string& indexedField) {
    const std::string id = indexId(collection, indexedField);
    auto it = indexes_.find(id);
    if (it == indexes_.end()) {
        throw std::runtime_error("Index not loaded: " + collection + "." + indexedField);
    }
    return it->second;
}

const IndexManager::IndexData& IndexManager::requireIndex(const std::string& collection,
                                                          const std::string& indexedField) const {
    const std::string id = indexId(collection, indexedField);
    auto it = indexes_.find(id);
    if (it == indexes_.end()) {
        throw std::runtime_error("Index not loaded: " + collection + "." + indexedField);
    }
    return it->second;
}

} // namespace rata::indexing
