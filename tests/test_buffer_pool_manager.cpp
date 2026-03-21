#include <iostream>
#include <cassert>
#include <cstring>
#include "storage/disk_manager.hpp"
#include "storage/buffer_pool_manager.hpp"
#include "storage/page.hpp"

using namespace mqe;

void test_new_page() {
    DiskManager dm("bpm_test1.db");
    BufferPoolManager bpm(4, &dm);  // pool of 4 frames

    page_id_t pid0, pid1, pid2;

    char* p0 = bpm.newPage(&pid0);
    char* p1 = bpm.newPage(&pid1);
    char* p2 = bpm.newPage(&pid2);

    assert(p0 != nullptr && p1 != nullptr && p2 != nullptr);
    assert(pid0 == 0 && pid1 == 1 && pid2 == 2);
    std::cout << "[PASS] newPage() allocated pages: "
              << pid0 << ", " << pid1 << ", " << pid2 << "\n";

    assert(bpm.pinnedCount() == 3);
    std::cout << "[PASS] pinnedCount() == 3\n";

    remove("bpm_test1.db");
}

void test_fetch_and_cache_hit() {
    DiskManager dm("bpm_test2.db");
    BufferPoolManager bpm(4, &dm);

    // Create a new page and write data
    page_id_t pid;
    char* data = bpm.newPage(&pid);
    assert(data != nullptr);

    // Write something into the page
    const char* msg = "BufferPool Works!";
    memcpy(data, msg, strlen(msg));

    // Unpin so it can be fetched again
    bpm.unpinPage(pid, true);

    // Fetch the same page — should be cache hit
    char* fetched = bpm.fetchPage(pid);
    assert(fetched != nullptr);
    assert(strncmp(fetched, msg, strlen(msg)) == 0);
    std::cout << "[PASS] fetchPage() cache hit: "
              << std::string(fetched, strlen(msg)) << "\n";

    bpm.unpinPage(pid, false);

    remove("bpm_test2.db");
}

void test_eviction() {
    DiskManager dm("bpm_test3.db");
    BufferPoolManager bpm(3, &dm);  // only 3 frames

    page_id_t pid0, pid1, pid2, pid3;

    // Fill all 3 frames
    char* p0 = bpm.newPage(&pid0);
    char* p1 = bpm.newPage(&pid1);
    char* p2 = bpm.newPage(&pid2);

    assert(p0 && p1 && p2);

    // Write data to page 0
    memcpy(p0, "PAGE_ZERO_DATA", 14);

    // Unpin pages 0 and 1 (evictable), keep page 2 pinned
    bpm.unpinPage(pid0, true);   // dirty — will flush to disk
    bpm.unpinPage(pid1, false);

    // Request page 3 — pool full, must evict LRU (pid1, unpinned)
    char* p3 = bpm.newPage(&pid3);
    assert(p3 != nullptr);
    std::cout << "[PASS] Eviction worked — new page allocated: " << pid3 << "\n";

    // pid0 was dirty — fetch it back from disk
    bpm.unpinPage(pid2, false);
    bpm.unpinPage(pid3, false);

    char* refetched = bpm.fetchPage(pid0);
    assert(refetched != nullptr);
    assert(strncmp(refetched, "PAGE_ZERO_DATA", 14) == 0);
    std::cout << "[PASS] Dirty page survived eviction & disk flush: "
              << std::string(refetched, 14) << "\n";

    bpm.unpinPage(pid0, false);

    remove("bpm_test3.db");
}

void test_pool_full_all_pinned() {
    DiskManager dm("bpm_test4.db");
    BufferPoolManager bpm(2, &dm);  // tiny pool of 2

    page_id_t pid0, pid1;
    char* p0 = bpm.newPage(&pid0);
    char* p1 = bpm.newPage(&pid1);
    assert(p0 && p1);

    // Both pinned — pool exhausted
    page_id_t pid2;
    char* p2 = bpm.newPage(&pid2);
    assert(p2 == nullptr);
    std::cout << "[PASS] Pool full & all pinned — newPage() returns nullptr\n";

    bpm.unpinPage(pid0, false);
    bpm.unpinPage(pid1, false);

    remove("bpm_test4.db");
}

int main() {
    std::cout << "\n=== BufferPoolManager Tests ===\n\n";

    std::cout << "-- Test 1: New Page Allocation --\n";
    test_new_page();

    std::cout << "\n-- Test 2: Fetch & Cache Hit --\n";
    test_fetch_and_cache_hit();

    std::cout << "\n-- Test 3: Eviction --\n";
    test_eviction();

    std::cout << "\n-- Test 4: Pool Full All Pinned --\n";
    test_pool_full_all_pinned();

    std::cout << "\n=== ALL TESTS PASSED ✅ ===\n\n";
    return 0;
}