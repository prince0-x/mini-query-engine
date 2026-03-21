#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <cstdint>

namespace mqe {
// Every page is exactly 4KB
static constexpr uint32_t PAGE_SIZE = 4096;//4kb each

// Page ID type
using page_id_t = int32_t; // system dependent
static constexpr page_id_t INVALID_PAGE_ID = -1;//if not exist not positive integer including 0

/**
 1.DiskManager handles raw read/write of fixed-size pages to disk.
 2.Every page is PAGE_SIZE (4KB) bytes.
 3.Page 0 starts at byte 0, Page 1 at byte 4096, and so on.
 */
class DiskManager {
public:
    // Open or create a db file
    explicit DiskManager(const std::string& db_file);

    // Close file handles
    ~DiskManager();

    // Write a 4KB page to disk at position page_id
    void writePage(page_id_t page_id, const char* page_data);

    // Read a 4KB page from disk at position page_id
    void readPage(page_id_t page_id, char* page_data);

    // Allocate a new page, returns its page_id
    page_id_t allocatePage();

    // Total number of pages in the file
    uint32_t getNumPages() const { return num_pages_; }

    // Flush all writes to disk (fsync)
    void flush();

private:
    std::string db_file_;
    std::fstream file_stream_;
    uint32_t num_pages_;
    std::mutex mutex_;  // thread-safe reads/writes
};

} // namespace mqe
