#include "storage/page.hpp"
#include <cstring>
#include <stdexcept>

namespace mqe {

void Page::initPage(page_id_t page_id, char* raw_data) {
    memset(raw_data, 0, PAGE_SIZE);

    PageHeader* hdr = reinterpret_cast<PageHeader*>(raw_data);
    hdr->magic          = PAGE_MAGIC;
    hdr->page_id        = page_id;
    hdr->num_slots      = 0;
    hdr->free_space_ptr = PAGE_SIZE;
    hdr->reserved       = 0;
}

Page::Page(page_id_t page_id, char* raw_data)
    : data_(raw_data),
      header_(reinterpret_cast<PageHeader*>(raw_data)),
      slots_(reinterpret_cast<Slot*>(raw_data + HEADER_SIZE))
{
    if (header_->magic != PAGE_MAGIC) {
        throw std::runtime_error("Page: invalid magic number — corrupted page");
    }
    if (header_->page_id != page_id) {
        throw std::runtime_error("Page: page_id mismatch");
    }
}

uint16_t Page::freeSpace() const {
    uint16_t slot_array_end = HEADER_SIZE + (header_->num_slots * SLOT_SIZE);
    return header_->free_space_ptr - slot_array_end;
}

int Page::insertRecord(const char* data, uint16_t length) {
    uint16_t needed = length + SLOT_SIZE;
    if (freeSpace() < needed) {
        return -1;
    }

    header_->free_space_ptr -= length;
    memcpy(data_ + header_->free_space_ptr, data, length);

    uint16_t slot_idx = header_->num_slots;
    slots_[slot_idx].offset = header_->free_space_ptr;
    slots_[slot_idx].length = length;

    header_->num_slots++;
    return static_cast<int>(slot_idx);
}

uint16_t Page::readRecord(uint16_t slot_idx, char* out_buf) const {
    if (slot_idx >= header_->num_slots) {
        throw std::out_of_range("Page::readRecord — invalid slot index");
    }

    Slot& slot = slots_[slot_idx];
    memcpy(out_buf, data_ + slot.offset, slot.length);
    return slot.length;
}

} // namespace mqe