#include "storage/buffer_pool_manager.hpp"
#include <stdexcept>
#include <cstring>

namespace mqe {

BufferPoolManager::BufferPoolManager(size_t pool_size, DiskManager* disk_manager)
    : pool_size_(pool_size), disk_manager_(disk_manager) {

    frames_.resize(pool_size_);

    // All frames are free at start
    for (size_t i = 0; i < pool_size_; i++) {
        free_list_.push_back(static_cast<frame_id_t>(i));
    }
}

BufferPoolManager::~BufferPoolManager() {
    flushAll();
}

// ── evictFrame: pick LRU unpinned frame ──
frame_id_t BufferPoolManager::evictFrame() {
    // lru_list_ front = least recently used
    for (auto it = lru_list_.begin(); it != lru_list_.end(); ++it) {
        frame_id_t fid = *it;
        if (frames_[fid].pin_count == 0) {
            lru_list_.erase(it);
            lru_map_.erase(fid);
            return fid;
        }
    }
    return INVALID_FRAME_ID; // all pinned
}

// ── touchFrame: move to MRU (back of list) ──
void BufferPoolManager::touchFrame(frame_id_t frame_id) {
    // Remove from current position if exists
    auto it = lru_map_.find(frame_id);
    if (it != lru_map_.end()) {
        lru_list_.erase(it->second);
    }
    // Push to back (most recently used)
    lru_list_.push_back(frame_id);
    lru_map_[frame_id] = std::prev(lru_list_.end());
}

// ── fetchPage: get page from pool or load from disk ──
char* BufferPoolManager::fetchPage(page_id_t page_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Cache hit
    auto it = page_table_.find(page_id);
    if (it != page_table_.end()) {
        frame_id_t fid = it->second;
        frames_[fid].pin_count++;
        touchFrame(fid);
        return frames_[fid].data;
    }

    // Cache miss — need a frame
    frame_id_t fid = INVALID_FRAME_ID;

    if (!free_list_.empty()) {
        // Use a free frame first
        fid = free_list_.front();
        free_list_.pop_front();
    } else {
        // Evict LRU frame
        fid = evictFrame();
        if (fid == INVALID_FRAME_ID) return nullptr; // all pinned

        Frame& victim = frames_[fid];

        // Flush dirty page before eviction
        if (victim.is_dirty) {
            disk_manager_->writePage(victim.page_id, victim.data);
        }

        // Remove old mapping
        page_table_.erase(victim.page_id);
        victim.reset();
    }

    // Load page from disk into frame
    Frame& frame = frames_[fid];
    disk_manager_->readPage(page_id, frame.data);
    frame.page_id   = page_id;
    frame.pin_count = 1;
    frame.is_dirty  = false;

    page_table_[page_id] = fid;
    touchFrame(fid);

    return frame.data;
}

// ── newPage: allocate on disk + load into pool ──
char* BufferPoolManager::newPage(page_id_t* out_page_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    frame_id_t fid = INVALID_FRAME_ID;

    if (!free_list_.empty()) {
        fid = free_list_.front();
        free_list_.pop_front();
    } else {
        fid = evictFrame();
        if (fid == INVALID_FRAME_ID) return nullptr;

        Frame& victim = frames_[fid];
        if (victim.is_dirty) {
            disk_manager_->writePage(victim.page_id, victim.data);
        }
        page_table_.erase(victim.page_id);
        victim.reset();
    }

    // Allocate new page on disk
    page_id_t new_pid = disk_manager_->allocatePage();

    Frame& frame = frames_[fid];
    Page::initPage(new_pid, frame.data);
    frame.page_id   = new_pid;
    frame.pin_count = 1;
    frame.is_dirty  = true;

    page_table_[new_pid] = fid;
    touchFrame(fid);

    *out_page_id = new_pid;
    return frame.data;
}

// ── unpinPage: release a page, mark dirty if modified ──
bool BufferPoolManager::unpinPage(page_id_t page_id, bool is_dirty) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = page_table_.find(page_id);
    if (it == page_table_.end()) return false;

    Frame& frame = frames_[it->second];
    if (frame.pin_count <= 0) return false;

    frame.pin_count--;
    if (is_dirty) frame.is_dirty = true;

    return true;
}

// ── flushPage: force write one page to disk ──
bool BufferPoolManager::flushPage(page_id_t page_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = page_table_.find(page_id);
    if (it == page_table_.end()) return false;

    Frame& frame = frames_[it->second];
    disk_manager_->writePage(page_id, frame.data);
    frame.is_dirty = false;
    return true;
}

// ── flushAll: write all dirty pages to disk ──
void BufferPoolManager::flushAll() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& [pid, fid] : page_table_) {
        Frame& frame = frames_[fid];
        if (frame.is_dirty) {
            disk_manager_->writePage(pid, frame.data);
            frame.is_dirty = false;
        }
    }
}

// ── pinnedCount: how many frames are pinned ──
size_t BufferPoolManager::pinnedCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t count = 0;
    for (auto& frame : frames_) {
        if (frame.pin_count > 0) count++;
    }
    return count;
}

} // namespace mqe