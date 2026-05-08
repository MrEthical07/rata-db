#include "versioning/VersionManager.hpp"

#include "serialization/BinaryBuffer.hpp"

#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rata::versioning {

namespace {

constexpr std::uint32_t kHistoryMagic = 0x52485354U;   // RHST
constexpr std::uint32_t kHistoryFormatVersion = 1U;

} // namespace

VersionManager::VersionManager(std::string dataDirectory) : dataDirectory_(std::move(dataDirectory)) {}

void VersionManager::setDataDirectory(const std::string& dataDirectory) {
    dataDirectory_ = dataDirectory;
    histories_.clear();
}

const std::string& VersionManager::getDataDirectory() const {
    return dataDirectory_;
}

void VersionManager::storeVersion(const std::string& collection, const document::Document& document) {
    if (collection.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }

    const document::DocumentMetadata& metadata = document.getMetadata();
    if (metadata.documentId.empty()) {
        throw std::runtime_error("Document id is required for version tracking.");
    }
    if (metadata.version > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error("Document version exceeds supported range.");
    }

    ensureLoaded(collection);
    auto& entries = histories_[collection].entries;

    const std::uint32_t version = static_cast<std::uint32_t>(metadata.version);
    if (hasVersion(entries, metadata.documentId, version)) {
        return;
    }

    VersionEntry entry;
    entry.documentId = metadata.documentId;
    entry.version = version;
    entry.timestamp = metadata.updatedAt == 0 ? currentTimestamp() : metadata.updatedAt;
    entry.document = document;
    entries.push_back(entry);

    persistHistory(collection);
}

std::vector<VersionEntry> VersionManager::getVersions(const std::string& collection,
                                                      const std::string& documentId) {
    if (collection.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }
    if (documentId.empty()) {
        throw std::invalid_argument("Document id cannot be empty.");
    }

    ensureLoaded(collection);

    std::vector<VersionEntry> versions;
    for (const auto& entry : histories_[collection].entries) {
        if (entry.documentId == documentId) {
            versions.push_back(entry);
        }
    }

    std::sort(versions.begin(), versions.end(),
              [](const VersionEntry& left, const VersionEntry& right) { return left.version < right.version; });
    return versions;
}

VersionEntry VersionManager::getVersion(const std::string& collection, const std::string& documentId,
                                        std::uint32_t version) {
    auto versions = getVersions(collection, documentId);
    for (const auto& entry : versions) {
        if (entry.version == version) {
            return entry;
        }
    }

    throw std::runtime_error("Version not found for document: " + documentId);
}

void VersionManager::clearHistory(const std::string& collection) {
    if (collection.empty()) {
        throw std::invalid_argument("Collection name cannot be empty.");
    }

    histories_.erase(collection);
    const std::string path = historyPath(collection);
    if (diskManager_.fileExists(path)) {
        diskManager_.deleteFile(path);
    }
}

void VersionManager::ensureLoaded(const std::string& collection) {
    auto it = histories_.find(collection);
    if (it != histories_.end() && it->second.loaded) {
        return;
    }

    loadHistory(collection);
}

void VersionManager::loadHistory(const std::string& collection) {
    CollectionHistory history;
    history.loaded = true;

    const std::string path = historyPath(collection);
    if (!diskManager_.fileExists(path)) {
        histories_[collection] = std::move(history);
        return;
    }

    auto data = diskManager_.readBinaryFile(path);
    if (data.empty()) {
        histories_[collection] = std::move(history);
        return;
    }

    serialization::BinaryBuffer buffer;
    buffer.writeBytes(data);
    buffer.resetCursor();

    const std::uint32_t magic = buffer.readUint32();
    if (magic != kHistoryMagic) {
        throw std::runtime_error("Invalid history file magic: " + path);
    }

    const std::uint32_t formatVersion = buffer.readUint32();
    if (formatVersion != kHistoryFormatVersion) {
        throw std::runtime_error("Unsupported history format version: " + path);
    }

    const std::uint32_t count = buffer.readUint32();
    history.entries.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        VersionEntry entry;
        entry.documentId = buffer.readString();
        entry.version = buffer.readUint32();
        entry.timestamp = buffer.readUint64();

        const std::uint32_t payloadSize = buffer.readUint32();
        std::vector<std::uint8_t> payload(payloadSize);
        for (std::uint32_t j = 0; j < payloadSize; ++j) {
            payload[j] = buffer.readUint8();
        }

        serialization::BinaryBuffer documentBuffer;
        documentBuffer.writeBytes(payload);
        documentBuffer.resetCursor();
        entry.document = deserializer_.deserializeDocument(documentBuffer);

        history.entries.push_back(std::move(entry));
    }

    if (buffer.getCursor() != buffer.size()) {
        throw std::runtime_error("History file has trailing bytes: " + path);
    }

    histories_[collection] = std::move(history);
}

void VersionManager::persistHistory(const std::string& collection) {
    auto it = histories_.find(collection);
    if (it == histories_.end()) {
        throw std::runtime_error("History not loaded for collection: " + collection);
    }

    serialization::BinaryBuffer buffer;
    buffer.writeUint32(kHistoryMagic);
    buffer.writeUint32(kHistoryFormatVersion);
    buffer.writeUint32(static_cast<std::uint32_t>(it->second.entries.size()));

    for (const auto& entry : it->second.entries) {
        buffer.writeString(entry.documentId);
        buffer.writeUint32(entry.version);
        buffer.writeUint64(entry.timestamp);

        auto serializedDocument = serializer_.serializeDocument(entry.document);
        const auto& payload = serializedDocument.getData();
        buffer.writeUint32(static_cast<std::uint32_t>(payload.size()));
        buffer.writeBytes(payload);
    }

    diskManager_.writeBinaryFile(historyPath(collection), buffer.getData());
}

std::string VersionManager::historyPath(const std::string& collection) const {
    return dataDirectory_ + "/" + collection + "_history.rhist";
}

bool VersionManager::hasVersion(const std::vector<VersionEntry>& entries, const std::string& documentId,
                                std::uint32_t version) const {
    for (const auto& entry : entries) {
        if (entry.documentId == documentId && entry.version == version) {
            return true;
        }
    }
    return false;
}

std::uint64_t VersionManager::currentTimestamp() const {
    const auto now = std::chrono::system_clock::now();
    const auto epoch = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
    return static_cast<std::uint64_t>(epoch.count());
}

} // namespace rata::versioning
