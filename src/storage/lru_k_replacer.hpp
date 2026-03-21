#pragma once

#include <cstdint>
#include <unordered_map>
#include <list>
#include <vector>
#include <limits>
#include <stdexcept>
#include <mutex>

namespace mqe {

using frame_id_t = int32_t;

/**
 * LRUKReplacer tracks which frames can be evicted.
 * A frame is evictable only when unpinned.
 * Eviction policy: frame with largest backward k-distance first.
 * If fewer than K accesses recorded, distance = +infinity (evict first).
 */
class LRUKReplacer {
public:
    explicit LRUKReplacer(size_t num_frames, size_t k);

    // Record a frame access (called every time a page is used)
    void recordAccess(frame_id_t frame_id);

    // Mark frame as evictable or not
    void setEvictable(frame_id_t frame_id, bool evictable);

    // Evict the best candidate, store in frame_id, return true on success
    bool evict(frame_id_t& frame_id);

    // Remove a frame entirely (page was deleted)
    void remove(frame_id_t frame_id);

    // Number of evictable frames
    size_t size() const;

private:
    size_t num_frames_;
    size_t k_;
    size_t current_timestamp_{0};

    struct FrameEntry {
        std::list<size_t> history;  // access timestamps, front = oldest
        bool evictable{false};
    };

    std::unordered_map<frame_id_t, FrameEntry> entries_;
    mutable std::mutex mutex_;
};

} // namespace mqe