#include "storage/heap_file.hpp"
#include <stdexcept>
#include <cstring>

namespace mqe {

HeapFile::HeapFile(const std::string& name,
                   BufferPoolManager* bpm,
                   DiskManager* disk)
    : name_(name), bpm_(bpm), disk_(disk) {}

// ── getPageWithSpace: find existing page with space or allocate new one ──
page_id_t HeapFile::getPageWithSpace(uint16_t required_space) {
    uint32_t total = disk_->getNumPages();

    // Scan existing pages for one with enough free space
    for (uint32_t i = 0; i < total; i++) {
        char* raw = bpm_->fetchPage(static_cast<page_id_t>(i));
        if (raw == nullptr) continue;

        Page page(static_cast<page_id_t>(i), raw);
        if (page.freeSpace() >= required_space + SLOT_SIZE) {
            bpm_->unpinPage(static_cast<page_id_t>(i), false);
            return static_cast<page_id_t>(i);
        }
        bpm_->unpinPage(static_cast<page_id_t>(i), false);
    }

    // No existing page has space — allocate a new one
    page_id_t new_pid;
    char* raw = bpm_->newPage(&new_pid);
    if (raw == nullptr) {
        throw std::runtime_error("HeapFile: buffer pool exhausted");
    }

    Page::initPage(new_pid, raw);
    bpm_->unpinPage(new_pid, true);
    return new_pid;
}

// ── insert: find page with space, insert record, return RID ──
RID HeapFile::insert(const char* data, uint16_t length) {
    uint16_t needed = length + SLOT_SIZE;
    page_id_t pid   = getPageWithSpace(needed);

    char* raw = bpm_->fetchPage(pid);
    if (raw == nullptr) {
        throw std::runtime_error("HeapFile::insert — cannot fetch page");
    }

    Page page(pid, raw);
    int slot_id = page.insertRecord(data, length);

    if (slot_id < 0) {
        bpm_->unpinPage(pid, false);
        throw std::runtime_error("HeapFile::insert — page full unexpectedly");
    }

    bpm_->unpinPage(pid, true); // dirty — we modified it
    return RID{pid, static_cast<uint16_t>(slot_id)};
}

// ── scan: iterate every page, every slot, call callback ──
void HeapFile::scan(std::function<void(RID, const char*, uint16_t)> callback) {
    uint32_t total = disk_->getNumPages();
    char out_buf[PAGE_SIZE];

    for (uint32_t i = 0; i < total; i++) {
        page_id_t pid = static_cast<page_id_t>(i);
        char* raw     = bpm_->fetchPage(pid);
        if (raw == nullptr) continue;

        Page page(pid, raw);
        uint16_t num_slots = page.numSlots();

        for (uint16_t s = 0; s < num_slots; s++) {
            memset(out_buf, 0, PAGE_SIZE);
            uint16_t len = page.readRecord(s, out_buf);
            RID rid{pid, s};
            callback(rid, out_buf, len);
        }

        bpm_->unpinPage(pid, false);
    }
}

// ── numPages: total pages allocated on disk ──
uint32_t HeapFile::numPages() const {
    return disk_->getNumPages();
}

} // namespace mqe