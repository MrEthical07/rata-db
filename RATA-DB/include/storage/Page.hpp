#pragma once

#include "storage/PageHeader.hpp"
#include "storage/Slot.hpp"
#include "utils/Utils.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace rata::storage {

class Page {
public:
    using PageBuffer = utils::PageBuffer;

    Page() = default;

    void initialize(std::uint32_t pageId);

    std::uint16_t insertRecord(const std::vector<std::uint8_t>& record);
    std::vector<std::uint8_t> getRecord(std::uint16_t slotId) const;
    void deleteRecord(std::uint16_t slotId);
    const Slot& getSlot(std::uint16_t slotId) const;
    std::uint16_t getSlotCount() const;

    bool hasSpaceFor(std::size_t recordSize) const;
    std::size_t getFreeSpace() const;

    PageBuffer serializePage() const;
    void deserializePage(const PageBuffer& buffer);

private:
    std::size_t dataRegionStart() const;
    std::optional<std::uint16_t> findFreeSlot() const;
    std::optional<std::uint16_t> findReusableSlot(std::size_t recordSize) const;
    void reclaimTrailingFreeSpace();
    void ensureSlotId(std::uint16_t slotId) const;
    void validateSlot(const Slot& slot) const;

    PageHeader header_{};
    std::vector<Slot> slots_;
    PageBuffer recordArea_{};
};

} // namespace rata::storage
