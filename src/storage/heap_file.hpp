#pragma once

#include <string>
#include <functional>
#include "storage/buffer_pool_manager.hpp"
#include "storage/page.hpp"

namespace mqe {

// Record ID — uniquely identifies a row in the database
struct RID {
    page_id_t page_id;
    uint16_t  slot_id;

    bool operator==(const RID& o) const {
        return page_id == o.page_id && slot_id == o.slot_id;
    }
};

static const RID INVALID_RID{INVALID_PAGE_ID, 0};

/**
 * HeapFile — stores records across multiple pages.
 * One HeapFile = one table.
 * Uses BufferPoolManager to cache pages in RAM.
 */
class HeapFile {
public:
    HeapFile(const std::string& name,
             BufferPoolManager* bpm,
             DiskManager* disk);

    // Insert a record, returns its RID
    RID insert(const char* data, uint16_t length);

    // Scan all records — calls callback(rid, data, length) for each
    void scan(std::function<void(RID, const char*, uint16_t)> callback);

    // Get table name
    const std::string& name() const { return name_; }

    // Total pages in this table
    uint32_t numPages() const;

private:
    std::string         name_;
    BufferPoolManager*  bpm_;
    DiskManager*        disk_;

    // Find or create a page with enough free space
    page_id_t getPageWithSpace(uint16_t required_space);
};

} // namespace mqe