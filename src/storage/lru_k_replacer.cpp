#include "storage/lru_k_replacer.hpp"

namespace mqe {

LRUKReplacer::LRUKReplacer(size_t num_frames, size_t k)
    : num_frames_(num_frames), k_(k) {}

void LRUKReplacer::recordAccess(frame_id_t frame_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (frame_id < 0 || static_cast<size_t>(frame_id) >= num_frames_) {
        throw std::invalid_argument("LRUKReplacer::recordAccess — invalid frame_id");
    }

    auto& entry = entries_[frame_id];
    entry.history.push_back(current_timestamp_++);

    // Keep only last K timestamps
    if (entry.history.size() > k_) {
        entry.history.pop_front();
    }
}

void LRUKReplacer::setEvictable(frame_id_t frame_id, bool evictable) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (frame_id < 0 || static_cast<size_t>(frame_id) >= num_frames_) {
        throw std::invalid_argument("LRUKReplacer::setEvictable — invalid frame_id");
    }

    entries_[frame_id].evictable = evictable;
}

bool LRUKReplacer::evict(frame_id_t& frame_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    frame_id_t best_frame    = -1;
    size_t     best_distance = 0;
    bool       best_inf      = false;

    for (auto& [fid, entry] : entries_) {
        if (!entry.evictable) continue;

        bool is_inf = entry.history.size() < k_;

        size_t distance = is_inf
            ? std::numeric_limits<size_t>::max()
            : current_timestamp_ - entry.history.front();

        // Prefer +inf distance first, then largest finite distance
        bool better = false;
        if (best_frame == -1) {
            better = true;
        } else if (is_inf && !best_inf) {
            better = true;
        } else if (is_inf == best_inf && distance > best_distance) {
            better = true;
        }

        if (better) {
            best_frame    = fid;
            best_distance = distance;
            best_inf      = is_inf;
        }
    }

    if (best_frame == -1) return false;

    frame_id = best_frame;
    entries_.erase(best_frame);
    return true;
}

void LRUKReplacer::remove(frame_id_t frame_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.erase(frame_id);
}

size_t LRUKReplacer::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t count = 0;
    for (auto& [fid, entry] : entries_) {
        if (entry.evictable) count++;
    }
    return count;
}

} // namespace mqe