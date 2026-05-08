#include "disk/DiskManager.hpp"
#include "storage/Page.hpp"
#include "storage/PageHeader.hpp"
#include "storage/Slot.hpp"
#include "utils/Utils.hpp"

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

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

} // namespace

int runPageTests() {
    TestContext context;

    storage::Page page;
    page.initialize(12);

    std::size_t expectedFree = utils::PAGE_SIZE - storage::PageHeader::kSize;
    expectTrue(context, page.getFreeSpace() == expectedFree, "Page initializes free space");

    std::vector<std::uint8_t> firstRecord{1, 2, 3, 4};
    auto firstSlot = page.insertRecord(firstRecord);
    expectedFree -= storage::Slot::kSize + firstRecord.size();
    expectTrue(context, page.getFreeSpace() == expectedFree, "Free space updates after insert");

    auto fetched = page.getRecord(firstSlot);
    expectTrue(context, fetched == firstRecord, "Inserted record is retrievable");

    std::vector<std::uint8_t> secondRecord{9, 8, 7};
    auto secondSlot = page.insertRecord(secondRecord);
    expectedFree -= storage::Slot::kSize + secondRecord.size();
    expectTrue(context, page.getFreeSpace() == expectedFree, "Free space updates after second insert");
    expectTrue(context, secondSlot != firstSlot, "Second slot id differs");

    std::size_t freeBeforeMiddleDelete = page.getFreeSpace();
    page.deleteRecord(firstSlot);
    expectTrue(context, page.getFreeSpace() == freeBeforeMiddleDelete,
               "Deleting non-tail record does not reclaim contiguous free space");
    expectThrow(context, [&]() { page.getRecord(firstSlot); }, "Deleted record access throws");

    std::vector<std::uint8_t> reusedRecord{5, 5, 5, 5};
    auto reusedSlot = page.insertRecord(reusedRecord);
    expectTrue(context, reusedSlot == firstSlot, "Deleted slot is reused");
    expectTrue(context, page.getFreeSpace() == freeBeforeMiddleDelete,
               "Reusing deleted slot region does not consume additional contiguous free space");

    std::size_t freeBeforeTailDelete = page.getFreeSpace();
    page.deleteRecord(secondSlot);
    expectTrue(context, page.getFreeSpace() == freeBeforeTailDelete + secondRecord.size(),
               "Deleting tail record reclaims contiguous free space");

    std::vector<std::uint8_t> postTailInsert{4, 4};
    auto postTailSlot = page.insertRecord(postTailInsert);
    expectTrue(context, postTailSlot == secondSlot, "Freed slot id reused after tail reclamation");
    expectTrue(context, page.getFreeSpace() == freeBeforeTailDelete + secondRecord.size() - postTailInsert.size(),
               "Insert after tail reclamation consumes reclaimed free space");

    auto serialized = page.serializePage();
    storage::Page restored;
    restored.deserializePage(serialized);
    auto restoredRecord = restored.getRecord(reusedSlot);
    expectTrue(context, restoredRecord == reusedRecord, "Serialized page restores records");
    auto restoredTailRecord = restored.getRecord(postTailSlot);
    expectTrue(context, restoredTailRecord == postTailInsert,
               "Serialized page restores post-reclamation records");

    auto corrupted = serialized;
    std::size_t slotOffset = storage::PageHeader::kSize;
    corrupted[slotOffset + sizeof(std::uint16_t)] = 0xFF;
    corrupted[slotOffset + sizeof(std::uint16_t) + 1] = 0xFF;

    storage::Page invalidPage;
    expectThrow(context, [&]() { invalidPage.deserializePage(corrupted); }, "Invalid slot length throws");

    auto badHeader = serialized;
    badHeader[sizeof(std::uint32_t)] = 0;
    badHeader[sizeof(std::uint32_t) + 1] = 0;
    storage::Page badHeaderPage;
    expectThrow(context, [&]() { badHeaderPage.deserializePage(badHeader); }, "Invalid header throws");

    const std::string path = "data/rata_page_persist.rdb";
    std::remove(path.c_str());

    disk::DiskManager manager;
    manager.createFile(path);
    auto pageId = manager.allocatePage();

    storage::Page persisted;
    persisted.initialize(pageId);
    persisted.insertRecord(std::vector<std::uint8_t>{10, 11, 12});
    auto persistedBuffer = persisted.serializePage();
    manager.writePage(pageId, persistedBuffer);

    disk::DiskManager::PageBuffer reloadBuffer{};
    manager.readPage(pageId, reloadBuffer);

    storage::Page loaded;
    loaded.deserializePage(reloadBuffer);
    auto loadedRecord = loaded.getRecord(0);
    expectTrue(context, loadedRecord == std::vector<std::uint8_t>({10, 11, 12}),
               "Persisted page reloads correctly");

    manager.closeFile();
    std::remove(path.c_str());

    std::cout << "PageTests: " << context.passed << " passed, " << context.failed << " failed." << std::endl;

    return context.failed == 0 ? 0 : 1;
}

} // namespace rata::tests
