#pragma once

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include "storage/disk_manager.hpp"

namespace mqe {

// ── Slot entry: where is this record inside the page? ──
struct Slot {
    uint16_t offset;  // offset from start of page
    uint16_t length;  // length of record in bytes
};

// ── Page header: first 24 bytes of every page ──
struct PageHeader {
    uint32_t magic;          // sanity check: always 0xDEADBEEF
    page_id_t page_id;       // which page am I?
    uint16_t num_slots;      // how many slots used
    uint16_t free_space_ptr; // offset where free space ends (records grow ←)
    uint32_t reserved;       // future use (LSN for WAL later)
};

static constexpr uint32_t PAGE_MAGIC     = 0xDEADBEEF;
static constexpr uint16_t HEADER_SIZE    = sizeof(PageHeader);
static constexpr uint16_t SLOT_SIZE      = sizeof(Slot);

/**
 * Page wraps a raw 4KB buffer and provides
 * structured insert/read of variable-length records.
 */
class Page {
public:
    // Wrap an existing raw buffer (e.g. from DiskManager::readPage)
    explicit Page(page_id_t page_id, char* raw_data);

    // Initialize a brand new empty page (zeroes + header)
    static void initPage(page_id_t page_id, char* raw_data);

    // Insert a record, returns slot index or -1 if page is full
    int insertRecord(const char* data, uint16_t length);

    // Read record at slot_idx into out_buf, returns record length
    uint16_t readRecord(uint16_t slot_idx, char* out_buf) const;

    // How many bytes of free space remain?
    uint16_t freeSpace() const;

    // Getters
    uint16_t numSlots()  const { return header_->num_slots; }
    page_id_t pageId()   const { return header_->page_id; }

private:
    char*       data_;    // raw 4KB buffer (not owned)
    PageHeader* header_;  // points into data_[0]
    Slot*       slots_;   // points into data_[HEADER_SIZE]
};

} // namespace mqe
