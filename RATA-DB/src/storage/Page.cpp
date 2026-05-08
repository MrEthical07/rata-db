#include "storage/Page.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace rata::storage {

namespace {

void writeUint16(Page::PageBuffer& buffer, std::size_t offset, std::uint16_t value) {
	if (offset + sizeof(std::uint16_t) > buffer.size()) {
		throw std::out_of_range("Page write out of bounds.");
	}
	buffer[offset] = static_cast<std::uint8_t>(value & 0xFF);
	buffer[offset + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFF);
}

void writeUint32(Page::PageBuffer& buffer, std::size_t offset, std::uint32_t value) {
	if (offset + sizeof(std::uint32_t) > buffer.size()) {
		throw std::out_of_range("Page write out of bounds.");
	}
	for (std::size_t i = 0; i < sizeof(std::uint32_t); ++i) {
		buffer[offset + i] = static_cast<std::uint8_t>((value >> (i * 8)) & 0xFF);
	}
}

std::uint16_t readUint16(const Page::PageBuffer& buffer, std::size_t offset) {
	if (offset + sizeof(std::uint16_t) > buffer.size()) {
		throw std::out_of_range("Page read out of bounds.");
	}
	return static_cast<std::uint16_t>(buffer[offset])
		   | (static_cast<std::uint16_t>(buffer[offset + 1]) << 8);
}

std::uint32_t readUint32(const Page::PageBuffer& buffer, std::size_t offset) {
	if (offset + sizeof(std::uint32_t) > buffer.size()) {
		throw std::out_of_range("Page read out of bounds.");
	}
	std::uint32_t value = 0;
	for (std::size_t i = 0; i < sizeof(std::uint32_t); ++i) {
		value |= static_cast<std::uint32_t>(buffer[offset + i]) << (i * 8);
	}
	return value;
}

} // namespace

void Page::initialize(std::uint32_t pageId) {
	header_.pageId = pageId;
	header_.slotCount = 0;
	header_.freeSpaceOffset = static_cast<std::uint16_t>(PageHeader::kSize);
	header_.freeSpaceSize = static_cast<std::uint16_t>(utils::PAGE_SIZE - PageHeader::kSize);
	slots_.clear();
	recordArea_.fill(0);
}

std::uint16_t Page::insertRecord(const std::vector<std::uint8_t>& record) {
	if (record.size() > utils::PAGE_SIZE) {
		throw std::runtime_error("Record size exceeds page size.");
	}

	if (auto reusableSlot = findReusableSlot(record.size()); reusableSlot.has_value()) {
		Slot& slot = slots_.at(*reusableSlot);
		validateSlot(slot);

		const std::size_t oldLength = slot.length;
		std::copy(record.begin(), record.end(),
				  recordArea_.begin() + static_cast<std::ptrdiff_t>(slot.offset));
		if (record.size() < oldLength) {
			std::fill(recordArea_.begin() + slot.offset + record.size(),
					  recordArea_.begin() + slot.offset + oldLength, 0);
		}

		slot.length = static_cast<std::uint16_t>(record.size());
		slot.isOccupied = true;
		return *reusableSlot;
	}

	auto freeSlot = findFreeSlot();
	const std::size_t slotOverhead = freeSlot.has_value() ? 0 : Slot::kSize;
	if (record.size() + slotOverhead > header_.freeSpaceSize) {
		throw std::runtime_error("Insufficient free space for record.");
	}

	if (!freeSlot.has_value()) {
		Slot slot;
		slots_.push_back(slot);
		header_.slotCount = static_cast<std::uint16_t>(slots_.size());
		header_.freeSpaceOffset = static_cast<std::uint16_t>(
			PageHeader::kSize + slots_.size() * Slot::kSize);
		header_.freeSpaceSize = static_cast<std::uint16_t>(header_.freeSpaceSize - Slot::kSize);
		freeSlot = static_cast<std::uint16_t>(slots_.size() - 1);
	}

	std::size_t recordStart = dataRegionStart() - record.size();
	if (recordStart + record.size() > utils::PAGE_SIZE) {
		throw std::runtime_error("Record placement out of bounds.");
	}

	Slot& slot = slots_.at(*freeSlot);
	slot.offset = static_cast<std::uint16_t>(recordStart);
	slot.length = static_cast<std::uint16_t>(record.size());
	slot.isOccupied = true;

	std::copy(record.begin(), record.end(), recordArea_.begin() + static_cast<std::ptrdiff_t>(recordStart));
	header_.freeSpaceSize = static_cast<std::uint16_t>(header_.freeSpaceSize - record.size());

	return *freeSlot;
}

std::vector<std::uint8_t> Page::getRecord(std::uint16_t slotId) const {
	ensureSlotId(slotId);
	const Slot& slot = slots_[slotId];
	if (!slot.isOccupied) {
		throw std::runtime_error("Slot is not occupied.");
	}
	validateSlot(slot);

	std::vector<std::uint8_t> record;
	record.reserve(slot.length);
	for (std::size_t i = 0; i < slot.length; ++i) {
		record.push_back(recordArea_[slot.offset + i]);
	}
	return record;
}

void Page::deleteRecord(std::uint16_t slotId) {
	ensureSlotId(slotId);
	Slot& slot = slots_[slotId];
	if (!slot.isOccupied) {
		return;
	}

	validateSlot(slot);
	std::fill(recordArea_.begin() + slot.offset, recordArea_.begin() + slot.offset + slot.length, 0);
	slot.isOccupied = false;
	reclaimTrailingFreeSpace();
}

