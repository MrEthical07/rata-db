#include "metadata/MetadataManager.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace rata::metadata {

namespace {

constexpr char kFieldDelimiter = '\t';

std::uint32_t parseUint32(const std::string& value, const std::string& context) {
    unsigned long parsed = 0;
    try {
        parsed = std::stoul(value);
    } catch (const std::exception&) {
        throw std::runtime_error("Failed to parse uint32 for " + context);
    }

    if (parsed > std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error("Value out of range for uint32 in " + context);
    }
    return static_cast<std::uint32_t>(parsed);
}

std::uint64_t parseUint64(const std::string& value, const std::string& context) {
    unsigned long long parsed = 0;
    try {
        parsed = std::stoull(value);
    } catch (const std::exception&) {
        throw std::runtime_error("Failed to parse uint64 for " + context);
    }

    if (parsed > std::numeric_limits<std::uint64_t>::max()) {
        throw std::runtime_error("Value out of range for uint64 in " + context);
    }
    return static_cast<std::uint64_t>(parsed);
}

std::string bytesToString(const std::vector<std::uint8_t>& bytes) {
    return std::string(bytes.begin(), bytes.end());
}

std::vector<std::uint8_t> stringToBytes(const std::string& text) {
    return std::vector<std::uint8_t>(text.begin(), text.end());
}

} // namespace

MetadataManager::MetadataManager(std::string dataDirectory) : dataDirectory_(std::move(dataDirectory)) {}

void MetadataManager::setDataDirectory(const std::string& dataDirectory) {
    dataDirectory_ = dataDirectory;
    collections_.clear();
    schemas_.clear();
    indexes_.clear();
}

const std::string& MetadataManager::getDataDirectory() const {
    return dataDirectory_;
}

void MetadataManager::registerCollection(const CollectionMetadata& metadata) {
    if (metadata.collectionName.empty()) {
        throw std::invalid_argument("Collection metadata name cannot be empty.");
    }
    if (metadata.collectionFile.empty()) {
        throw std::invalid_argument("Collection metadata file cannot be empty.");
    }

    auto existing = collections_.find(metadata.collectionName);
    CollectionMetadata updated = metadata;
    if (existing != collections_.end() && updated.creationTimestamp == 0) {
        updated.creationTimestamp = existing->second.creationTimestamp;
    }
    collections_[metadata.collectionName] = std::move(updated);
}

void MetadataManager::removeCollection(const std::string& collectionName) {
    collections_.erase(collectionName);
    schemas_.erase(collectionName);
    indexes_.erase(collectionName);
}

bool MetadataManager::hasCollectionMetadata(const std::string& collectionName) const {
    return collections_.find(collectionName) != collections_.end();
}

CollectionMetadata MetadataManager::getCollectionMetadata(const std::string& collectionName) const {
    auto it = collections_.find(collectionName);
    if (it == collections_.end()) {
        throw std::runtime_error("Collection metadata not found: " + collectionName);
    }
    return it->second;
}

std::vector<CollectionMetadata> MetadataManager::listCollectionMetadata() const {
    std::vector<CollectionMetadata> list;
    list.reserve(collections_.size());
    for (const auto& entry : collections_) {
        list.push_back(entry.second);
    }

    std::sort(list.begin(), list.end(), [](const CollectionMetadata& left, const CollectionMetadata& right) {
        return left.collectionName < right.collectionName;
    });
    return list;
}

void MetadataManager::registerSchema(const SchemaMetadata& metadata) {
    if (metadata.collectionName.empty()) {
        throw std::invalid_argument("Schema metadata collection name cannot be empty.");
    }

    schemas_[metadata.collectionName] = metadata;
}

bool MetadataManager::hasSchemaMetadata(const std::string& collectionName) const {
    return schemas_.find(collectionName) != schemas_.end();
}

SchemaMetadata MetadataManager::getSchemaMetadata(const std::string& collectionName) const {
    auto it = schemas_.find(collectionName);
    if (it == schemas_.end()) {
        throw std::runtime_error("Schema metadata not found for collection: " + collectionName);
    }
    return it->second;
}

void MetadataManager::removeSchema(const std::string& collectionName) {
    schemas_.erase(collectionName);
}

std::vector<SchemaMetadata> MetadataManager::listSchemaMetadata() const {
    std::vector<SchemaMetadata> list;
    list.reserve(schemas_.size());
    for (const auto& entry : schemas_) {
        list.push_back(entry.second);
    }

    std::sort(list.begin(), list.end(), [](const SchemaMetadata& left, const SchemaMetadata& right) {
        return left.collectionName < right.collectionName;
    });
    return list;
}

