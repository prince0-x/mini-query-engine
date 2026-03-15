#include <iostream>
#include <cstring>
#include <cassert>
#include "storage/disk_manager.hpp"

using namespace mqe;

void test_allocate_and_write() {
    DiskManager dm("test.db");

    // Allocate first page
    page_id_t pid = dm.allocatePage();
    assert(pid == 0);
    std::cout << "[PASS] allocatePage() returned page_id=0\n";

    // Write data to page 0
    char write_buf[PAGE_SIZE];
    memset(write_buf, 0, PAGE_SIZE);
    const char* msg = "Hello MiniQueryEngine!";
    memcpy(write_buf, msg, strlen(msg));
    dm.writePage(pid, write_buf);
    std::cout << "[PASS] writePage() succeeded\n";

    // Read it back
    char read_buf[PAGE_SIZE];
    memset(read_buf, 0, PAGE_SIZE);
    dm.readPage(pid, read_buf);
    assert(memcmp(write_buf, read_buf, PAGE_SIZE) == 0);
    std::cout << "[PASS] readPage() data matches written data\n";
    std::cout << "[DATA] Page 0 contains: " << read_buf << "\n";
}

void test_multiple_pages() {
    DiskManager dm("test2.db");

    // Allocate 3 pages
    page_id_t p0 = dm.allocatePage();
    page_id_t p1 = dm.allocatePage();
    page_id_t p2 = dm.allocatePage();
    assert(p0 == 0 && p1 == 1 && p2 == 2);
    std::cout << "[PASS] Allocated 3 pages: " << p0 << ", " << p1 << ", " << p2 << "\n";

    // Write different data to each page
    char buf[PAGE_SIZE];
    memset(buf, 0, PAGE_SIZE);

    memcpy(buf, "PAGE_ZERO", 9);   dm.writePage(p0, buf);
    memset(buf, 0, PAGE_SIZE);
    memcpy(buf, "PAGE_ONE", 8);    dm.writePage(p1, buf);
    memset(buf, 0, PAGE_SIZE);
    memcpy(buf, "PAGE_TWO", 8);    dm.writePage(p2, buf);

    // Read back and verify each
    char rbuf[PAGE_SIZE];
    dm.readPage(p0, rbuf); assert(strncmp(rbuf, "PAGE_ZERO", 9) == 0);
    std::cout << "[PASS] Page 0: " << rbuf << "\n";

    dm.readPage(p1, rbuf); assert(strncmp(rbuf, "PAGE_ONE", 8) == 0);
    std::cout << "[PASS] Page 1: " << rbuf << "\n";

    dm.readPage(p2, rbuf); assert(strncmp(rbuf, "PAGE_TWO", 8) == 0);
    std::cout << "[PASS] Page 2: " << rbuf << "\n";

    assert(dm.getNumPages() == 3);
    std::cout << "[PASS] Total pages: " << dm.getNumPages() << "\n";
}

int main() {
    std::cout << "\n=== DiskManager Tests ===\n\n";

    std::cout << "-- Test 1: Allocate & Write --\n";
    test_allocate_and_write();

    std::cout << "\n-- Test 2: Multiple Pages --\n";
    test_multiple_pages();

    std::cout << "\n=== ALL TESTS PASSED ✅ ===\n\n";

    // Cleanup
    remove("test.db");
    remove("test2.db");
    return 0;
}
