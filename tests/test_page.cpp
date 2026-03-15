#include <iostream>
#include <cstring>
#include <cassert>
#include "storage/disk_manager.hpp"
#include "storage/page.hpp"

using namespace mqe;

void test_page_init() {
    char buf[PAGE_SIZE];
    Page::initPage(0, buf);

    Page page(0, buf);
    assert(page.pageId()   == 0);
    assert(page.numSlots() == 0);
    assert(page.freeSpace() == PAGE_SIZE - HEADER_SIZE);

    std::cout << "[PASS] initPage() — page_id=0, slots=0\n";
    std::cout << "[INFO] Free space after init: " << page.freeSpace() << " bytes\n";
}

void test_insert_and_read() {
    char buf[PAGE_SIZE];
    Page::initPage(1, buf);
    Page page(1, buf);

    // Insert 3 records
    const char* r0 = "Hello";
    const char* r1 = "MiniQueryEngine";
    const char* r2 = "StorageLayer";

    int s0 = page.insertRecord(r0, strlen(r0));
    int s1 = page.insertRecord(r1, strlen(r1));
    int s2 = page.insertRecord(r2, strlen(r2));

    assert(s0 == 0 && s1 == 1 && s2 == 2);
    std::cout << "[PASS] insertRecord() — 3 records inserted at slots 0,1,2\n";
    assert(page.numSlots() == 3);
    std::cout << "[PASS] numSlots() == 3\n";

    // Read back and verify
    char out[PAGE_SIZE];

    page.readRecord(0, out);
    assert(strncmp(out, r0, strlen(r0)) == 0);
    std::cout << "[PASS] Slot 0: " << std::string(out, strlen(r0)) << "\n";

    page.readRecord(1, out);
    assert(strncmp(out, r1, strlen(r1)) == 0);
    std::cout << "[PASS] Slot 1: " << std::string(out, strlen(r1)) << "\n";

    page.readRecord(2, out);
    assert(strncmp(out, r2, strlen(r2)) == 0);
    std::cout << "[PASS] Slot 2: " << std::string(out, strlen(r2)) << "\n";
}

void test_page_full() {
    char buf[PAGE_SIZE];
    Page::initPage(2, buf);
    Page page(2, buf);

    // Fill page with large records until full
    char record[512];
    memset(record, 'X', sizeof(record));

    int count = 0;
    while (page.insertRecord(record, sizeof(record)) != -1) {
        count++;
    }

    std::cout << "[PASS] Page full after " << count << " records of 512 bytes\n";
    std::cout << "[INFO] Remaining free space: " << page.freeSpace() << " bytes\n";
    assert(count > 0);
}

void test_page_with_disk() {
    // Write page to disk, read it back, verify data survives
    DiskManager dm("page_test.db");

    char write_buf[PAGE_SIZE];
    Page::initPage(0, write_buf);

    {
        Page page(0, write_buf);
        page.insertRecord("record_on_disk", 14);
        assert(page.numSlots() == 1);
    }

    // Write to disk
    dm.writePage(0, write_buf);

    // Read back from disk
    char read_buf[PAGE_SIZE];
    dm.readPage(0, read_buf);

    Page page(0, read_buf);
    assert(page.numSlots() == 1);

    char out[PAGE_SIZE];
    page.readRecord(0, out);
    assert(strncmp(out, "record_on_disk", 14) == 0);
    std::cout << "[PASS] Page survives disk write/read: "
              << std::string(out, 14) << "\n";

    remove("page_test.db");
}

int main() {
    std::cout << "\n=== Page Layout Tests ===\n\n";

    std::cout << "-- Test 1: Page Init --\n";
    test_page_init();

    std::cout << "\n-- Test 2: Insert & Read Records --\n";
    test_insert_and_read();

    std::cout << "\n-- Test 3: Page Full --\n";
    test_page_full();

    std::cout << "\n-- Test 4: Page + DiskManager --\n";
    test_page_with_disk();

    std::cout << "\n=== ALL TESTS PASSED ✅ ===\n\n";
    return 0;
}