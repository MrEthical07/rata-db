#include "disk/DiskManager.hpp"

#include <cstdio>
#include <filesystem>
#include <iterator>
#include <stdexcept>

namespace rata::disk {

DiskManager::~DiskManager() {
	closeFile();
}

void DiskManager::createFile(const std::string& path) {
	closeFile();
	ensureParentDirectoryExists(path);
	stream_.open(path, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc);
	if (!stream_.is_open()) {
		throw std::runtime_error("Failed to create file: " + path);
	}

	filePath_ = path;
	FileHeader header = FileHeader::createDefault();
	auto bytes = header.serialize();
	stream_.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	if (!stream_) {
		throw std::runtime_error("Failed to write file header.");
	}
	stream_.flush();
	stream_.seekg(0, std::ios::beg);
}

void DiskManager::openFile(const std::string& path) {
	closeFile();
	stream_.open(path, std::ios::binary | std::ios::in | std::ios::out);
	if (!stream_.is_open()) {
		throw std::runtime_error("Failed to open file: " + path);
	}
	filePath_ = path;
	validateFileHeader();
}

void DiskManager::closeFile() {
	if (stream_.is_open()) {
		stream_.close();
	}
	filePath_.clear();
}

void DiskManager::deleteFile(const std::string& path) {
	if (filePath_ == path) {
		closeFile();
	}
	if (std::remove(path.c_str()) != 0) {
		throw std::runtime_error("Failed to delete file: " + path);
	}
}

bool DiskManager::fileExists(const std::string& path) const {
	std::ifstream stream(path, std::ios::binary);
	return stream.good();
}

std::vector<std::uint8_t> DiskManager::readBinaryFile(const std::string& path) const {
	std::ifstream stream(path, std::ios::binary);
	if (!stream.is_open()) {
		throw std::runtime_error("Failed to open file for binary read: " + path);
	}

	return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(stream),
									 std::istreambuf_iterator<char>());
}

void DiskManager::writeBinaryFile(const std::string& path, const std::vector<std::uint8_t>& bytes) {
	ensureParentDirectoryExists(path);
	std::ofstream stream(path, std::ios::binary | std::ios::trunc);
	if (!stream.is_open()) {
		throw std::runtime_error("Failed to open file for binary write: " + path);
	}

	if (!bytes.empty()) {
		stream.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
		if (!stream) {
			throw std::runtime_error("Failed to write binary file: " + path);
		}
	}
}

void DiskManager::readPage(std::uint32_t pageId, PageBuffer& buffer) {
	ensureOpen();
	auto pageCount = getPageCount();
	if (pageId >= pageCount) {
		throw std::out_of_range("Page id out of range.");
	}

	stream_.clear();
	stream_.seekg(static_cast<std::streamoff>(pageOffset(pageId)), std::ios::beg);
	stream_.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
	if (stream_.gcount() != static_cast<std::streamsize>(buffer.size())) {
		throw std::runtime_error("Failed to read full page.");
	}
}

void DiskManager::writePage(std::uint32_t pageId, const PageBuffer& buffer) {
	ensureOpen();
	auto pageCount = getPageCount();
	if (pageId > pageCount) {
		throw std::out_of_range("Page id out of range.");
	}

	stream_.clear();
	stream_.seekp(static_cast<std::streamoff>(pageOffset(pageId)), std::ios::beg);
	stream_.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
	if (!stream_) {
		throw std::runtime_error("Failed to write page.");
	}
	stream_.flush();
}

std::uint32_t DiskManager::allocatePage() {
	ensureOpen();
	auto pageId = getPageCount();
	PageBuffer buffer{};
	buffer.fill(0);
	writePage(pageId, buffer);
	return pageId;
}

std::uint32_t DiskManager::getPageCount() {
	ensureOpen();
	stream_.clear();
	stream_.seekg(0, std::ios::end);
	auto end = stream_.tellg();
	if (end < 0) {
		throw std::runtime_error("Failed to read file size.");
	}

	std::uint64_t size = static_cast<std::uint64_t>(end);
	if (size < FileHeader::kSize) {
		throw std::runtime_error("File size smaller than header.");
	}

	std::uint64_t dataSize = size - FileHeader::kSize;
	if (dataSize % utils::PAGE_SIZE != 0) {
		throw std::runtime_error("File size is not aligned to page size.");
	}

	return static_cast<std::uint32_t>(dataSize / utils::PAGE_SIZE);
}

void DiskManager::validateFileHeader() {
	ensureOpen();
	std::array<std::uint8_t, FileHeader::kSize> bytes{};
	stream_.clear();
	stream_.seekg(0, std::ios::beg);
	stream_.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	if (stream_.gcount() != static_cast<std::streamsize>(bytes.size())) {
		throw std::runtime_error("Failed to read file header.");
	}

	auto header = FileHeader::deserialize(bytes);
	if (!header.isValid()) {
		throw std::runtime_error("Invalid file header.");
	}
}

void DiskManager::ensureOpen() const {
	if (!stream_.is_open()) {
		throw std::runtime_error("DiskManager file is not open.");
	}
}

std::uint64_t DiskManager::pageOffset(std::uint32_t pageId) const {
	return FileHeader::kSize + static_cast<std::uint64_t>(pageId) * utils::PAGE_SIZE;
}

void DiskManager::ensureParentDirectoryExists(const std::string& path) const {
	const std::filesystem::path filePath(path);
	const std::filesystem::path parent = filePath.parent_path();
	if (parent.empty()) {
		return;
	}

	std::error_code ec;
	std::filesystem::create_directories(parent, ec);
	if (ec) {
		throw std::runtime_error("Failed to create parent directory for path: " + path);
	}
}

} // namespace rata::disk