const Slot& Page::getSlot(std::uint16_t slotId) const {
	ensureSlotId(slotId);
	return slots_[slotId];
}

std::uint16_t Page::getSlotCount() const {
	return static_cast<std::uint16_t>(slots_.size());
}

bool Page::hasSpaceFor(std::size_t recordSize) const {
	if (findReusableSlot(recordSize).has_value()) {
		return true;
	}

	std::size_t slotOverhead = findFreeSlot().has_value() ? 0 : Slot::kSize;
	return recordSize + slotOverhead <= header_.freeSpaceSize;
}

std::size_t Page::getFreeSpace() const {
	return header_.freeSpaceSize;
}

Page::PageBuffer Page::serializePage() const {
	PageBuffer buffer = recordArea_;
	writeUint32(buffer, 0, header_.pageId);
	writeUint16(buffer, sizeof(std::uint32_t), header_.slotCount);
	writeUint16(buffer, sizeof(std::uint32_t) + sizeof(std::uint16_t), header_.freeSpaceOffset);
	writeUint16(buffer, sizeof(std::uint32_t) + sizeof(std::uint16_t) * 2, header_.freeSpaceSize);

	std::size_t slotBase = PageHeader::kSize;
	for (std::size_t i = 0; i < slots_.size(); ++i) {
		const Slot& slot = slots_[i];
		std::size_t offset = slotBase + i * Slot::kSize;
		writeUint16(buffer, offset, slot.offset);
		writeUint16(buffer, offset + sizeof(std::uint16_t), slot.length);
		if (offset + Slot::kSize > buffer.size()) {
			throw std::runtime_error("Slot directory exceeds page size.");
		}
		buffer[offset + sizeof(std::uint16_t) * 2] = slot.isOccupied ? 1U : 0U;
	}

	return buffer;
}

void Page::deserializePage(const PageBuffer& buffer) {
	header_.pageId = readUint32(buffer, 0);
	header_.slotCount = readUint16(buffer, sizeof(std::uint32_t));
	header_.freeSpaceOffset = readUint16(buffer, sizeof(std::uint32_t) + sizeof(std::uint16_t));
	header_.freeSpaceSize = readUint16(buffer, sizeof(std::uint32_t) + sizeof(std::uint16_t) * 2);

	std::size_t slotDirectorySize = header_.slotCount * Slot::kSize;
	std::size_t expectedFreeOffset = PageHeader::kSize + slotDirectorySize;
	if (expectedFreeOffset != header_.freeSpaceOffset) {
		throw std::runtime_error("Invalid free space offset.");
	}
	if (header_.freeSpaceOffset + header_.freeSpaceSize > utils::PAGE_SIZE) {
		throw std::runtime_error("Invalid free space bounds.");
	}

	slots_.clear();
	slots_.reserve(header_.slotCount);

	std::size_t dataStart = dataRegionStart();
	std::size_t slotBase = PageHeader::kSize;
	for (std::size_t i = 0; i < header_.slotCount; ++i) {
		std::size_t offset = slotBase + i * Slot::kSize;
		if (offset + Slot::kSize > buffer.size()) {
			throw std::runtime_error("Slot directory exceeds page bounds.");
		}
		Slot slot;
		slot.offset = readUint16(buffer, offset);
		slot.length = readUint16(buffer, offset + sizeof(std::uint16_t));
		slot.isOccupied = buffer[offset + sizeof(std::uint16_t) * 2] != 0;

		if (slot.offset + slot.length > utils::PAGE_SIZE) {
			throw std::runtime_error("Slot record out of bounds.");
		}
		if (slot.isOccupied && slot.offset < dataStart) {
			throw std::runtime_error("Slot overlaps free space.");
		}

		slots_.push_back(slot);
	}

	recordArea_ = buffer;
}

std::size_t Page::dataRegionStart() const {
	return header_.freeSpaceOffset + header_.freeSpaceSize;
}

std::optional<std::uint16_t> Page::findFreeSlot() const {
	for (std::size_t i = 0; i < slots_.size(); ++i) {
		if (!slots_[i].isOccupied) {
			return static_cast<std::uint16_t>(i);
		}
	}
	return std::nullopt;
}

std::optional<std::uint16_t> Page::findReusableSlot(std::size_t recordSize) const {
	for (std::size_t i = 0; i < slots_.size(); ++i) {
		const Slot& slot = slots_[i];
		if (!slot.isOccupied && slot.length >= recordSize) {
			return static_cast<std::uint16_t>(i);
		}
	}
	return std::nullopt;
}

void Page::reclaimTrailingFreeSpace() {
	while (true) {
		const std::size_t currentDataStart = dataRegionStart();
		bool reclaimed = false;

		for (auto& slot : slots_) {
			if (slot.isOccupied || slot.length == 0) {
				continue;
			}

			if (slot.offset != currentDataStart) {
				continue;
			}

			header_.freeSpaceSize = static_cast<std::uint16_t>(header_.freeSpaceSize + slot.length);
			slot.offset = 0;
			slot.length = 0;
			reclaimed = true;
			break;
		}

		if (!reclaimed) {
			return;
		}
	}
}

void Page::ensureSlotId(std::uint16_t slotId) const {
	if (slotId >= slots_.size()) {
		throw std::out_of_range("Slot id out of range.");
	}
}

void Page::validateSlot(const Slot& slot) const {
	if (slot.offset + slot.length > utils::PAGE_SIZE) {
		throw std::runtime_error("Slot bounds exceed page size.");
	}
}

} // namespace rata::storage
