#pragma once
#include <unordered_map>
#include <list>
#include <vector>
#include <mutex>
#include <memory>
#include "storage/disk_manager.hpp"
#include "storage/page.hpp"

namespace mqe {

// Frame ID 
using frame_id_t = int32_t;
static constexpr frame_id_t INVALID_FRAME_ID = -1;

//One frame in the buffer pool
struct Frame {
    char      data[PAGE_SIZE];  // actual 4KB page data
    page_id_t page_id  = INVALID_PAGE_ID; // anything less then 0
    bool      is_dirty = false; // written but not flushed
    int       pin_count = 0;    // how many threads using this? system dependant !

    void reset() {
        page_id   = INVALID_PAGE_ID;
        is_dirty  = false;
        pin_count = 0;
        memset(data, 0, PAGE_SIZE);
    }
};

/*
 * BufferPoolManager — caches disk pages in RAM.
 * Fixed pool of `pool_size` frames
 * LRU eviction when pool is full
 * Dirty pages written back to disk before eviction
 * Pin/unpin to protect pages in use
 */
class BufferPoolManager {
public:
    BufferPoolManager(size_t pool_size, DiskManager* disk_manager);
    ~BufferPoolManager();

    
    char* fetchPage(page_id_t page_id);// Fetch a page into buffer pool & Returns pointer to frame data, or nullptr if pool full & all pinned
    char* newPage(page_id_t* out_page_id);// Allocate a brand new page on disk + load into buffer pool &Returns new page_id and pointer to frame data
    bool unpinPage(page_id_t page_id, bool is_dirty);// Unpin a page (decrement pin count)& Set is_dirty=true if you modified it


//     disk cleaning after use 
    // Force flush a page to disk immediately
    bool flushPage(page_id_t page_id);
    // Flush ALL dirty pages to disk
    void flushAll();

    // Pool stats
    size_t poolSize()   const { return pool_size_; }
    size_t pinnedCount() const;

private:
    size_t      pool_size_;
    DiskManager* disk_manager_;

    // The actual memory frames
    std::vector<Frame> frames_;

    // page_id → frame_id mapping
    std::unordered_map<page_id_t, frame_id_t> page_table_;

    // LRU list: front = least recently used (evict first)
    // Only unpinned frames live here
    std::list<frame_id_t> lru_list_;

    // Quick lookup: frame_id → iterator in lru_list_
    std::unordered_map<frame_id_t, std::list<frame_id_t>::iterator> lru_map_;

    // Free frames not yet used
    std::list<frame_id_t> free_list_;

    mutable std::mutex mutex_;

    // Find a victim frame to evict (LRU)
    // Returns INVALID_FRAME_ID if all frames pinned
    frame_id_t evictFrame();

    // Move frame to MRU position in LRU list
    void touchFrame(frame_id_t frame_id);
};

} 