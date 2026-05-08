#include "disk/DiskManager.hpp"
#include "utils/Utils.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace rata::tests {

namespace {

struct TestContext {
    int passed = 0;
    int failed = 0;
};

void expectTrue(TestContext& context, bool condition, const std::string& message) {
    if (condition) {
        ++context.passed;
    } else {
        ++context.failed;
        std::cout << "[FAIL] " << message << std::endl;
    }
}

template <typename Func>
void expectThrow(TestContext& context, Func&& func, const std::string& message) {
    try {
        func();
        ++context.failed;
        std::cout << "[FAIL] " << message << " (no exception)" << std::endl;
    } catch (const std::exception&) {
        ++context.passed;
    }
}

template <typename Func>
void expectNoThrow(TestContext& context, Func&& func, const std::string& message) {
    try {
        func();
        ++context.passed;
    } catch (const std::exception& ex) {
        ++context.failed;
        std::cout << "[FAIL] " << message << " (" << ex.what() << ")" << std::endl;
    }
}

} // namespace

int runDiskManagerTests() {
    TestContext context;

    const std::string testPath = "data/rata_disk_test.rdb";
    const std::string badPath = "data/rata_bad_header.rdb";

    std::remove(testPath.c_str());
    std::remove(badPath.c_str());

    disk::DiskManager manager;
    expectTrue(context, !manager.fileExists(testPath), "File should not exist before create");

    expectNoThrow(context, [&]() { manager.createFile(testPath); }, "createFile should succeed");
    expectTrue(context, manager.fileExists(testPath), "File should exist after create");

    expectNoThrow(context, [&]() { manager.openFile(testPath); }, "openFile should succeed");
    expectNoThrow(context, [&]() { manager.validateFileHeader(); }, "validateFileHeader should succeed");

    expectTrue(context, manager.getPageCount() == 0, "New file should have zero pages");

    auto firstPage = manager.allocatePage();
    expectTrue(context, firstPage == 0, "First allocated page id should be 0");
    expectTrue(context, manager.getPageCount() == 1, "Page count should be 1 after allocate");

    disk::DiskManager::PageBuffer buffer{};
    for (std::size_t i = 0; i < buffer.size(); ++i) {
        buffer[i] = static_cast<std::uint8_t>(i % 255);
    }

    expectNoThrow(context, [&]() { manager.writePage(0, buffer); }, "writePage should succeed");

    disk::DiskManager::PageBuffer readBuffer{};
    expectNoThrow(context, [&]() { manager.readPage(0, readBuffer); }, "readPage should succeed");
    expectTrue(context, readBuffer == buffer, "Page read matches written data");

    expectThrow(context, [&]() { manager.readPage(10, readBuffer); }, "readPage out of range throws");

    manager.closeFile();

    {
        std::ofstream out(badPath, std::ios::binary | std::ios::trunc);
        out.put(0);
    }

    disk::DiskManager badManager;
    expectThrow(context, [&]() { badManager.openFile(badPath); }, "Invalid header should throw");

    std::remove(testPath.c_str());
    std::remove(badPath.c_str());

    std::cout << "DiskManagerTests: " << context.passed << " passed, " << context.failed
              << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
