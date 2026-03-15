#include "storage/disk_manager.hpp"
#include <iostream>
#include <cstring>
#include <sys/stat.h>

namespace mqe {

DiskManager::DiskManager(const std::string& db_file)
    : db_file_(db_file), num_pages_(0) {

    // Open file in read/write/binary mode
    // If file doesn't exist, create it
    file_stream_.open(db_file, std::ios::in | std::ios::out | std::ios::binary);

    if (!file_stream_.is_open()) {
        // File doesn't exist yet — create it
        file_stream_.open(db_file, std::ios::out | std::ios::binary);
        file_stream_.close();
        file_stream_.open(db_file, std::ios::in | std::ios::out | std::ios::binary);
    }

    if (!file_stream_.is_open()) {
        throw std::runtime_error("DiskManager: Cannot open file: " + db_file);
    }

    // Calculate how many pages already exist in file
    file_stream_.seekg(0, std::ios::end);
    std::streamsize file_size = file_stream_.tellg();
    num_pages_ = static_cast<uint32_t>(file_size / PAGE_SIZE);
}

DiskManager::~DiskManager() {
    if (file_stream_.is_open()) {
        file_stream_.flush();
        file_stream_.close();
    }
}

void DiskManager::writePage(page_id_t page_id, const char* page_data) {
    if (page_id < 0) {
        throw std::invalid_argument("DiskManager::writePage — invalid page_id");
    }

    std::lock_guard<std::mutex> lock(mutex_);

    // Seek to correct offset: page_id * 4096
    std::streampos offset = static_cast<std::streampos>(page_id) * PAGE_SIZE;
    file_stream_.seekp(offset);

    if (file_stream_.fail()) {
        throw std::runtime_error("DiskManager::writePage — seekp failed");
    }

    file_stream_.write(page_data, PAGE_SIZE);

    if (file_stream_.fail()) {
        throw std::runtime_error("DiskManager::writePage — write failed");
    }

    // Update page count if we wrote beyond current end
    if (static_cast<uint32_t>(page_id) >= num_pages_) {
        num_pages_ = static_cast<uint32_t>(page_id) + 1;
    }

    file_stream_.flush();
}

void DiskManager::readPage(page_id_t page_id, char* page_data) {
    if (page_id < 0) {
        throw std::invalid_argument("DiskManager::readPage — invalid page_id");
    }

    std::lock_guard<std::mutex> lock(mutex_);

    std::streampos offset = static_cast<std::streampos>(page_id) * PAGE_SIZE;
    file_stream_.seekg(offset);

    if (file_stream_.fail()) {
        throw std::runtime_error("DiskManager::readPage — seekg failed");
    }

    file_stream_.read(page_data, PAGE_SIZE);
    if (file_stream_.fail()) {
        // Could be reading an uninitialized page — zero it out
        memset(page_data, 0, PAGE_SIZE);
        file_stream_.clear();
    }
}

page_id_t DiskManager::allocatePage() {
    std::lock_guard<std::mutex> lock(mutex_);

    page_id_t new_page_id = static_cast<page_id_t>(num_pages_);

    // Write a zeroed page to disk to reserve the space
    char empty_page[PAGE_SIZE];
    memset(empty_page, 0, PAGE_SIZE);

    std::streampos offset = static_cast<std::streampos>(new_page_id) * PAGE_SIZE;
    file_stream_.seekp(offset);
    file_stream_.write(empty_page, PAGE_SIZE);
    file_stream_.flush();

    num_pages_++;
    return new_page_id;
}

void DiskManager::flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    file_stream_.flush();
}

} // namespace mqe
