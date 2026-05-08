#pragma once

#include "disk/FileHeader.hpp"
#include "utils/Utils.hpp"

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace rata::disk {

class DiskManager {
public:
    using PageBuffer = utils::PageBuffer;

    DiskManager() = default;
    ~DiskManager();

    void createFile(const std::string& path);
    void openFile(const std::string& path);
    void closeFile();
    void deleteFile(const std::string& path);
    bool fileExists(const std::string& path) const;
    std::vector<std::uint8_t> readBinaryFile(const std::string& path) const;
    void writeBinaryFile(const std::string& path, const std::vector<std::uint8_t>& bytes);

    void readPage(std::uint32_t pageId, PageBuffer& buffer);
    void writePage(std::uint32_t pageId, const PageBuffer& buffer);
    std::uint32_t allocatePage();
    std::uint32_t getPageCount();

    void validateFileHeader();

private:
    void ensureOpen() const;
    std::uint64_t pageOffset(std::uint32_t pageId) const;
    void ensureParentDirectoryExists(const std::string& path) const;

    std::fstream stream_;
    std::string filePath_;
};

} // namespace rata::disk
