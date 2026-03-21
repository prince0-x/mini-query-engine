#include <iostream>
#include <cassert>
#include <cstring>
#include <vector>
#include "storage/disk_manager.hpp"
#include "storage/buffer_pool_manager.hpp"
#include "storage/heap_file.hpp"

using namespace mqe;

void test_insert_and_scan() {
    DiskManager dm("heap_test1.db");
    BufferPoolManager bpm(8, &dm);
    HeapFile hf("users", &bpm, &dm);

    // Insert 5 records
    std::vector<std::string> records = {
        "Alice,25,Engineer",
        "Bob,30,Manager",
        "Charlie,22,Intern",
        "Diana,28,Designer",
        "Eve,35,Director"
    };

    std::vector<RID> rids;
    for (auto& rec : records) {
        RID rid = hf.insert(rec.c_str(), static_cast<uint16_t>(rec.size()));
        rids.push_back(rid);
        std::cout << "[PASS] Inserted: \"" << rec
                  << "\" → RID{page=" << rid.page_id
                  << ", slot=" << rid.slot_id << "}\n";
    }

    // Scan and verify all records come back
    std::cout << "\n[SCAN] Scanning all records:\n";
    int count = 0;
    hf.scan([&](RID rid, const char* data, uint16_t len) {
        std::string rec(data, len);
        std::cout << "  RID{" << rid.page_id << "," << rid.slot_id << "} → "
                  << rec << "\n";
        count++;
    });

    assert(count == 5);
    std::cout << "[PASS] Scanned " << count << " records\n";

    remove("heap_test1.db");
}

void test_multi_page() {
    DiskManager dm("heap_test2.db");
    BufferPoolManager bpm(4, &dm);
    HeapFile hf("orders", &bpm, &dm);

    // Insert enough records to span multiple pages
    // Each record is 512 bytes, page holds ~7 records
    char record[512];
    memset(record, 'R', sizeof(record) - 1);
    record[511] = '\0';

    int total = 20; // 20 * 512 bytes = needs ~3 pages
    for (int i = 0; i < total; i++) {
        record[0] = '0' + (i % 10); // make each unique
        RID rid = hf.insert(record, 512);
        (void)rid;
    }

    std::cout << "[PASS] Inserted " << total << " records of 512 bytes\n";
    std::cout << "[INFO] Total pages used: " << hf.numPages() << "\n";
    assert(hf.numPages() > 1);
    std::cout << "[PASS] Records span multiple pages ✅\n";

    // Scan and count
    int count = 0;
    hf.scan([&](RID, const char*, uint16_t) { count++; });
    assert(count == total);
    std::cout << "[PASS] Scan returned all " << count << " records\n";

    remove("heap_test2.db");
}

void test_rid_uniqueness() {
    DiskManager dm("heap_test3.db");
    BufferPoolManager bpm(8, &dm);
    HeapFile hf("products", &bpm, &dm);

    std::vector<RID> rids;
    for (int i = 0; i < 10; i++) {
        std::string rec = "product_" + std::to_string(i);
        RID rid = hf.insert(rec.c_str(), static_cast<uint16_t>(rec.size()));
        rids.push_back(rid);
    }

    // Check all RIDs are unique
    for (size_t i = 0; i < rids.size(); i++) {
        for (size_t j = i + 1; j < rids.size(); j++) {
            assert(!(rids[i] == rids[j]));
        }
    }
    std::cout << "[PASS] All 10 RIDs are unique\n";

    remove("heap_test3.db");
}

int main() {
    std::cout << "\n=== HeapFile Tests ===\n\n";

    std::cout << "-- Test 1: Insert & Scan --\n";
    test_insert_and_scan();

    std::cout << "\n-- Test 2: Multi Page --\n";
    test_multi_page();

    std::cout << "\n-- Test 3: RID Uniqueness --\n";
    test_rid_uniqueness();

    std::cout << "\n=== ALL TESTS PASSED ✅ ===\n\n";
    return 0;
}