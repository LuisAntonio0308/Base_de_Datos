#include "scan_operator.h"
#include "../storage/slot_directory.h"

void ScanOperator::open() {
    page_ = 0;
    slot_ = 0;
}

bool ScanOperator::next(std::string& out_row) {
    while (page_ < disk_.get_num_pages()) {
        Page* p = bm_.fetch_page(page_);
        uint16_t num_slots = p->header()->num_slots;

        while (slot_ < num_slots) {
            uint16_t len;
            const char* rec = SlotDirectory::get(*p, slot_, len);
            slot_++;
            if (rec != nullptr) {
                out_row.assign(rec, len);
                bm_.unpin_page(page_, false);
                return true;
            }
        }
        bm_.unpin_page(page_, false);
        page_++;
        slot_ = 0;
    }
    return false;
}

void ScanOperator::close() {}