void MetadataManager::registerIndex(const IndexMetadata& metadata) {
    if (metadata.collectionName.empty()) {
        throw std::invalid_argument("Index metadata collection name cannot be empty.");
    }
    if (metadata.indexedField.empty()) {
        throw std::invalid_argument("Index metadata field cannot be empty.");
    }
    if (metadata.indexFile.empty()) {
        throw std::invalid_argument("Index metadata file cannot be empty.");
    }

    auto& indexes = indexes_[metadata.collectionName];
    for (auto& existing : indexes) {
        if (existing.indexedField == metadata.indexedField) {
            existing = metadata;
            return;
        }
    }
    indexes.push_back(metadata);
}

std::vector<IndexMetadata> MetadataManager::getIndexMetadata(const std::string& collectionName) const {
    auto it = indexes_.find(collectionName);
    if (it == indexes_.end()) {
        return {};
    }

    std::vector<IndexMetadata> list = it->second;
    std::sort(list.begin(), list.end(), [](const IndexMetadata& left, const IndexMetadata& right) {
        return left.indexedField < right.indexedField;
    });
    return list;
}

bool MetadataManager::hasIndexMetadata(const std::string& collectionName,
                                       const std::string& indexedField) const {
    auto it = indexes_.find(collectionName);
    if (it == indexes_.end()) {
        return false;
    }

    for (const auto& index : it->second) {
        if (index.indexedField == indexedField) {
            return true;
        }
    }
    return false;
}

void MetadataManager::removeIndex(const std::string& collectionName, const std::string& indexedField) {
    auto it = indexes_.find(collectionName);
    if (it == indexes_.end()) {
        return;
    }

    auto& list = it->second;
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&](const IndexMetadata& metadata) {
                                  return metadata.indexedField == indexedField;
                              }),
               list.end());
    if (list.empty()) {
        indexes_.erase(it);
    }
}

void MetadataManager::removeIndexesForCollection(const std::string& collectionName) {
    indexes_.erase(collectionName);
}

void MetadataManager::saveMetadata() {
    saveCollections();
    saveSchemas();
    saveIndexes();
}

void MetadataManager::loadMetadata() {
    collections_.clear();
    schemas_.clear();
    indexes_.clear();

    loadCollections();
    loadSchemas();
    loadIndexes();
}

void MetadataManager::saveCollections() {
    std::ostringstream stream;
    stream << "# RATA collections metadata v1\n";

    auto collections = listCollectionMetadata();
    for (const auto& metadata : collections) {
        stream << escapeToken(metadata.collectionName) << kFieldDelimiter
               << escapeToken(metadata.collectionFile) << kFieldDelimiter
               << metadata.pageCount << kFieldDelimiter << metadata.creationTimestamp << '\n';
    }

    diskManager_.writeBinaryFile(collectionsPath(), stringToBytes(stream.str()));
}

void MetadataManager::saveSchemas() {
    std::ostringstream stream;
    stream << "# RATA schema metadata v1\n";

    auto schemas = listSchemaMetadata();
    for (const auto& metadata : schemas) {
        std::vector<SchemaMetadataField> fields = metadata.schemaFields;
        std::sort(fields.begin(), fields.end(),
                  [](const SchemaMetadataField& left, const SchemaMetadataField& right) {
                      return left.fieldName < right.fieldName;
                  });

        std::ostringstream fieldsStream;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (i > 0) {
                fieldsStream << ',';
            }
            fieldsStream << escapeToken(fields[i].fieldName) << ':'
                         << static_cast<std::uint32_t>(fields[i].fieldType) << ':'
                         << (fields[i].required ? 1 : 0);
        }

        stream << escapeToken(metadata.collectionName) << kFieldDelimiter
               << static_cast<std::uint32_t>(metadata.schemaMode) << kFieldDelimiter
               << fieldsStream.str() << '\n';
    }

    diskManager_.writeBinaryFile(schemasPath(), stringToBytes(stream.str()));
}

void MetadataManager::saveIndexes() {
    std::ostringstream stream;
    stream << "# RATA index metadata v1\n";

    std::vector<IndexMetadata> flattened;
    for (const auto& entry : indexes_) {
        flattened.insert(flattened.end(), entry.second.begin(), entry.second.end());
    }

    std::sort(flattened.begin(), flattened.end(), [](const IndexMetadata& left, const IndexMetadata& right) {
        if (left.collectionName != right.collectionName) {
            return left.collectionName < right.collectionName;
        }
        return left.indexedField < right.indexedField;
    });

    for (const auto& metadata : flattened) {
        stream << escapeToken(metadata.collectionName) << kFieldDelimiter
               << escapeToken(metadata.indexedField) << kFieldDelimiter
               << escapeToken(metadata.indexFile) << '\n';
    }

    diskManager_.writeBinaryFile(indexesPath(), stringToBytes(stream.str()));
}

void MetadataManager::loadCollections() {
    if (!diskManager_.fileExists(collectionsPath())) {
        return;
    }

    const auto raw = diskManager_.readBinaryFile(collectionsPath());
    const std::string content = bytesToString(raw);
    std::stringstream stream(content);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        auto parts = split(line, kFieldDelimiter);
        if (parts.size() != 4) {
            throw std::runtime_error("Invalid collections metadata line: " + line);
        }

        CollectionMetadata metadata;
        metadata.collectionName = unescapeToken(parts[0]);
        metadata.collectionFile = unescapeToken(parts[1]);
        metadata.pageCount = parseUint32(parts[2], "collection page count");
        metadata.creationTimestamp = parseUint64(parts[3], "collection creation timestamp");
        registerCollection(metadata);
    }
}

void MetadataManager::loadSchemas() {
    if (!diskManager_.fileExists(schemasPath())) {
        return;
    }

    const auto raw = diskManager_.readBinaryFile(schemasPath());
    const std::string content = bytesToString(raw);
    std::stringstream stream(content);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        auto parts = split(line, kFieldDelimiter);
        if (parts.size() != 3) {
            throw std::runtime_error("Invalid schemas metadata line: " + line);
        }

        SchemaMetadata metadata;
        metadata.collectionName = unescapeToken(parts[0]);
        metadata.schemaMode = static_cast<schema::SchemaMode>(
            parseUint32(parts[1], "schema mode"));

        if (!parts[2].empty()) {
            auto rawFields = split(parts[2], ',');
            for (const auto& rawField : rawFields) {
                if (rawField.empty()) {
                    continue;
                }
                auto fieldParts = split(rawField, ':');
                if (fieldParts.size() != 3) {
                    throw std::runtime_error("Invalid schema field metadata: " + rawField);
                }

                SchemaMetadataField field;
                field.fieldName = unescapeToken(fieldParts[0]);
                field.fieldType = static_cast<document::ValueType>(
                    parseUint32(fieldParts[1], "schema field type"));
                field.required = parseUint32(fieldParts[2], "schema required flag") != 0;
                metadata.schemaFields.push_back(field);
            }
        }

        registerSchema(metadata);
    }
}

void MetadataManager::loadIndexes() {
    if (!diskManager_.fileExists(indexesPath())) {
        return;
    }

    const auto raw = diskManager_.readBinaryFile(indexesPath());
    const std::string content = bytesToString(raw);
    std::stringstream stream(content);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }

        auto parts = split(line, kFieldDelimiter);
        if (parts.size() != 3) {
            throw std::runtime_error("Invalid index metadata line: " + line);
        }

        IndexMetadata metadata;
        metadata.collectionName = unescapeToken(parts[0]);
        metadata.indexedField = unescapeToken(parts[1]);
        metadata.indexFile = unescapeToken(parts[2]);
        registerIndex(metadata);
    }
}

std::string MetadataManager::collectionsPath() const {
    return metadataDirectoryPath() + "/collections.meta";
}

std::string MetadataManager::schemasPath() const {
    return metadataDirectoryPath() + "/schemas.meta";
}

std::string MetadataManager::indexesPath() const {
    return metadataDirectoryPath() + "/indexes.meta";
}

std::string MetadataManager::metadataDirectoryPath() const {
    return dataDirectory_ + "/metadata";
}

std::vector<std::string> MetadataManager::split(const std::string& value, char delimiter) {
    std::vector<std::string> tokens;
    std::string current;
    for (char ch : value) {
        if (ch == delimiter) {
            tokens.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    tokens.push_back(current);
    return tokens;
}

std::string MetadataManager::escapeToken(const std::string& value) {
    std::ostringstream encoded;
    encoded << std::uppercase << std::hex;

    for (unsigned char ch : value) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '/') {
            encoded << static_cast<char>(ch);
            continue;
        }

        encoded << '%' << std::setw(2) << std::setfill('0') << static_cast<int>(ch);
    }

    return encoded.str();
}

std::string MetadataManager::unescapeToken(const std::string& value) {
    std::ostringstream decoded;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '%') {
            decoded << value[i];
            continue;
        }

        if (i + 2 >= value.size()) {
            throw std::runtime_error("Invalid escaped token.");
        }

        const std::string hex = value.substr(i + 1, 2);
        unsigned int code = 0;
        std::stringstream stream;
        stream << std::hex << hex;
        stream >> code;
        decoded << static_cast<char>(code);
        i += 2;
    }

    return decoded.str();
}

} // namespace rata::metadata
